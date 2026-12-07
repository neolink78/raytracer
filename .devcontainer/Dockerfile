FROM mcr.microsoft.com/devcontainers/cpp:1-ubuntu-24.04

RUN apt-get update \
    && apt-get install -y --no-install-recommends cmake clang clangd clang-format gdb git \
    && rm -rf /var/lib/apt/lists/*

USER vscode
