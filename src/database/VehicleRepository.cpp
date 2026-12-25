#include "database/VehicleRepository.h"
#include "database/SearchEngine.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>

// 1. Khởi tạo kho dữ liệu: tự động nạp toàn bộ lịch sử từ file CSV lên RAM
VehicleRepository::VehicleRepository(const std::string& filePath) : dataFile_(filePath) { loadFromFile(); }

// 2. Xử lý XE VÀO BÃI
bool VehicleRepository::addVehicle(const std::string& plate, VehicleType type) {
    std::string key = SearchEngine::normalizePlate(plate); // Chuẩn hóa biển số (bỏ dấu gạch, viết hoa)
    if (key.empty() || getCurrentCount() >= config::MAX_CAPACITY) return false; // Chặn nếu rỗng hoặc bãi đầy
    for (const auto& v : vehicles_)
        if (v.isParked() && SearchEngine::normalizePlate(v.licensePlate) == key) return false; // Chặn trùng xe đang gửi
    vehicles_.push_back({plate, type, std::time(nullptr), 0, ParkingStatus::IN_PARKING, 0.0}); // Lưu biển số gốc để hiển thị đẹp
    saveToFile(); // Đồng bộ ngay xuống file CSV tránh mất dữ liệu
    return true;
}

// 3. Xử lý XE RA BÃI & TÍNH TIỀN
bool VehicleRepository::checkoutVehicle(const std::string& plate, double& outFee) {
    std::string key = SearchEngine::normalizePlate(plate);
    for (auto& v : vehicles_) {
        if (v.isParked() && SearchEngine::normalizePlate(v.licensePlate) == key) {
            v.checkOutTime = std::time(nullptr); // Ghi nhận giờ ra
            v.status = ParkingStatus::EXITED;    // Đổi trạng thái thành đã rời bãi
            outFee = v.fee = calculateFee(v.type, v.checkInTime, v.checkOutTime); // Tính phí & trả ra biến outFee
            saveToFile();
            return true;
        }
    }
    return false;
}

// 4. XÓA BẢN GHI theo biển số (dùng kỹ thuật Erase-Remove Idiom của C++)
bool VehicleRepository::removeVehicle(const std::string& plate) {
    std::string key = SearchEngine::normalizePlate(plate);
    auto it = std::remove_if(vehicles_.begin(), vehicles_.end(),
        [&](const Vehicle& v) { return SearchEngine::normalizePlate(v.licensePlate) == key; });
    if (it == vehicles_.end()) return false;
    vehicles_.erase(it, vehicles_.end());
    saveToFile();
    return true;
}

// 5. Trả về danh sách chỉ đọc (const&) cho SearchEngine truy vấn, không tốn bộ nhớ copy
const std::vector<Vehicle>& VehicleRepository::getAllVehicles() const { return vehicles_; }

// 6. Đếm số xe hiện đang đỗ trong bãi (IN_PARKING)
int VehicleRepository::getCurrentCount() const {
    return static_cast<int>(std::count_if(vehicles_.begin(), vehicles_.end(), [](const Vehicle& v) { return v.isParked(); }));
}

// 7. ĐỌC DỮ LIỆU TỪ CSV LÊN RAM
void VehicleRepository::loadFromFile() {
    vehicles_.clear();
    std::ifstream file(dataFile_);
    std::string line, p, t, inT, outT, st, f;
    if (!std::getline(file, line)) return; // Bỏ qua dòng tiêu đề (header) đầu file
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back(); // Xóa ký tự '\r' thừa trên Windows (CRLF)
        std::stringstream ss(line); // Tách từng cột ngăn cách bởi dấu phẩy ','
        if (std::getline(ss, p, ',') && std::getline(ss, t, ',') && std::getline(ss, inT, ',') &&
            std::getline(ss, outT, ',') && std::getline(ss, st, ',') && std::getline(ss, f, ',')) {
            try { // Bọc try-catch để bỏ qua dòng lỗi định dạng, không làm sập chương trình
                vehicles_.push_back({p, t == "CAR" ? VehicleType::CAR : VehicleType::MOTORBIKE,
                    static_cast<std::time_t>(std::stoll(inT)), static_cast<std::time_t>(std::stoll(outT)),
                    st == "EXITED" ? ParkingStatus::EXITED : ParkingStatus::IN_PARKING, std::stod(f)});
            } catch (...) {}
        }
    }
}

// 8. GHI DỮ LIỆU TỪ RAM XUỐNG CSV
void VehicleRepository::saveToFile() const {
    std::error_code ec;
    if (auto dir = std::filesystem::path(dataFile_).parent_path(); !dir.empty())
        std::filesystem::create_directories(dir, ec); // Tự động tạo thư mục cha (VD: data/) nếu chưa có
    std::ofstream file(dataFile_, std::ios::trunc); // Mở file chế độ ghi đè toàn bộ
    if (!file) return;
    file << "licensePlate,type,checkInTime,checkOutTime,status,fee\n";
    for (const auto& v : vehicles_)
        file << v.licensePlate << ',' << (v.type == VehicleType::CAR ? "CAR" : "MOTORBIKE") << ','
             << v.checkInTime << ',' << v.checkOutTime << ','
             << (v.status == ParkingStatus::EXITED ? "EXITED" : "IN_PARKING") << ',' << v.fee << '\n';
}

// 9. TÍNH PHÍ GỬI XE: làm tròn lên theo giờ (std::ceil), tối thiểu 1 giờ
double VehicleRepository::calculateFee(VehicleType type, std::time_t in, std::time_t out) {
    long long hrs = std::max(1LL, static_cast<long long>(std::ceil(std::difftime(out, in) / 3600.0)));
    return hrs * (type == VehicleType::CAR ? config::CAR_RATE_PER_HOUR : config::MOTORBIKE_RATE_PER_HOUR);
}
