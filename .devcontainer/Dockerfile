# Image of the dev container for the PC-1600 SDK.
# Ubuntu 24.04 base image of the dev containers (user "vscode", git, curl, make, gcc, g++).
FROM mcr.microsoft.com/devcontainers/base:ubuntu-24.04

#   sdcc              Z80 C compiler and assembler, version 4.2.0 in Ubuntu 24.04
#   cmake, ninja      build of the emulator (emu/build.sh)
#   pandoc,
#   weasyprint,
#   fonts-liberation  manuals from Markdown to PDF
RUN apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
        sdcc \
        cmake \
        ninja-build \
        pandoc \
        weasyprint \
        fonts-liberation \
    && apt-get clean \
    && rm -rf /var/lib/apt/lists/*
