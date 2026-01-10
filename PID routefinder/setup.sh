#!/bin/bash

# Skript pre automatickú prípravu prostredia (Linux)

# Ukonèi pri akejko¾vek chybe
set -e

# 1. Detekcia OS a inštalácia systémovıch závislostí
if [ -f /etc/os-release ]; then
    . /etc/os-release
    OS=$ID
fi

echo "[1/2] Inštalujem systémové kninice pre $OS..."

if [ "$OS" = "ubuntu" ] || [ "$OS" = "debian" ]; then
    sudo apt update
    # Základné nástroje + SFML závislosti (X11, OpenGL) + CPR (OpenSSL)
    sudo apt install -y git cmake build-essential \
    libx11-dev libxrandr-dev libxcursor-dev libxi-dev libudev-dev \
    libgl1-mesa-dev libflac-dev libvorbis-dev libopenal-dev libssl-dev
elif [ "$OS" = "fedora" ]; then
    sudo dnf install -y git cmake gcc-c++ \
    libX11-devel libXrandr-devel libXcursor-devel libXi-devel systemd-devel \
    mesa-libGL-devel flac-devel libvorbis-devel openal-soft-devel openssl-devel
fi

# 2. Spustenie CMake konfigurácie
# Tımto sa spustí FetchContent a stiahnu sa SFML, ImGui a CPR
echo "[2/2] Spúšam CMake konfiguráciu..."
cmake -B build -S . -G "Ninja"

echo "-------------------------------------------------------"
echo "Setup hotovı! Projekt skompilujete príkazom: cmake --build build"