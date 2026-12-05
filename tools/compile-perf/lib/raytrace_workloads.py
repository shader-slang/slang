"""Committed ray-tracing stability shaders; scene construction lives in the runner."""
from . import shader_corpus

CASES = tuple(name for name, entry in shader_corpus.MANIFEST["cases"].items()
              if entry["family"] == "raytracing")


def generate(case):
    """Load the committed ray-query or ray-pipeline module."""
    if case not in CASES:
        raise ValueError(case)
    return shader_corpus.slang_sources(case, 4)["main.slang"]
