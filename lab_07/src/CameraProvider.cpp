#include "CameraProvider.hpp"
#include <cctype>
#include <iostream>

CameraProvider::CameraProvider(const std::string& source, int width, int height) {
    bool numeric = !source.empty() && std::isdigit(static_cast<unsigned char>(source[0]));
    if (numeric) {
        cap_.open(std::stoi(source));
        cap_.set(cv::CAP_PROP_FRAME_WIDTH, width);
        cap_.set(cv::CAP_PROP_FRAME_HEIGHT, height);
    } else {
        cap_.open(source);
        isFile_ = true;
    }
    if (!cap_.isOpened())
        std::cerr << "Не вдалося відкрити джерело відео: " << source << std::endl;
}

bool CameraProvider::isOpened() const { return cap_.isOpened(); }

cv::Mat CameraProvider::getFrame() {
    cv::Mat frame;
    if (!cap_.read(frame) && isFile_) {          // відеофайл зациклюємо
        cap_.set(cv::CAP_PROP_POS_FRAMES, 0);
        cap_.read(frame);
    }
    return frame;
}

double CameraProvider::fps() const { return cap_.get(cv::CAP_PROP_FPS); }
