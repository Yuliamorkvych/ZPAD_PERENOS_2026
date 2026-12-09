#pragma once
#include <opencv2/core.hpp>
#include <string>
#include "FrameProcessor.hpp"

// Вікно програми: показ кадрів (cv::imshow), трекбари та обробка миші.
class Display {
public:
    Display(const std::string& window, FrameProcessor& processor);
    void show(const cv::Mat& frame) const;

private:
    static void onMouse(int event, int x, int y, int flags, void* userdata);
    static void onBrightness(int value, void* userdata);
    static void onParam(int value, void* userdata);

    std::string window_;
    FrameProcessor& processor_;
    int brightness_ = 100;
    int param_ = 50;
};
