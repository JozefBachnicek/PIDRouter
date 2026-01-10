#!/bin/bash

set -e

# OS detection
if [ -f /etc/os-release ]; then
    . /etc/os-release
    OS=$ID
fi

echo "[1/2] Instaling szstem libraries for $OS..."

if [ "$OS" = "ubuntu" ] || [ "$OS" = "debian" ]; then
    sudo apt update
    # All basic development tools and libraries needed for SFML, ImGui and CPR
    sudo apt install -y git cmake build-essential \
    libx11-dev libxrandr-dev libxcursor-dev libxi-dev libudev-dev \
    libgl1-mesa-dev libflac-dev libvorbis-dev libopenal-dev libssl-dev
elif [ "$OS" = "fedora" ]; then
    sudo dnf install -y git cmake gcc-c++ \
    libX11-devel libXrandr-devel libXcursor-devel libXi-devel systemd-devel \
    mesa-libGL-devel flac-devel libvorbis-devel openal-soft-devel openssl-devel
fi

# 2. CMake config
echo "[2/2] Starting CMake configuration..."
cmake -B build -S . -G "Ninja"

echo "-------------------------------------------------------"
echo "Setup complete, finish build by: cmake --build build"