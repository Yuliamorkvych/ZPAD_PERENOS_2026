#include "KeyProcessor.hpp"

namespace {
// Коди стрілок від cv::waitKeyEx: Linux (GTK/Qt) та Windows.
Arrow arrowFromKey(int key) {
    switch (key) {
        case 65361: case 2424832: return Arrow::Left;
        case 65362: case 2490368: return Arrow::Up;
        case 65363: case 2555904: return Arrow::Right;
        case 65364: case 2621440: return Arrow::Down;
        default: return Arrow::None;
    }
}
}  // namespace

bool KeyProcessor::process(int key) {
    arrow_ = Arrow::None;
    if (key < 0) return true;

    arrow_ = arrowFromKey(key);
    if (arrow_ != Arrow::None) return true;

    switch (key & 0xFF) {
        case 27: case 'q': return false;                 // Esc / q — вихід
        case '0': mode_ = Mode::Normal; break;
        case '1': mode_ = Mode::Invert; break;
        case '2': mode_ = Mode::Blur; break;
        case '3': mode_ = Mode::Canny; break;
        case '4': mode_ = Mode::Sobel; break;
        case '5': mode_ = Mode::Threshold; break;
        case '6': mode_ = Mode::Glitch; break;
        case '7': mode_ = Mode::Draw; break;
        case '8': mode_ = Mode::Crosshair; break;
        case '9': mode_ = Mode::PiP; break;
        case 'p': mode_ = Mode::Quantize; break;
        case 'r': mode_ = Mode::Rotate; break;
        case 'z': mode_ = Mode::Zoom; break;
        case 'f': mode_ = Mode::Face; break;
        case 'g': threaded_ = !threaded_; break;
        case 'i': showInfo_ = !showInfo_; break;
        case 'h': showHelp_ = !showHelp_; break;
        case 'c': clear_ = true; break;
        case 't': toggleShape_ = true; break;
        case '+': case '=': zoomStep_ = +1; break;
        case '-': case '_': zoomStep_ = -1; break;
        default: break;
    }
    return true;
}

bool KeyProcessor::clearRequested() { bool v = clear_; clear_ = false; return v; }
bool KeyProcessor::toggleShapeRequested() { bool v = toggleShape_; toggleShape_ = false; return v; }
int KeyProcessor::zoomStep() { int v = zoomStep_; zoomStep_ = 0; return v; }

std::string KeyProcessor::modeName(Mode m) {
    switch (m) {
        case Mode::Normal: return "0 Normal";
        case Mode::Invert: return "1 Invert";
        case Mode::Blur: return "2 Gaussian blur";
        case Mode::Canny: return "3 Canny";
        case Mode::Sobel: return "4 Sobel";
        case Mode::Threshold: return "5 Threshold";
        case Mode::Quantize: return "p Quantize";
        case Mode::Glitch: return "6 Glitch";
        case Mode::Draw: return "7 Draw (mouse)";
        case Mode::Crosshair: return "8 Crosshair";
        case Mode::PiP: return "9 Picture-in-picture";
        case Mode::Rotate: return "r Rotate";
        case Mode::Zoom: return "z Zoom";
        case Mode::Face: return "f Face detection";
    }
    return "?";
}
