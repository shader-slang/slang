"""Committed runtime shaders shared by execution and compiler profiling."""
from . import shader_corpus, sensitive_workloads, raytrace_workloads

VERSION = shader_corpus.MANIFEST["workload_version"]
CASES = {name: entry["family"] for name, entry in shader_corpus.MANIFEST["cases"].items()}
COMPLEXITIES = shader_corpus.MANIFEST["complexities"]


def generate(case, complexity):
    """Load committed source bytes; the legacy function name is a caller interface."""
    return shader_corpus.slang_sources(case, complexity)


def case_size(case, complexity):
    if case in raytrace_workloads.CASES:
        return 1
    return sensitive_workloads.CASES[case][1] if case in sensitive_workloads.CASES else complexity


def compile_specs(spec_type):
    """Opt-in compile-perf cases, one entry point per stage of the same corpus."""
    result = []
    for case, family in CASES.items():
        for filename in generate(case, 4):
            stage = filename.removesuffix(".slang")
            name = "runtime_" + case + ("_" + stage if family == "image" else "")

            def gen(n, case=case, filename=filename):
                return {filename: generate(case, n)[filename]}

            result.append(spec_type(
                name=name, bucket="runtime_paired", default_size=case_size(case, 4), gen=gen,
                main_file=filename, extra_flags=["-target", "spirv", "-emit-spirv-directly", "-O3"],
                sweep_sizes=[case_size(case, 4)] if family in ("sensitive", "raytracing") else [2, 4, 8, 16], primary_timers=["compileInner", "linkAndOptimizeIR"],
            ))
    return result
