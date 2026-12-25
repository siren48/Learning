#pragma once
#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include <string>
#include <vector>
#include "config.h"

struct CharDet {
    cv::Rect box;
    int classId;
    float confidence;
};

class CharRecognizer {
private:
    cv::dnn::Net net;
    int input_size;
    float conf_thres;
    float nms_thres;
    std::string classes;                         

    std::vector<CharDet> detectChars(const cv::Mat& plate);
    std::string buildString(std::vector<CharDet>& dets);

public:
    explicit CharRecognizer(const std::string& modelPath,
                            const std::string& classTable = config::CHAR_CLASSES,
                            int inputSize   = config::CHAR_INPUT_SIZE,
                            float confThres = config::CHAR_CONF_THRES,
                            float nmsThres  = config::CHAR_NMS_THRES);

    std::string read(const cv::Mat& plate);  
};