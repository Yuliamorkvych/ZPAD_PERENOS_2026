#!/usr/bin/env bash
# Запуск програми. Параметр (необов'язковий): індекс камери (0 за замовчуванням) або шлях до відеофайлу.
#   ./run.sh          — камера 0
#   ./run.sh 1        — камера 1
#   ./run.sh video.mp4
set -euo pipefail
cd "$(dirname "$0")"
[ -x build/camera_app ] || ./build.sh
exec ./build/camera_app "${1:-0}" "${@:2}"
