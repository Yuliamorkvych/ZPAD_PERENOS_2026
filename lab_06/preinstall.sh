#!/usr/bin/env bash
# Встановлення залежностей (Ubuntu / Debian): компілятор, CMake, OpenCV.
set -euo pipefail
sudo apt-get update
sudo apt-get install -y build-essential cmake pkg-config libopencv-dev
