"""Lean compiler measurements; GPU execution and phase profiling run separately."""
from concurrent.futures import ThreadPoolExecutor
from contextlib import ExitStack
import hashlib
import json
import math
from pathlib import Path
import statistics
import subprocess
import sys
import time

def digest(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def summary(samples):
    """Summarize nonempty positive finite timings as samples, median and relative MAD."""
    median = statistics.median(samples)
    return dict(samples=samples, median=median,
                relative_mad=statistics.median(abs(x-median) for x in samples)/median)


def validate_record(record, profiling=False):
    """Return a timed-output record, rejecting absent output or the wrong protocol.

    Lean records have no mode; instrumented records must have one. Invalid
    protocol, byte count or positive finite API duration raises ValueError.
    """
    if bool(record.get("mode")) != profiling:
        raise ValueError("Lean and instrumented driver protocols must not be mixed")
    if not record.get("bytes", 0) > 0 or not record.get("api_ms", 0) > 0 or not math.isfinite(record["api_ms"]):
        raise ValueError("Compiler did not produce a valid timed output")
    return record


class Service:
    """Keep compiler context resident while serializing timed requests with a timeout."""
    def __init__(self, command, env, log, profiling=False):
        self.profiling = profiling
        self.log = log.open("w", encoding="utf-8")
        try:
            self.process = subprocess.Popen(command, env=env, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                            stderr=self.log, text=True, bufsize=1)
        except Exception:
            self.log.close()
            raise
        self.reader = ThreadPoolExecutor(max_workers=1)

    def __enter__(self):
        return self

    def __exit__(self, kind, error, traceback):
        try:
            self.close()
        except Exception as cleanup_error:
            if error is None:
                raise
            print('Service cleanup also failed: ' + str(cleanup_error), file=sys.stderr)

    def sample(self):
        """Send one request and return validated API/round-trip timings.

        Context stays resident. A timeout, broken pipe or malformed response
        kills the worker and propagates the original error; close is still required.
        """
        start = time.perf_counter()
        try:
            self.process.stdin.write("compile\n")
            self.process.stdin.flush()
            line = self.reader.submit(self.process.stdout.readline).result(timeout=120)
            result = validate_record(json.loads(line), self.profiling)
        except Exception:
            self.process.kill()
            raise
        result["command_ms"] = (time.perf_counter()-start)*1000
        return result

    def close(self):
        """Close pipes, join the reader and reap the worker, killing it after 10s.

        Nonzero exit raises RuntimeError. The context manager preserves an
        existing sampling error and reports a shutdown failure on stderr.
        """
        try:
            try:
                self.process.stdin.close()
            except BrokenPipeError:
                pass
            try:
                self.process.wait(timeout=10)
            except subprocess.TimeoutExpired:
                self.process.kill()
                self.process.wait()
        finally:
            self.process.stdout.close()
            self.reader.shutdown()
            self.log.close()
        if self.process.returncode:
            raise RuntimeError("Compiler service failed; see stderr log")



def compile_pair(driver, libraries, backend, architecture, directory, env, samples, rounds):
    """Measure staged main.slang and reference.cu/.hlsl using alternating rounds.

    Return per-implementation cold/warm samples, output hashes and API/command
    summaries. Overwrite each implementation's .bin and per-process logs in
    directory. API time is inside command/service time, never added to it.
    Warmups are untimed; all services close even after errors, which propagate.
    """
    reference = 'nvrtc' if backend == 'cuda' else 'dxc'
    commands = {impl: [str(driver), impl, str(libraries[impl]), backend, architecture,
                str(directory / ('main.slang' if impl == 'slang' else 'reference.' + ('cu' if backend == 'cuda' else 'hlsl')))]
                for impl in ('slang', reference)}
    return compile_requests(commands, directory, env, samples, rounds)


def compile_requests(commands, directory, env, samples, rounds, operation=None):
    """Measure fresh and resident compiler requests, optionally serializing a library.

    Commands end with the input filename; outputs and logs stay in directory.
    Module creation and entry-point compilation use the same timing boundaries.
    """
    extra = [operation] if operation else []
    data = {impl: {mode: dict(samples=[], hashes=[]) for mode in ('cold', 'warm')} for impl in commands}
    for round_index in range(rounds):
        order = list(commands) if round_index % 2 == 0 else list(reversed(commands))
        for i in range(samples):
            for impl in order if i % 2 == 0 else order[::-1]:
                binary = directory / (impl + '.bin')
                start = time.perf_counter()
                process = subprocess.run(commands[impl] + [str(binary), 'once'] + extra, env=env,
                                         capture_output=True, text=True, timeout=120)
                elapsed = (time.perf_counter() - start) * 1000
                (directory / (impl + '-cold.log')).write_text(process.stderr, encoding='utf-8')
                if process.returncode: raise RuntimeError(process.stderr)
                sample = validate_record(json.loads(process.stdout))
                sample.update(command_ms=elapsed, round=round_index)
                data[impl]['cold']['samples'].append(sample)
                data[impl]['cold']['hashes'].append(digest(binary))
        services = {}
        with ExitStack() as stack:
            for impl in order:
                services[impl] = stack.enter_context(Service(
                    commands[impl] + [str(directory / (impl + '.bin')), 'service'] + extra,
                    env, directory / f'{impl}-warm-{round_index}.log'))
                for _ in range(2): services[impl].sample()
            for i in range(samples):
                for impl in order if i % 2 == 0 else order[::-1]:
                    sample = services[impl].sample(); sample['round'] = round_index
                    data[impl]['warm']['samples'].append(sample)
                    data[impl]['warm']['hashes'].append(digest(directory / (impl + '.bin')))
    for impl, modes in data.items():
        if len({h for mode in modes.values() for h in mode['hashes']}) != 1:
            raise ValueError(f'{impl} output changed across cold/warm samples')
        for mode in modes.values():
            mode['timers'] = {key: summary([s[key] for s in mode['samples']]) for key in ('api_ms', 'command_ms')}
    return data


def validate_dependencies(record, dependencies):
    """Require the selected companion modules in an untimed post-compile snapshot."""
    if dependencies is None:
        return
    expected = [Path(p).resolve() for p in dependencies]
    actual = record.get('compiler_dependencies')
    if not isinstance(actual, list) or any(not isinstance(p, str) or not p for p in actual):
        raise ValueError('Compiler dependency snapshot missing; rebuild the profiling driver')
    # A configured empty list means no companion is expected, not "unchecked".
    # Each worker serves only one backend, so reject unexpected families too.
    selected = [Path(p).resolve() for p in actual]
    if len(selected) != len(expected) or set(selected) != set(expected):
        raise ValueError('Loaded compiler companions differ from the selected reference package')


def lifecycle(driver, library, backend, architecture, directory, env, samples, expected_hash, kind="slang", downstream=None, dependencies=None, source_name=None, operation=None):
    """Profile identical API boundaries and verify the actual loaded DLLs."""
    binary = directory / (kind+'-profile.bin')
    source = directory / (source_name or ('main.slang' if kind == 'slang' else ('reference.cu' if kind == 'nvrtc' else 'reference.hlsl')))
    command = [str(driver), kind, str(library), backend, architecture, str(source), str(binary)]
    extra = [operation] if operation else []
    result = dict(cold=[], warm=[])
    def accept(record):
        if record.get('mode') != 'compiler_lifecycle' or record.get('compiler_kind') != kind:
            raise ValueError('Expected the matching instrumented profiling driver')
        if Path(record['compiler_library']).resolve() != Path(library).resolve():
            raise ValueError('Loaded compiler library differs from requested library')
        if downstream and Path(record['downstream_library']).resolve() != Path(downstream).resolve():
            raise ValueError('Slang loaded a different downstream compiler than the reference')
        validate_dependencies(record, dependencies)
        phases = record['phases_ms']
        if any(not math.isfinite(v) or v < 0 for v in phases.values()): raise ValueError('Invalid lifecycle phase')
        if not math.isclose(sum(phases.values()), record['api_ms'], rel_tol=1e-8): raise ValueError('Lifecycle phases do not tile API total')
        if digest(binary) != expected_hash: raise ValueError('Profile output differs from lean output')
        return record
    for _ in range(samples):
        process = subprocess.run(command+['once']+extra, env=env, capture_output=True, text=True, timeout=120)
        if process.returncode: raise RuntimeError(process.stderr)
        result['cold'].append(accept(json.loads(process.stdout)))
    with Service(command+['service']+extra, env, directory/(kind+'-lifecycle.log'), profiling=True) as service:
        for _ in range(2): service.sample()
        for _ in range(samples): result['warm'].append(accept(service.sample()))
    return result
