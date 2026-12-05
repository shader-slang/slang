"""Committed compiler-sensitive shaders and independently authored references."""
from . import shader_corpus

VERSION = 2
CASES = {name: (name.split("_")[1], entry["size"])
         for name, entry in shader_corpus.MANIFEST["cases"].items() if entry["family"] == "sensitive"}


def generate(case, language="slang", variant="equivalent"):
    """Read an explicit committed implementation, without rewriting the algorithm."""
    if case not in CASES:
        raise ValueError(f"Unknown sensitive workload: {case}")
    if language == "slang":
        if variant != "equivalent":
            raise ValueError("Slang tuning variants are not supported")
        return shader_corpus.slang_sources(case, 4)["main.slang"]
    return shader_corpus.reference_source(case, language, variant)
