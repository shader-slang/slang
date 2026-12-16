# Linux aarch64 CI Container Image
#
# Image with CUDA 13.0.1 and GCC 11 for the Linux aarch64 build jobs. It has
# no Vulkan SDK. The base is the NVIDIA CUDA image on Ubuntu 22.04, the same
# release as docker/linux-gpu-ci.Dockerfile and as the `ubuntu-22.04-arm`
# runner that release.yml uses. The glibc of the image (2.35) sets the oldest
# Linux system that runs the binaries built in it, so the image keeps that
# baseline when the release build moves into it. The container pins the
# compiler and the system headers. The runner image changes every week, and
# each change can invalidate the sccache entries of the aarch64 jobs.
#
# Used by:
# - (none yet) The Linux aarch64 build jobs in .github/workflows/ci.yml and
#   .github/workflows/sccache-populate.yml move to this image in a later change.
#
# Build and push (run on an arm64 host):
#   docker build -f docker/linux-aarch64-ci.Dockerfile -t ghcr.io/shader-slang/slang-linux-aarch64-ci:v1.0.0 .
#   docker push ghcr.io/shader-slang/slang-linux-aarch64-ci:v1.0.0

FROM nvidia/cuda:13.0.1-devel-ubuntu22.04

ENV DEBIAN_FRONTEND=noninteractive

# Install essential tools required for GitHub Actions
RUN apt-get update && apt-get install -y --no-install-recommends \
    curl \
    wget \
    git \
    tar \
    gzip \
    xz-utils \
    unzip \
    ca-certificates \
    sudo \
    && rm -rf /var/lib/apt/lists/*

# Install build dependencies
# The X11 development packages match docker/linux-gpu-ci.Dockerfile, which
# builds the same source tree for x86_64.
# Do NOT install libgl1-mesa-dev: it pulls in mesa-vulkan-drivers and libLLVM,
# which cause Vulkan initialization crashes in the test servers (see #10618).
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    ninja-build \
    python3 \
    python3-pip \
    python-is-python3 \
    libx11-dev \
    libxcursor-dev \
    libxrandr-dev \
    libxinerama-dev \
    libxi-dev \
    zlib1g-dev \
    gdb \
    && rm -rf /var/lib/apt/lists/*

# Install CMake 3.30 (required for CMakePresets.json version 6)
RUN wget -q https://github.com/Kitware/CMake/releases/download/v3.30.0/cmake-3.30.0-linux-aarch64.tar.gz && \
    echo "3db7f12dadc91be9b30f0e5a71038c51d7f5b7cc03e32625621a052e9996bef0  cmake-3.30.0-linux-aarch64.tar.gz" | sha256sum -c - && \
    tar -xzf cmake-3.30.0-linux-aarch64.tar.gz -C /opt && \
    rm cmake-3.30.0-linux-aarch64.tar.gz && \
    ln -s /opt/cmake-3.30.0-linux-aarch64/bin/cmake /usr/local/bin/cmake && \
    ln -s /opt/cmake-3.30.0-linux-aarch64/bin/ctest /usr/local/bin/ctest && \
    ln -s /opt/cmake-3.30.0-linux-aarch64/bin/cpack /usr/local/bin/cpack

# Verify installations
RUN echo "=== Installed Tools ===" && \
    echo "arch: $(uname -m)" && \
    echo "gcc: $(gcc --version | head -1)" && \
    echo "git: $(git --version)" && \
    echo "cmake: $(cmake --version | head -1)" && \
    echo "ninja: $(ninja --version)" && \
    echo "nvcc: $(nvcc --version | grep -i 'release')" && \
    test "$(uname -m)" = "aarch64"

# Set labels for identification
LABEL org.opencontainers.image.source=https://github.com/shader-slang/slang
LABEL org.opencontainers.image.description="Slang Linux aarch64 CI container with CUDA 13.0.1 for build jobs"
LABEL org.opencontainers.image.licenses=MIT
