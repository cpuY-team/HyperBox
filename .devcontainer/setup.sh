#!/usr/bin/env bash
set -euo pipefail

echo "============================================================"
echo " HyperBox (VirtualBox Fork) — Linux Dev Environment Setup"
echo "============================================================"

if command -v apt-get >/dev/null 2>&1; then
  echo "[1/2] Installing Linux build dependencies for HyperBox..."
  sudo apt-get update
  sudo apt-get install -y --no-install-recommends \
    acpica-tools \
    build-essential \
    clang \
    cmake \
    curl \
    docbook-xsl \
    g++-multilib \
    gcc-multilib \
    git \
    glslang-tools \
    libasound2-dev \
    libcap-dev \
    libcurl4-openssl-dev \
    libdevmapper-dev \
    libgl1-mesa-dev \
    libglu1-mesa-dev \
    libidl-dev \
    libjpeg-turbo8-dev \
    liblzf-dev \
    liblzma-dev \
    libogg-dev \
    libpam0g-dev \
    libpng-dev \
    libpulse-dev \
    libsdl2-dev \
    libsdl2-ttf-dev \
    libslirp-dev \
    libssh-dev \
    libssl-dev \
    libtpms-dev \
    libvncserver-dev \
    libvorbis-dev \
    libvpx-dev \
    libvulkan-dev \
    libx11-dev \
    libxcursor-dev \
    libxext-dev \
    libxinerama-dev \
    libxml2-dev \
    libxmu-dev \
    libxrandr-dev \
    libxslt1-dev \
    makeself \
    nasm \
    pkg-config \
    python3 \
    python3-dev \
    qt6-base-dev \
    qt6-tools-dev \
    qt6-scxml-dev \
    uuid-dev \
    xsltproc \
    yasm \
    zlib1g-dev
else
  echo "apt-get not detected; install VirtualBox build dependencies for your distro."
fi

echo "[2/2] Setup complete!"
echo ""
echo "Next steps:"
echo "  1. Review fork objectives in ROADMAP.md"
echo "  2. Configure build: python3 configure.py --disable-hardening --disable-java --disable-docs"
echo "  3. Load env & build: source env.sh && kmk"
echo "============================================================"
