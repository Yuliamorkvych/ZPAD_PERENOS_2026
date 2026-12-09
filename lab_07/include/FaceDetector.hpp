#pragma once
#include <opencv2/core.hpp>
#include <opencv2/dnn.hpp>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

struct Detection {
    cv::Rect box;
    float confidence;
};

// Детектор облич ResNet-10 SSD (OpenCV DNN).
// Може працювати у фоновому потоці (start/submit/latest) або синхронно (detect).
class FaceDetector {
public:
    FaceDetector(const std::string& prototxt, const std::string& caffemodel,
                 float threshold = 0.5f, int artificialDelayMs = 500);
    ~FaceDetector();

    bool isLoaded() const { return !net_.empty(); }

    // --- багатопотоковий режим
    void start();                              // запуск фонового потоку
    void stop();                               // зупинка (atomic-прапорець + join)
    void submit(const cv::Mat& frame);         // передати останній кадр на обробку
    std::vector<Detection> latest() const;     // останній відомий результат
    double lastInferenceMs() const { return lastMs_.load(); }

    // --- однопотоковий режим (блокує викликаючий потік)
    std::vector<Detection> detect(const cv::Mat& frame);

private:
    void worker();
    std::vector<Detection> runNetwork(const cv::Mat& frame);

    cv::dnn::Net net_;
    float threshold_;
    int delayMs_;

    std::thread thread_;
    std::atomic<bool> running_{false};
    std::atomic<double> lastMs_{0.0};

    mutable std::mutex mutex_;                 // захищає pending_, hasPending_, results_
    std::condition_variable cv_;
    cv::Mat pending_;
    bool hasPending_ = false;
    std::vector<Detection> results_;
};
