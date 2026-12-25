#include "recognition/CharRecognizer.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>

// ---------------- Constructor ----------------
CharRecognizer::CharRecognizer(const std::string& modelPath,const std::string& classTable,int inputSize, float confThres, float nmsThres)
    : input_size(inputSize),conf_thres(confThres),nms_thres(nmsThres),classes(classTable)
{
    net = cv::dnn::readNetFromONNX(modelPath);
    net.setPreferableBackend(cv::dnn::DNN_BACKEND_OPENCV);
    net.setPreferableTarget(cv::dnn::DNN_TARGET_CPU);
}

std::vector<CharDet> CharRecognizer::detectChars(const cv::Mat& plate)
{
    std::vector<CharDet> result;
    if (plate.empty()) return result;

    //letterbox
    float scale = std::min(static_cast<float>(input_size) / plate.cols , static_cast<float>(input_size) / plate.rows);
    int newW = (int)(std::round(plate.cols * scale));
    int newH = (int)(std::round(plate.rows * scale));
    int padX = (input_size - newW) / 2;
    int padY = (input_size - newH) / 2;

    cv::Mat resized;
    cv::resize(plate, resized, cv::Size(newW, newH));
    cv::Mat canvas(input_size, input_size, CV_8UC3);
    canvas.setTo(cv::Scalar(114,114,114));
    resized.copyTo(canvas(cv::Rect(padX, padY, newW, newH)));

    //blob
    cv::Mat blob = cv::dnn::blobFromImage(canvas, 1.0 / 255.0,cv::Size(input_size, input_size),cv::Scalar(), true, false);
    net.setInput(blob);
    cv::Mat out = net.forward();          

    //decode
    int rows = out.size[1];                    
    int cols = out.size[2];                    
    int nc = rows - 4;
    if (nc != static_cast<int>(classes.size()))
        throw std::runtime_error("CHAR_CLASSES co " + std::to_string(classes.size()) +
                                 " ky tu nhung model co " + std::to_string(nc) + " class");

    cv::Mat m(rows, cols, CV_32F, out.ptr<float>());
    cv::Mat t;
    cv::transpose(m, t);
    std::vector<cv::Rect> boxes;
    std::vector<float> scores;
    std::vector<int> ids;
    for (int i = 0; i < cols; ++i) {
        const float* p = t.ptr<float>(i);      // cx, cy, w, h, score_0..score_nc-1
        const float* clsScores = p + 4;
        int best = (int)(std::max_element(clsScores, clsScores + nc) - clsScores);
        float score = clsScores[best];
        if (score < conf_thres) continue;

        float cx = (p[0] - padX) / scale;
        float cy = (p[1] - padY) / scale;
        float w  = p[2] / scale;
        float h  = p[3] / scale;

        boxes.emplace_back((itn)(cx - w / 2), (int)(cy - h / 2),
                           (int)(w), (int)(h));
        scores.push_back(score);
        ids.push_back(best);
    }

    //nms
    std::vector<int> indices;
    cv::dnn::NMSBoxes(boxes, scores, conf_thres, nms_thres, indices);

    cv::Rect imgRect(0, 0, plate.cols, plate.rows);
    for (int idx : indices) {
        cv::Rect r = boxes[idx] & imgRect;
        if (r.width > 0 && r.height > 0)
            result.push_back({r, ids[idx], scores[idx]});
    }
    return result;
}

std::string CharRecognizer::buildString(std::vector<CharDet>& dets)
{
    if (dets.empty()) return "";

    auto cyOf = [](const CharDet& d) { return d.box.y + d.box.height / 2.0f; };
    auto cxOf = [](const CharDet& d) { return d.box.x + d.box.width / 2.0f; };

    float minCy = cyOf(dets[0]), maxCy = minCy, sumH = 0;
    for (const auto& d : dets) {
        minCy = std::min(minCy, cyOf(d));
        maxCy = std::max(maxCy, cyOf(d));
        sumH += d.box.height;
    }
    float avgH = sumH / dets.size();

    std::vector<CharDet> top, bottom;
    if ((maxCy - minCy) > 0.7f * avgH) {            // biển 2 dòng
        float mid = (minCy + maxCy) / 2.0f;
        for (const auto& d : dets)
            (cyOf(d) < mid ? top : bottom).push_back(d);
    } else {                                         // biển 1 dòng
        top = dets;
    }

    auto byX = [&](const CharDet& a, const CharDet& b) { return cxOf(a) < cxOf(b); };
    std::sort(top.begin(), top.end(), byX);
    std::sort(bottom.begin(), bottom.end(), byX);

    std::string s;
    for (const auto& d : top)    s += classes[d.classId];
    for (const auto& d : bottom) s += classes[d.classId];
    return s;
}

// ---------------- read ----------------
std::string CharRecognizer::read(const cv::Mat& plate)
{
    std::vector<CharDet> dets = detectChars(plate);
    return buildString(dets);
}