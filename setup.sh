#!/bin/bash

set -e

# OS detection
if [ -f /etc/os-release ]; then
    . /etc/os-release
    OS=$ID
fi

echo "[1/2] Installing system libraries for $OS..."

if [ "$OS" = "ubuntu" ] || [ "$OS" = "debian" ]; then
    sudo apt update
    sudo apt install -y git cmake ninja-build build-essential \
    libx11-dev libxrandr-dev libxcursor-dev libxi-dev libudev-dev \
    libgl1-mesa-dev libflac-dev libvorbis-dev libopenal-dev \
    libssl-dev libfreetype-dev libcurl4-openssl-dev unzip

elif [ "$OS" = "fedora" ]; then
    sudo dnf install -y git cmake ninja-build gcc-c++ \
    libX11-devel libXrandr-devel libXcursor-devel libXi-devel systemd-devel \
    mesa-libGL-devel flac-devel libvorbis-devel openal-soft-devel \
    openssl-devel freetype-devel libcurl-devel unzip
fi

echo "[2/2] Starting CMake configuration..."
cmake -B build -S . -G "Ninja"

echo "-------------------------------------------------------"
echo "Setup complete, finish build by running: cmake --build build"