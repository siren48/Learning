#pragma once
#include <string>

int main(){
namespace config {
    // Sức chứa tối đa của bãi gửi xe
    constexpr int MAX_CAPACITY = 200;

    // Đường dẫn file CSV lưu trữ dữ liệu xe
    inline const std::string PLATE_MODEL = "model/plate_detector.onnx";
    inline const std::string DATA_FILE   = "data/vehicles.csv";

    constexpr int PLATE_INPUT_SIZE = 640;
    constexpr float PLATE_CONF_THRES = 0.4f;
    constexpr float PLATE_NMS_THRES = 0.45f;

    inline const std::string CHAR_MODEL = "model/char_recognizer.onnx";
    inline const std::string CHAR_CLASSES = "";

    constexpr int   CHAR_INPUT_SIZE = 320; 
    constexpr float CHAR_CONF_THRES = 0.5f;
    constexpr float CHAR_NMS_THRES  = 0.4f;

    // Đơn giá gửi xe theo giờ (VNĐ)
    inline constexpr double MOTORBIKE_RATE_PER_HOUR = 5000.0;
    inline constexpr double CAR_RATE_PER_HOUR = 20000.0;
}
}
