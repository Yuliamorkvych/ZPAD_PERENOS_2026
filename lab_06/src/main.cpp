#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <filesystem>
#include <iostream>
#include <string>

#include "CameraProvider.hpp"
#include "Display.hpp"
#include "FrameProcessor.hpp"
#include "KeyProcessor.hpp"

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

    if (!selftestDir.empty()) {                         // перевірка без графічного інтерфейсу
        std::filesystem::create_directories(selftestDir);
        const std::string modeKeys = "012345p6789rz";
        const int arrowKeys[] = {65363, 65364, 65361};
        for (char k : modeKeys) {
            keys.process(k);
            cv::Mat out;
            for (int f = 0; f < 10; ++f) {
                if (f < 3) keys.process(arrowKeys[f]); else keys.process(-1);
                if (k == '7' && f == 0) { processor.onMouse(cv::EVENT_LBUTTONDOWN, 100, 100, 0);
                                          processor.onMouse(cv::EVENT_LBUTTONUP, 300, 250, 0); }
                if (k == 'z' && f == 0) processor.onMouse(cv::EVENT_MOUSEWHEEL, 320, 240, 1 << 16);
                out = processor.process(camera.getFrame(), keys);
            }
            cv::imwrite(selftestDir + "/mode_" + std::string(1, k) + ".png", out);
            std::cout << "OK  " << KeyProcessor::modeName(keys.mode()) << std::endl;
        }
        return 0;
    }

    Display display("Lab 6 - OpenCV camera (h - help)", processor);
    while (true) {
        cv::Mat frame = camera.getFrame();
        if (frame.empty()) { std::cerr << "Порожній кадр — завершення." << std::endl; break; }

        cv::Mat out = processor.process(frame, keys);
        display.show(out);

        int key = cv::waitKeyEx(1);
        if (!keys.process(key)) break;
    }
    cv::destroyAllWindows();
    return 0;
}
