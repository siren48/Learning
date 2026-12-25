#include "database/VehicleRepository.h"
#include "database/SearchEngine.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
VehicleRepository::VehicleRepository(const std::string& filePath) : dataFile_(filePath) { loadFromFile(); }
bool VehicleRepository::addVehicle(const std::string& plate, VehicleType type) {
    std::string key = SearchEngine::normalizePlate(plate);
    if (key.empty() || getCurrentCount() >= config::MAX_CAPACITY) return false;
    for (const auto& v : vehicles_)
        if (v.isParked() && SearchEngine::normalizePlate(v.licensePlate) == key) return false;
    vehicles_.push_back({plate, type, std::time(nullptr), 0, ParkingStatus::IN_PARKING, 0.0});
    saveToFile();
    return true;
}
bool VehicleRepository::checkoutVehicle(const std::string& plate, double& outFee) {
    std::string key = SearchEngine::normalizePlate(plate);
    for (auto& v : vehicles_) {
        if (v.isParked() && SearchEngine::normalizePlate(v.licensePlate) == key) {
            v.checkOutTime = std::time(nullptr);
            v.status = ParkingStatus::EXITED;
            outFee = v.fee = calculateFee(v.type, v.checkInTime, v.checkOutTime);
            saveToFile();
            return true;
        }
    }
    return false;
}
bool VehicleRepository::removeVehicle(const std::string& plate) {
    std::string key = SearchEngine::normalizePlate(plate);
    auto it = std::remove_if(vehicles_.begin(), vehicles_.end(),
        [&](const Vehicle& v) { return SearchEngine::normalizePlate(v.licensePlate) == key; });
    if (it == vehicles_.end()) return false;
    vehicles_.erase(it, vehicles_.end());
    saveToFile();
    return true;
}
const std::vector<Vehicle>& VehicleRepository::getAllVehicles() const { return vehicles_; }
int VehicleRepository::getCurrentCount() const {
    return static_cast<int>(std::count_if(vehicles_.begin(), vehicles_.end(), [](const Vehicle& v) { return v.isParked(); }));
}
void VehicleRepository::loadFromFile() {
    vehicles_.clear();
    std::ifstream file(dataFile_);
    std::string line, p, t, inT, outT, st, f;
    if (!std::getline(file, line)) return;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::stringstream ss(line);
        if (std::getline(ss, p, ',') && std::getline(ss, t, ',') && std::getline(ss, inT, ',') &&
            std::getline(ss, outT, ',') && std::getline(ss, st, ',') && std::getline(ss, f, ',')) {
            try {
                vehicles_.push_back({p, t == "CAR" ? VehicleType::CAR : VehicleType::MOTORBIKE,
                    static_cast<std::time_t>(std::stoll(inT)), static_cast<std::time_t>(std::stoll(outT)),
                    st == "EXITED" ? ParkingStatus::EXITED : ParkingStatus::IN_PARKING, std::stod(f)});
            } catch (...) {}
        }
    }
}
void VehicleRepository::saveToFile() const {
    std::error_code ec;
    if (auto dir = std::filesystem::path(dataFile_).parent_path(); !dir.empty())
        std::filesystem::create_directories(dir, ec);
    std::ofstream file(dataFile_, std::ios::trunc);
    if (!file) return;
    file << "licensePlate,type,checkInTime,checkOutTime,status,fee\n";
    for (const auto& v : vehicles_)
        file << v.licensePlate << ',' << (v.type == VehicleType::CAR ? "CAR" : "MOTORBIKE") << ','
             << v.checkInTime << ',' << v.checkOutTime << ','
             << (v.status == ParkingStatus::EXITED ? "EXITED" : "IN_PARKING") << ',' << v.fee << '\n';
}
double VehicleRepository::calculateFee(VehicleType type, std::time_t in, std::time_t out) {
    long long hrs = std::max(1LL, static_cast<long long>(std::ceil(std::difftime(out, in) / 3600.0)));
    return hrs * (type == VehicleType::CAR ? config::CAR_RATE_PER_HOUR : config::MOTORBIKE_RATE_PER_HOUR);
}
