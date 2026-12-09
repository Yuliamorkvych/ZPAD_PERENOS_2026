#!/usr/bin/env bash
# Встановлення залежностей (Ubuntu / Debian) та завантаження моделі детектора облич.
set -euo pipefail
cd "$(dirname "$0")"
sudo apt-get update
sudo apt-get install -y build-essential cmake pkg-config libopencv-dev wget

mkdir -p models
wget -nc -q --show-progress -O models/deploy.prototxt \
  https://raw.githubusercontent.com/opencv/opencv/master/samples/dnn/face_detector/deploy.prototxt
wget -nc -q --show-progress -O models/res10_300x300_ssd_iter_140000.caffemodel \
  https://raw.githubusercontent.com/opencv/opencv_3rdparty/dnn_samples_face_detector_20170830/res10_300x300_ssd_iter_140000.caffemodel
