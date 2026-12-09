#pragma once
#include <opencv2/core.hpp>
#include <chrono>
#include <string>
#include <vector>
#include "FaceDetector.hpp"
#include "KeyProcessor.hpp"

struct Shape {
    bool isRect;
    cv::Point a, b;
};

// Застосовує обробку до кадру відповідно до поточного режиму та зберігає стан ефектів.
class FrameProcessor {
public:
    explicit FrameProcessor(const std::string& overlayPath = "assets/overlay.png");

    cv::Mat process(const cv::Mat& frame, KeyProcessor& keys);

    // Параметри з трекбарів
    void setBrightness(int value) { brightness_ = value; }   // 0..200, 100 = без змін
    void setParam(int value) { param_ = value; }             // 1..100, параметр поточного режиму

    // Результати детектора облич для режиму Face
    void setFaces(std::vector<Detection> faces, bool threaded, double inferenceMs);

    // Події миші (передаються з Display)
    void onMouse(int event, int x, int y, int flags);

private:
    void applyBrightness(cv::Mat& img) const;
    cv::Mat applyMode(const cv::Mat& img, KeyProcessor& keys);
    void drawShapes(cv::Mat& img) const;
    void drawCrosshair(cv::Mat& img) const;
    void drawOverlay(cv::Mat& img) const;
    void drawInfo(cv::Mat& img, const cv::Mat& source, Mode mode) const;
    void drawHelp(cv::Mat& img) const;
    void drawFaces(cv::Mat& img) const;
    void drawArrow(cv::Mat& img) const;
    void moveByArrow(cv::Point& p, Arrow a, int step, const cv::Size& bounds) const;

    int brightness_ = 100;
    int param_ = 50;

    // малювання
    std::vector<Shape> shapes_;
    bool drawRect_ = false;
    bool dragging_ = false;
    cv::Point dragStart_, dragNow_;

    // приціл, PiP, обертання, масштаб
    cv::Point cross_{-1, -1};
    cv::Point overlayPos_{20, 20};
    cv::Mat overlay_;           // BGRA
    double angle_ = 0.0;
    double zoom_ = 1.0;
    cv::Point zoomCenter_{-1, -1};

    // показ останньої стрілки
    Arrow shownArrow_ = Arrow::None;
    int arrowFrames_ = 0;

    // детекція облич
    std::vector<Detection> faces_;
    bool threaded_ = true;
    double inferenceMs_ = 0.0;

    // статистика
    long long frameCount_ = 0;
    double fps_ = 0.0;
    std::chrono::steady_clock::time_point last_ = std::chrono::steady_clock::now();
};
