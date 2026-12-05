"""The authoritative manifest and file loader for runtime benchmark shaders."""
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2] / "runtime-perf/shaders"
MANIFEST = json.loads((ROOT / "manifest.json").read_text(encoding="utf-8"))


def read(relative):
    """Read a manifest-owned UTF-8 shader with normalized line endings."""
    path = (ROOT / relative).resolve()
    if not path.is_relative_to(ROOT.resolve()):
        raise ValueError("Shader path escapes the committed corpus")
    return path.read_text(encoding="utf-8")


def slang_sources(case, complexity):
    """Select an authored complexity variant; never silently synthesize another."""
    entry = MANIFEST["cases"][case]
    key = "fixed" if "fixed" in entry["slang"] else str(complexity)
    if key not in entry["slang"]:
        raise ValueError(f"No committed complexity {complexity} for {case}; choose {MANIFEST['complexities']}")
    return {Path(path).name: read(path) for path in entry["slang"][key]}


def reference_source(case, language, variant):
    """Select the explicit equivalent or exploratory reference implementation."""
    try:
        path = MANIFEST["cases"][case]["references"][variant][language]
    except KeyError:
        raise ValueError(f"No committed {language}/{variant} reference for {case}") from None
    return read(path)


def manifest_hash():
    """Stamp manifest configuration independently of the selected shader hashes."""
    return hashlib.sha256((ROOT / "manifest.json").read_bytes()).hexdigest()
