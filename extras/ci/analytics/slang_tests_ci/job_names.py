# SPDX-FileCopyrightText: 2026 The Khronos Group, Inc.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

"""Recognize the standard slang-test jobs of ci.yml by their GitHub job names."""

import re

# The job id of a standard slang-test job, for example
# "test-linux-debug-gcc-x86_64-t4". The optional last group is the GPU tier
# ("t4", "sm80plus", "nogpu" or "metal"; older runs have "cpu" or "sm80" or none).
STANDARD_TEST_JOB_ID = re.compile(
    r"test-(linux|windows|macos)-(debug|release)-[^-]+-(x86_64|aarch64)(?:-(.+))?"
)

# The configuration that ci.yml uses as the category of a job, for example
# "linux-debug-gcc-x86_64".
_CONFIGURATION = re.compile(r"(?:linux|windows|macos)-(?:debug|release)-[^-]+-(?:x86_64|aarch64)")


def standard_test_job_id(job_name):
    """Return the job id of a standard slang-test job, or None for any other job.

    ci.yml groups the jobs of a configuration, so a job name is
    "linux-debug-gcc-x86_64 / test-t4 / test-slang" and the job id is
    "test-linux-debug-gcc-x86_64-t4". Earlier runs have the job id in the name:
    "test-linux-debug-gcc-x86_64-t4 / test-slang". Both forms give the job id.
    The slang-rhi jobs ("test-rhi / test-slang-rhi") are not standard slang-test jobs.
    """
    parts = job_name.split(" / ")
    if len(parts) == 2 and parts[1] == "test-slang":
        return parts[0]
    if len(parts) == 3 and parts[2] == "test-slang" and _CONFIGURATION.fullmatch(parts[0]):
        if parts[1].startswith("test-") and parts[1] != "test-rhi":
            return f"test-{parts[0]}-{parts[1][len('test-'):]}"
    return None
