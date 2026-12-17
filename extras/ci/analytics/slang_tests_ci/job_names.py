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


# The name of a job that calls a build or a test workflow inside a group of
# ci.yml. It is a zero-width space, so that the check name has no word between
# the configuration and the job.
BLANK = "\u200b"


def standard_test_job_id(job_name):
    """Return the job id of a standard slang-test job, or None for any other job.

    ci.yml groups the jobs of a configuration, so a job name is
    "linux-debug-gcc-x86_64 / <blank> / test-t4" and the job id is
    "test-linux-debug-gcc-x86_64-t4". Earlier runs have the job id in the name:
    "test-linux-debug-gcc-x86_64-t4 / test-slang". Both forms give the job id.
    The slang-rhi jobs ("<configuration> / <blank> / test-rhi") are not standard
    slang-test jobs.
    """
    parts = job_name.split(" / ")
    if len(parts) == 2 and parts[1] == "test-slang":
        return parts[0]
    if len(parts) == 3 and parts[1] == BLANK and _CONFIGURATION.fullmatch(parts[0]):
        if parts[2].startswith("test-") and parts[2] != "test-rhi":
            return f"test-{parts[0]}-{parts[2][len('test-'):]}"
    return None
