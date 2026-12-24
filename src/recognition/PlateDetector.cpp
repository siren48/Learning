#include "recognition/PlateDetector.h"
#include "config.h"
#include <algorithm>


using namespace std;
using namespace cv;

PlateDetector::PlateDetector(const string& modelPath, int inputSize, float confThres, float nmsThres)
    : input_size(inputSize), conf_thres(confThres), nms_thres(nmsThres) 
{
    net = dnn::readNetFromONNX(modelPath);
    net.setPreferableBackend(dnn::DNN_BACKEND_OPENCV);
    net.setPreferableTarget(dnn::DNN_TARGET_CPU);
}

vector<Detection> PlateDetector::detect(const Mat& img){
    vector<Detection> result;
    if(img.empty()) return result;
    // leterbox
    float scale = min(input_size / img.rows, input_size / img.cols);
    int newW = img.cols * scale;
    int newH = img.rows * scale;
    int padX = (input_size - newW) / 2;
    int padY = (input_size - newH) / 2;
    Mat resized;
    cv::resize(img, resized, Size(input_size, input_size));
    Mat canvas = Mat::zeros(Size(input_size, input_size), CV_8UC3);
    canvas.setTo(Scalar(114, 114, 114));
    resized.copyTo(canvas(Rect(padX, padY, newW, newH)));

    // blob
    Mat blob = dnn::blobFromImage(canvas, 1.0/255.0, Size(input_size,input_size), Scalar(), true, false);
    net.setInput(blob);
    Mat out = net.forward();
    
    // decode
    int numCands = out.size[2];
    Mat t;
    Mat m(out.size[1], out.size[2], CV_32F, out.ptr<float>());
    transpose(m, t);
    // candidate1: cx | cy | w | h | score
    vector<Rect> boxes;
    vector<float> scores;
    for(int i = 0; i < numCands; i++){
        const float* cands = t.ptr<float>(i);
        float score = cands[4];
        if(score < conf_thres) continue;
        float cx = (cands[0] - padX)*scale;
        float cy = (cands[1] - padY)*scale;
        float w = cands[2]*scale;
        float h = cands[3]*scale;

        boxes.emplace_back((int)(cx - w/2), (int)(cy - h/2), (int)w, (int)h);
        scores.push_back(score);
    }
    //nms
    vector<int> indices;
    dnn::NMSBoxes(boxes, scores, conf_thres, nms_thres, indices);
    
    Rect imgRect(0, 0, img.cols, img.rows);
    for(int idx : indices){
        Rect r = boxes[idx] & imgRect;
        if(r.width > 0 && r.height > 0){
            result.push_back({r, scores[idx]});
        }
    }
    return result;
}
bool PlateDetector::compareConf(const Detection& a, const Detection& b){
    return (a.confidence > b.confidence);
}

bool PlateDetector::cropBest(const Mat& img, Mat& plate){
    vector<Detection> dets = detect(img);
    if(dets.empty()) return 0;
    auto best = max_element(dets.begin(), dets.end(), compareConf);//iterator con trỏ cho container
    plate = img(best -> box).clone();
    return 1;
}
