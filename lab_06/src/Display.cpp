#include "Display.hpp"
#include <opencv2/highgui.hpp>

Display::Display(const std::string& window, FrameProcessor& processor)
    : window_(window), processor_(processor) {
    cv::namedWindow(window_, cv::WINDOW_AUTOSIZE);
    cv::createTrackbar("Brightness", window_, nullptr, 200, &Display::onBrightness, this);
    cv::setTrackbarPos("Brightness", window_, brightness_);
    cv::createTrackbar("Param", window_, nullptr, 100, &Display::onParam, this);
    cv::setTrackbarPos("Param", window_, param_);
    cv::setMouseCallback(window_, &Display::onMouse, this);
}

void Display::show(const cv::Mat& frame) const { cv::imshow(window_, frame); }

void Display::onMouse(int event, int x, int y, int flags, void* userdata) {
    static_cast<Display*>(userdata)->processor_.onMouse(event, x, y, flags);
}

void Display::onBrightness(int value, void* userdata) {
    static_cast<Display*>(userdata)->processor_.setBrightness(value);
}

void Display::onParam(int value, void* userdata) {
    static_cast<Display*>(userdata)->processor_.setParam(std::max(1, value));
}
