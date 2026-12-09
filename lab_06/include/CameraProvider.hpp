#pragma once
#include <opencv2/videoio.hpp>
#include <string>

// Джерело кадрів: веб-камера (за індексом) або відеофайл (для перевірки без камери).
class CameraProvider {
public:
    explicit CameraProvider(const std::string& source = "0", int width = 640, int height = 480);
    bool isOpened() const;
    cv::Mat getFrame();          // порожній Mat, якщо кадрів більше немає
    double fps() const;

private:
    cv::VideoCapture cap_;
    bool isFile_ = false;
};
