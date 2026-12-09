#include "FrameProcessor.hpp"

#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/highgui.hpp>
#include <algorithm>
#include <cstdio>

FrameProcessor::FrameProcessor(const std::string& overlayPath) {
    overlay_ = cv::imread(overlayPath, cv::IMREAD_UNCHANGED);
    if (overlay_.empty()) {                         // запасний варіант, якщо PNG немає
        overlay_ = cv::Mat(120, 120, CV_8UC4, cv::Scalar(0, 0, 0, 0));
        cv::circle(overlay_, {60, 60}, 55, cv::Scalar(0, 200, 255, 220), cv::FILLED);
        cv::putText(overlay_, "PiP", {25, 72}, cv::FONT_HERSHEY_SIMPLEX, 1.2, cv::Scalar(40, 40, 40, 255), 3);
    } else if (overlay_.channels() == 3) {
        cv::cvtColor(overlay_, overlay_, cv::COLOR_BGR2BGRA);
    }
}

cv::Mat FrameProcessor::process(const cv::Mat& frame, KeyProcessor& keys) {
    // FPS (згладжений)
    auto now = std::chrono::steady_clock::now();
    double dt = std::chrono::duration<double>(now - last_).count();
    last_ = now;
    if (dt > 0) fps_ = fps_ == 0.0 ? 1.0 / dt : 0.9 * fps_ + 0.1 / dt;
    ++frameCount_;

    if (keys.clearRequested()) shapes_.clear();
    if (keys.toggleShapeRequested()) drawRect_ = !drawRect_;
    if (int s = keys.zoomStep()) zoom_ = std::clamp(zoom_ * (s > 0 ? 1.1 : 1 / 1.1), 1.0, 8.0);
    if (keys.lastArrow() != Arrow::None) { shownArrow_ = keys.lastArrow(); arrowFrames_ = 15; }

    cv::Mat img = frame.clone();
    applyBrightness(img);
    cv::Mat out = applyMode(img, keys);
    if (out.channels() == 1) cv::cvtColor(out, out, cv::COLOR_GRAY2BGR);

    drawShapes(out);
    drawArrow(out);
    if (keys.showInfo()) drawInfo(out, frame, keys.mode());
    if (keys.showHelp()) drawHelp(out);
    return out;
}

void FrameProcessor::applyBrightness(cv::Mat& img) const {
    if (brightness_ == 100) return;
    img.convertTo(img, -1, 1.0, (brightness_ - 100) * 1.5);
}

void FrameProcessor::moveByArrow(cv::Point& p, Arrow a, int step, const cv::Size& b) const {
    if (a == Arrow::Left) p.x -= step;
    if (a == Arrow::Right) p.x += step;
    if (a == Arrow::Up) p.y -= step;
    if (a == Arrow::Down) p.y += step;
    p.x = std::clamp(p.x, 0, b.width - 1);
    p.y = std::clamp(p.y, 0, b.height - 1);
}

cv::Mat FrameProcessor::applyMode(const cv::Mat& img, KeyProcessor& keys) {
    cv::Mat out, gray;
    const Arrow arrow = keys.lastArrow();
    switch (keys.mode()) {
        case Mode::Normal:
        case Mode::Draw:
            return img;

        case Mode::Face:
            out = img.clone();
            drawFaces(out);
            return out;

        case Mode::Invert:
            cv::bitwise_not(img, out);
            return out;

        case Mode::Blur: {
            int k = std::max(1, param_ / 2) * 2 + 1;                 // непарне ядро 3..101
            cv::GaussianBlur(img, out, {k, k}, 0);
            return out;
        }
        case Mode::Canny:
            cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);
            cv::GaussianBlur(gray, gray, {5, 5}, 0);
            cv::Canny(gray, out, param_, param_ * 3);
            return out;

        case Mode::Sobel: {
            cv::Mat gx, gy;
            cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);
            cv::Sobel(gray, gx, CV_16S, 1, 0, 3);
            cv::Sobel(gray, gy, CV_16S, 0, 1, 3);
            cv::convertScaleAbs(gx, gx);
            cv::convertScaleAbs(gy, gy);
            cv::addWeighted(gx, 0.5, gy, 0.5, 0, out);
            return out;
        }
        case Mode::Threshold:
            cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);
            cv::threshold(gray, out, param_ * 2.55, 255, cv::THRESH_BINARY);
            return out;

        case Mode::Quantize: {
            int levels = std::clamp(param_ / 10 + 2, 2, 12);            // 2..12 рівнів на канал
            int step = 256 / levels;
            img.convertTo(out, CV_8U, 1.0 / step);
            out.convertTo(out, CV_8U, step, step / 2);
            return out;
        }
        case Mode::Glitch: {
            int s = std::max(1, param_ / 3);
            std::vector<cv::Mat> ch;
            cv::split(img, ch);                                         // B, G, R
            cv::Mat shiftB = (cv::Mat_<double>(2, 3) << 1, 0, -s, 0, 1, 0);
            cv::Mat shiftR = (cv::Mat_<double>(2, 3) << 1, 0, s, 0, 1, 0);
            cv::Mat shiftG = (cv::Mat_<double>(2, 3) << 1, 0, 0, 0, 1, -s / 2);
            cv::warpAffine(ch[0], ch[0], shiftB, img.size());
            cv::warpAffine(ch[2], ch[2], shiftR, img.size());
            cv::warpAffine(ch[1], ch[1], shiftG, img.size());
            cv::merge(ch, out);
            // випадкові горизонтальні «розриви»
            for (int i = 0; i < 4; ++i) {
                int y = cv::theRNG().uniform(0, out.rows - 10), h = cv::theRNG().uniform(3, 10);
                int dx = cv::theRNG().uniform(-s * 2, s * 2 + 1);
                cv::Mat band = out.rowRange(y, y + h).clone();
                cv::Mat m = (cv::Mat_<double>(2, 3) << 1, 0, dx, 0, 1, 0);
                cv::warpAffine(band, out.rowRange(y, y + h), m, band.size(), cv::INTER_NEAREST, cv::BORDER_WRAP);
            }
            return out;
        }
        case Mode::Crosshair:
            if (cross_.x < 0) cross_ = {img.cols / 2, img.rows / 2};
            moveByArrow(cross_, arrow, 10, img.size());
            out = img.clone();
            drawCrosshair(out);
            return out;

        case Mode::PiP:
            moveByArrow(overlayPos_, arrow, 15, {img.cols - overlay_.cols, img.rows - overlay_.rows});
            out = img.clone();
            drawOverlay(out);
            return out;

        case Mode::Rotate: {
            if (arrow == Arrow::Left) angle_ += 3;
            if (arrow == Arrow::Right) angle_ -= 3;
            if (arrow == Arrow::Up || arrow == Arrow::Down) angle_ = 0;
            cv::Mat r = cv::getRotationMatrix2D({img.cols / 2.0f, img.rows / 2.0f}, angle_, 1.0);
            cv::warpAffine(img, out, r, img.size());
            return out;
        }
        case Mode::Zoom: {
            if (arrow == Arrow::Up) zoom_ = std::min(8.0, zoom_ * 1.1);
            if (arrow == Arrow::Down) zoom_ = std::max(1.0, zoom_ / 1.1);
            if (zoomCenter_.x < 0) zoomCenter_ = {img.cols / 2, img.rows / 2};
            int w = static_cast<int>(img.cols / zoom_), h = static_cast<int>(img.rows / zoom_);
            int x = std::clamp(zoomCenter_.x - w / 2, 0, img.cols - w);
            int y = std::clamp(zoomCenter_.y - h / 2, 0, img.rows - h);
            cv::resize(img(cv::Rect(x, y, w, h)), out, img.size(), 0, 0, cv::INTER_LINEAR);
            return out;
        }
    }
    return img;
}

void FrameProcessor::onMouse(int event, int x, int y, int flags) {
    if (event == cv::EVENT_LBUTTONDOWN) {
        dragging_ = true;
        dragStart_ = dragNow_ = {x, y};
    } else if (event == cv::EVENT_MOUSEMOVE && dragging_) {
        dragNow_ = {x, y};
    } else if (event == cv::EVENT_LBUTTONUP && dragging_) {
        dragging_ = false;
        shapes_.push_back({drawRect_, dragStart_, {x, y}});
    } else if (event == cv::EVENT_MOUSEWHEEL) {
        int delta = cv::getMouseWheelDelta(flags);
        zoom_ = std::clamp(zoom_ * (delta > 0 ? 1.1 : 1 / 1.1), 1.0, 8.0);
        zoomCenter_ = {x, y};
    }
}

void FrameProcessor::drawShapes(cv::Mat& img) const {
    auto draw = [&](const Shape& s, const cv::Scalar& c) {
        if (s.isRect) cv::rectangle(img, s.a, s.b, c, 2);
        else cv::line(img, s.a, s.b, c, 2, cv::LINE_AA);
    };
    for (const auto& s : shapes_) draw(s, {0, 255, 0});
    if (dragging_) draw({drawRect_, dragStart_, dragNow_}, {0, 255, 255});
}

void FrameProcessor::drawCrosshair(cv::Mat& img) const {
    const cv::Scalar c(0, 0, 255);
    cv::line(img, {cross_.x - 25, cross_.y}, {cross_.x + 25, cross_.y}, c, 2);
    cv::line(img, {cross_.x, cross_.y - 25}, {cross_.x, cross_.y + 25}, c, 2);
    cv::circle(img, cross_, 15, c, 1, cv::LINE_AA);
    cv::putText(img, cv::format("(%d, %d)", cross_.x, cross_.y), cross_ + cv::Point(20, -20),
                cv::FONT_HERSHEY_SIMPLEX, 0.5, c, 1, cv::LINE_AA);
}

void FrameProcessor::drawOverlay(cv::Mat& img) const {
    cv::Rect roi(overlayPos_, overlay_.size());
    roi &= cv::Rect(0, 0, img.cols, img.rows);
    if (roi.empty()) return;
    cv::Mat dst = img(roi);
    cv::Mat src = overlay_(cv::Rect(0, 0, roi.width, roi.height));
    for (int y = 0; y < roi.height; ++y)
        for (int x = 0; x < roi.width; ++x) {
            const auto& p = src.at<cv::Vec4b>(y, x);
            double a = p[3] / 255.0;
            auto& d = dst.at<cv::Vec3b>(y, x);
            for (int c = 0; c < 3; ++c) d[c] = cv::saturate_cast<uchar>(a * p[c] + (1 - a) * d[c]);
        }
    cv::rectangle(img, roi, {255, 255, 255}, 1);
}

void FrameProcessor::drawArrow(cv::Mat& img) const {
    if (arrowFrames_ <= 0 || shownArrow_ == Arrow::None) return;
    cv::Point c(img.cols - 60, img.rows - 60), d;
    switch (shownArrow_) {
        case Arrow::Left: d = {-35, 0}; break;
        case Arrow::Right: d = {35, 0}; break;
        case Arrow::Up: d = {0, -35}; break;
        case Arrow::Down: d = {0, 35}; break;
        default: return;
    }
    cv::circle(img, c, 45, {40, 40, 40}, cv::FILLED);
    cv::arrowedLine(img, c - d, c + d, {0, 255, 255}, 5, cv::LINE_AA, 0, 0.4);
    const_cast<FrameProcessor*>(this)->arrowFrames_--;
}

void FrameProcessor::drawInfo(cv::Mat& img, const cv::Mat& source, Mode mode) const {
    cv::Scalar mean = cv::mean(source);
    double gray = (mean[0] + mean[1] + mean[2]) / 3.0;
    std::vector<std::string> lines = {
        "Mode: " + KeyProcessor::modeName(mode),
        cv::format("Frame: %lld   FPS: %.1f", frameCount_, fps_),
        cv::format("Mean I: %.1f  (B %.0f G %.0f R %.0f)", gray, mean[0], mean[1], mean[2]),
    };
    if (mode == Mode::Draw) lines.push_back(std::string("Shape: ") + (drawRect_ ? "rectangle" : "line") + "  (t - toggle, c - clear)");
    if (mode == Mode::Rotate) lines.push_back(cv::format("Angle: %.0f deg", angle_));
    if (mode == Mode::Zoom) lines.push_back(cv::format("Zoom: x%.2f", zoom_));
    if (mode == Mode::Face)
        lines.push_back(cv::format("Detector: %s  (g)  faces: %zu  %.0f ms",
                                   threaded_ ? "multi-thread" : "single-thread", faces_.size(), inferenceMs_));
    cv::rectangle(img, {5, 5}, {390, 12 + 22 * static_cast<int>(lines.size())}, {0, 0, 0}, cv::FILLED);
    for (size_t i = 0; i < lines.size(); ++i)
        cv::putText(img, lines[i], {12, 25 + 22 * static_cast<int>(i)}, cv::FONT_HERSHEY_SIMPLEX, 0.5,
                    {255, 255, 255}, 1, cv::LINE_AA);
}

void FrameProcessor::drawHelp(cv::Mat& img) const {
    static const std::vector<std::string> help = {
        "0 normal 1 invert 2 blur 3 canny 4 sobel 5 threshold p quantize",
        "6 glitch  7 draw  8 crosshair  9 PiP  r rotate  z zoom  f face",
        "arrows: move / rotate / zoom   wheel, +/-: zoom",
        "t line/rect  c clear  g thread mode  i info  h help  q/Esc quit",
    };
    int y0 = img.rows - 20 - 22 * static_cast<int>(help.size());
    cv::rectangle(img, {5, y0 - 18}, {img.cols - 5, img.rows - 10}, {0, 0, 0}, cv::FILLED);
    for (size_t i = 0; i < help.size(); ++i)
        cv::putText(img, help[i], {12, y0 + 22 * static_cast<int>(i)}, cv::FONT_HERSHEY_SIMPLEX, 0.5,
                    {0, 255, 255}, 1, cv::LINE_AA);
}

void FrameProcessor::setFaces(std::vector<Detection> faces, bool threaded, double inferenceMs) {
    faces_ = std::move(faces);
    threaded_ = threaded;
    inferenceMs_ = inferenceMs;
}

void FrameProcessor::drawFaces(cv::Mat& img) const {
    for (const auto& d : faces_) {
        cv::rectangle(img, d.box, {0, 255, 0}, 2);
        std::string label = cv::format("face %.0f%%", d.confidence * 100);
        int base = 0;
        cv::Size ts = cv::getTextSize(label, cv::FONT_HERSHEY_SIMPLEX, 0.55, 1, &base);
        cv::Point org(d.box.x, std::max(ts.height + 4, d.box.y - 4));
        cv::rectangle(img, org + cv::Point(0, base), org + cv::Point(ts.width, -ts.height - 2), {0, 255, 0}, cv::FILLED);
        cv::putText(img, label, org, cv::FONT_HERSHEY_SIMPLEX, 0.55, {0, 0, 0}, 1, cv::LINE_AA);
    }
}
