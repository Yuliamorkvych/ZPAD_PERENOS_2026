#!/usr/bin/env bash
# Збірка проєкту через CMake + make. Результат: build/camera_app
set -euo pipefail
cd "$(dirname "$0")"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -- -j"$(nproc)"
