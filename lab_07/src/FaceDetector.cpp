#include "FaceDetector.hpp"

#include <opencv2/imgproc.hpp>
#include <chrono>
#include <iostream>

FaceDetector::FaceDetector(const std::string& prototxt, const std::string& caffemodel,
                           float threshold, int artificialDelayMs)
    : threshold_(threshold), delayMs_(artificialDelayMs) {
    try {
        net_ = cv::dnn::readNetFromCaffe(prototxt, caffemodel);
    } catch (const cv::Exception& e) {
        std::cerr << "Не вдалося завантажити модель (запустіть ./preinstall.sh): " << e.what() << std::endl;
    }
}

FaceDetector::~FaceDetector() { stop(); }

void FaceDetector::start() {
    if (running_ || !isLoaded()) return;
    running_ = true;
    thread_ = std::thread(&FaceDetector::worker, this);
}

void FaceDetector::stop() {
    if (!running_) return;
    running_ = false;
    cv_.notify_all();
    if (thread_.joinable()) thread_.join();
}

void FaceDetector::submit(const cv::Mat& frame) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        frame.copyTo(pending_);                // зберігаємо лише найсвіжіший кадр
        hasPending_ = true;
    }
    cv_.notify_one();
}

std::vector<Detection> FaceDetector::latest() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return results_;
}

std::vector<Detection> FaceDetector::detect(const cv::Mat& frame) {
    auto faces = runNetwork(frame);
    std::lock_guard<std::mutex> lock(mutex_);
    results_ = faces;
    return faces;
}

void FaceDetector::worker() {
    while (running_) {
        cv::Mat frame;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            cv_.wait(lock, [this] { return hasPending_ || !running_; });
            if (!running_) break;
            frame = pending_.clone();
            hasPending_ = false;
        }
        auto faces = runNetwork(frame);        // важка робота — без блокування м'ютекса
        std::lock_guard<std::mutex> lock(mutex_);
        results_ = std::move(faces);
    }
}

std::vector<Detection> FaceDetector::runNetwork(const cv::Mat& frame) {
    auto t0 = std::chrono::steady_clock::now();
    std::vector<Detection> faces;
    if (isLoaded() && !frame.empty()) {
        cv::Mat blob = cv::dnn::blobFromImage(frame, 1.0, cv::Size(300, 300),
                                              cv::Scalar(104.0, 177.0, 123.0), false, false);
        net_.setInput(blob);
        cv::Mat out = net_.forward();                         // [1, 1, N, 7]
        cv::Mat det(out.size[2], out.size[3], CV_32F, out.ptr<float>());
        for (int i = 0; i < det.rows; ++i) {
            float conf = det.at<float>(i, 2);
            if (conf < threshold_) continue;
            int x1 = static_cast<int>(det.at<float>(i, 3) * frame.cols);
            int y1 = static_cast<int>(det.at<float>(i, 4) * frame.rows);
            int x2 = static_cast<int>(det.at<float>(i, 5) * frame.cols);
            int y2 = static_cast<int>(det.at<float>(i, 6) * frame.rows);
            cv::Rect box = cv::Rect(cv::Point(x1, y1), cv::Point(x2, y2)) & cv::Rect(0, 0, frame.cols, frame.rows);
            if (!box.empty()) faces.push_back({box, conf});
        }
    }
    // штучна затримка для демонстрації різниці між одно- та багатопотоковим режимами
    if (delayMs_ > 0) std::this_thread::sleep_for(std::chrono::milliseconds(delayMs_));
    lastMs_ = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    return faces;
}
