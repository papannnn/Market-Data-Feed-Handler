# Linux build/benchmark environment: GCC 14, CMake, Ninja, gdb, perf.
FROM ubuntu:24.04

ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential gcc-14 g++-14 \
        cmake ninja-build git ca-certificates \
        gdb linux-tools-generic \
    && rm -rf /var/lib/apt/lists/*

ENV CC=gcc-14 CXX=g++-14
WORKDIR /work
