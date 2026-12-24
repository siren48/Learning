#include <iostream>
#include "recognition/PlateDetector.h"

int main() {
    try {
        PlateDetector det(config::DATA_MODEL);
        cv::Mat img = cv::imread("images/xe.jpg");
        for (auto& d : det.detect(img)) {
            cv::rectangle(img, d.box, {0, 255, 0}, 2);
            std::cout << "conf = " << d.confidence << "\n";
        }
        cv::imshow("Ket qua", img);
        cv::waitKey(0);
    } catch (const std::exception& e) {
        std::cerr << "Loi: " << e.what() << "\n";
        return 1;
    }
}