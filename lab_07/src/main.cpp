#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <string>
#include <thread>

#include "CameraProvider.hpp"
#include "Display.hpp"
#include "FaceDetector.hpp"
#include "FrameProcessor.hpp"
#include "KeyProcessor.hpp"

namespace {
const std::string kProto = "models/deploy.prototxt";
const std::string kModel = "models/res10_300x300_ssd_iter_140000.caffemodel";

// Один крок детекції облич: у багатопотоковому режимі кадр лише передається у фоновий потік,
// а для малювання береться останній відомий результат; в однопотоковому — детекція блокує цикл.
void updateFaces(FaceDetector& detector, FrameProcessor& processor, const KeyProcessor& keys,
                 const cv::Mat& frame) {
    if (keys.mode() != Mode::Face) return;
    if (keys.threaded()) {
        detector.submit(frame);
        processor.setFaces(detector.latest(), true, detector.lastInferenceMs());
    } else {
        processor.setFaces(detector.detect(frame), false, detector.lastInferenceMs());
    }
}

int selftest(CameraProvider& camera, KeyProcessor& keys, FrameProcessor& processor,
             FaceDetector& detector, const std::string& dir) {
    std::filesystem::create_directories(dir);
    const std::string modeKeys = "012345p6789rz";
    const int arrowKeys[] = {65363, 65364, 65361};
    for (char k : modeKeys) {
        keys.process(k);
        cv::Mat out;
        for (int f = 0; f < 10; ++f) {
            keys.process(f < 3 ? arrowKeys[f] : -1);
            out = processor.process(camera.getFrame(), keys);
        }
        cv::imwrite(dir + "/mode_" + std::string(1, k) + ".png", out);
        std::cout << "OK  " << KeyProcessor::modeName(keys.mode()) << std::endl;
    }
    // Порівняння одно- та багатопотокової детекції: середній час одного кадру головного циклу
    keys.process('f');
    for (bool threaded : {true, false}) {
        if (keys.threaded() != threaded) keys.process('g');
        const int frames = threaded ? 60 : 6;         // ~2 с відео при 30 FPS
        cv::Mat out;
        double busy = 0.0;                             // час роботи головного циклу без очікування
        for (int f = 0; f < frames; ++f) {
            auto t0 = std::chrono::steady_clock::now();
            cv::Mat frame = camera.getFrame();
            updateFaces(detector, processor, keys, frame);
            out = processor.process(frame, keys);
            busy += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            std::this_thread::sleep_for(std::chrono::milliseconds(33));   // імітація 30 FPS камери
        }
        double ms = busy / frames;
        cv::imwrite(dir + std::string("/face_") + (threaded ? "multi" : "single") + ".png", out);
        std::cout << (threaded ? "Face multi-thread : " : "Face single-thread: ") << ms
                  << " ms/frame, faces: " << detector.latest().size() << std::endl;
    }
    return 0;
}
}  // namespace

// Використання:
//   camera_app [джерело]                 джерело: індекс камери (0 за замовчуванням) або шлях до відеофайлу
//   camera_app [джерело] --selftest DIR  без вікна: прогнати всі режими і зберегти кадри у DIR
int main(int argc, char** argv) {
    std::string source = argc > 1 ? argv[1] : "0";
    std::string selftestDir;
    for (int i = 1; i + 1 < argc; ++i)
        if (std::string(argv[i]) == "--selftest") selftestDir = argv[i + 1];

    CameraProvider camera(source);
    if (!camera.isOpened()) return 1;

    KeyProcessor keys;
    FrameProcessor processor("assets/overlay.png");
    FaceDetector detector(kProto, kModel, 0.5f, 500);   // 500 мс штучної затримки
    detector.start();                                    // фоновий потік детекції

    if (!selftestDir.empty()) return selftest(camera, keys, processor, detector, selftestDir);

    Display display("Lab 7 - face detection (h - help)", processor);
    while (true) {
        cv::Mat frame = camera.getFrame();
        if (frame.empty()) { std::cerr << "Порожній кадр — завершення." << std::endl; break; }

        updateFaces(detector, processor, keys, frame);
        display.show(processor.process(frame, keys));

        if (!keys.process(cv::waitKeyEx(1))) break;
    }
    detector.stop();                                     // коректне завершення потоку
    cv::destroyAllWindows();
    return 0;
}
