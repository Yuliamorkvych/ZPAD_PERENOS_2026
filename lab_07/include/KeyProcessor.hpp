#pragma once
#include <string>

// Режими обробки кадру. Перемикаються клавішами (див. README / довідку 'h').
enum class Mode {
    Normal,     // 0  без обробки
    Invert,     // 1  інверсія кольорів (bitwise_not)
    Blur,       // 2  розмиття Гаусса
    Canny,      // 3  виділення країв Canny
    Sobel,      // 4  фільтр Собеля
    Threshold,  // 5  бінаризація (поріг = трекбар Param)
    Quantize,   // p  квантування кольорів (кількість рівнів = трекбар Param)
    Glitch,     // 6  glitch-ефект (зсув каналів R, G, B)
    Draw,       // 7  малювання мишею (лінії / прямокутники)
    Crosshair,  // 8  приціл, що рухається стрілками
    PiP,        // 9  картинка-в-картинці (PNG поверх відео, рух стрілками)
    Rotate,     // r  плавне обертання стрілками
    Zoom,       // z  масштабування колесом миші / стрілками
    Face        // f  детекція облич (ResNet-10 SSD)
};

enum class Arrow { None, Left, Up, Right, Down };

class KeyProcessor {
public:
    // Обробляє код клавіші від cv::waitKeyEx. Повертає false, якщо треба завершити програму.
    bool process(int key);

    Mode mode() const { return mode_; }
    void setMode(Mode m) { mode_ = m; }
    Arrow lastArrow() const { return arrow_; }   // стрілка, натиснута в цьому кадрі
    bool showInfo() const { return showInfo_; }
    bool showHelp() const { return showHelp_; }
    bool threaded() const { return threaded_; }   // 'g' — багатопотоковий / однопотоковий детектор
    bool clearRequested();                       // 'c' — очистити малюнки
    bool toggleShapeRequested();                 // 't' — лінія / прямокутник
    int  zoomStep();                             // '+' / '-'

    static std::string modeName(Mode m);

private:
    Mode mode_ = Mode::Normal;
    Arrow arrow_ = Arrow::None;
    bool showInfo_ = true;
    bool showHelp_ = false;
    bool threaded_ = true;
    bool clear_ = false;
    bool toggleShape_ = false;
    int zoomStep_ = 0;
};
