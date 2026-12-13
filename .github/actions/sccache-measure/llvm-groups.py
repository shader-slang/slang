#!/usr/bin/env python3
"""Measurement only. Break down the size of an LLVM build by component.

Usage: llvm-groups.py BUILD_DIR INSTALL_DIR OUTPUT_JSON BUILD_SECONDS

The script adds the size of every object file (.o or .obj) in the build
directory, grouped by the CMake directory that built it. It also adds the size
of the static libraries in the install directory, the size of the whole
install directory, and the size of the gzip-compressed tar of that directory,
which is the form that the LLVM prebuilt archive has.
"""

import json
import os
import sys
import tarfile


class Counter:
    """A write-only file object that only counts the bytes written to it."""

    def __init__(self):
        self.size = 0

    def write(self, data):
        self.size += len(data)
        return len(data)

    def flush(self):
        pass


def group_of(relative_path):
    parts = relative_path.replace("\\", "/").split("/")
    if "CMakeFiles" in parts:
        parts = parts[: parts.index("CMakeFiles")]
    else:
        parts = parts[:-1]
    return "/".join(parts) or "."


def main():
    build_dir, install_dir, output, seconds = sys.argv[1:5]

    groups = {}
    object_bytes = 0
    object_files = 0
    for root, _, files in os.walk(build_dir):
        for name in files:
            if not name.endswith((".o", ".obj")):
                continue
            path = os.path.join(root, name)
            try:
                size = os.path.getsize(path)
            except OSError:
                continue
            entry = groups.setdefault(
                group_of(os.path.relpath(path, build_dir)), {"bytes": 0, "files": 0}
            )
            entry["bytes"] += size
            entry["files"] += 1
            object_bytes += size
            object_files += 1

    libraries = {}
    library_bytes = 0
    library_dir = os.path.join(install_dir, "lib")
    if os.path.isdir(library_dir):
        for name in os.listdir(library_dir):
            if name.endswith((".a", ".lib")):
                size = os.path.getsize(os.path.join(library_dir, name))
                libraries[name] = size
                library_bytes += size

    install_bytes = 0
    for root, _, files in os.walk(install_dir):
        for name in files:
            path = os.path.join(root, name)
            if os.path.isfile(path):
                install_bytes += os.path.getsize(path)

    counter = Counter()
    with tarfile.open(fileobj=counter, mode="w|gz") as archive:
        archive.add(install_dir, arcname=".")

    result = {
        "build_seconds": int(seconds),
        "object_files": object_files,
        "object_bytes": object_bytes,
        "library_bytes": library_bytes,
        "install_bytes": install_bytes,
        "install_targz_bytes": counter.size,
        "groups": dict(sorted(groups.items(), key=lambda item: -item[1]["bytes"])),
        "libraries": dict(sorted(libraries.items(), key=lambda item: -item[1])),
    }
    with open(output, "w") as handle:
        json.dump(result, handle, indent=2)
    print(
        f"object files: {object_files}, {object_bytes / 2**20:.0f} MiB; "
        f"libraries: {library_bytes / 2**20:.0f} MiB; "
        f"install: {install_bytes / 2**20:.0f} MiB; "
        f"install tar.gz: {counter.size / 2**20:.0f} MiB"
    )


if __name__ == "__main__":
    main()
