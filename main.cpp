/**
 * @file main.cpp
 * @brief ERL-HUB: Emergency Response & Logistics Hub (Single-File C++17 Project)
 *
 * Consolidated Object-Oriented Programming (OOP) system demonstrating:
 *  - Unit I:   Classes, encapsulation, static members, constructors/destructors,
 *              dynamic memory management (new[]/delete[]), deep copy constructor,
 *              Rule of Five, and friend class access.
 *  - Unit II:  Operator overloading (+, ==, <, ++, [], =, <<, >>) and
 *              inheritance hierarchies including virtual inheritance (diamond fix).
 *  - Unit III: Runtime polymorphism, abstract base classes, pure virtual methods,
 *              custom exception hierarchy, and generic class/function templates
 *              (PriorityDispatchQueue).
 *  - Unit IV:  Binary file handling (length-prefixed + polymorphic serialization),
 *              STL containers (vector, map, set, deque), and STL algorithms
 *              (sort, find_if, count_if, accumulate, transform, for_each).
 */

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <deque>
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <numeric>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

// ============================================================================
// SECTION 1: CUSTOM EXCEPTIONS (Unit III)
// ============================================================================
namespace erl_hub::exceptions {

/** Base exception for all ERL-HUB domain errors. */
class HubException : public std::exception {
protected:
    std::string message_;

public:
    explicit HubException(std::string message) : message_(std::move(message)) {}
    const char* what() const noexcept override { return message_.c_str(); }
};

class InvalidInputException : public HubException {
public:
    explicit InvalidInputException(const std::string& msg)
        : HubException("Invalid Input: " + msg) {}
};

class EntityNotFoundException : public HubException {
public:
    explicit EntityNotFoundException(const std::string& msg)
        : HubException("Entity Not Found: " + msg) {}
};

class DuplicateIdException : public HubException {
public:
    explicit DuplicateIdException(const std::string& msg)
        : HubException("Duplicate ID: " + msg) {}
};

class InsufficientResourceException : public HubException {
public:
    explicit InsufficientResourceException(const std::string& msg)
        : HubException("Insufficient Resource: " + msg) {}
};

class QueueEmptyException : public HubException {
public:
    explicit QueueEmptyException(const std::string& msg)
        : HubException("Queue Empty: " + msg) {}
};

class FileIOException : public HubException {
public:
    explicit FileIOException(const std::string& msg)
        : HubException("File I/O Error: " + msg) {}
};

} // namespace erl_hub::exceptions

// ============================================================================
// SECTION 2: BINARY I/O & GENERIC UTILITY HELPERS (Units III & IV)
// ============================================================================
namespace erl_hub::utils {

/** Clamps a value to [minVal, maxVal] using a generic function template. */
template <typename T>
T clampValue(T value, T minVal, T maxVal) {
    if (value < minVal) {
        return minVal;
    }
    if (value > maxVal) {
        return maxVal;
    }
    return value;
}

/** Counts elements in any container satisfying predicate pred. */
template <typename Container, typename Predicate>
std::size_t countMatching(const Container& container, Predicate pred) {
    return static_cast<std::size_t>(
        std::count_if(container.begin(), container.end(), pred));
}

/** Writes a POD value in binary form and checks stream state. */
template <typename T>
void writeBinaryPod(std::ostream& out, const T& value) {
    out.write(reinterpret_cast<const char*>(&value), sizeof(T));
    if (!out) {
        throw exceptions::FileIOException("Failed while writing binary record.");
    }
}

/** Reads a POD value in binary form and checks stream state. */
template <typename T>
void readBinaryPod(std::istream& in, T& value) {
    in.read(reinterpret_cast<char*>(&value), sizeof(T));
    if (!in) {
        throw exceptions::FileIOException("Failed while reading binary record.");
    }
}

/** Writes a length-prefixed std::string safely to a binary stream. */
inline void writeBinaryString(std::ostream& out, const std::string& str) {
    const std::uint32_t len = static_cast<std::uint32_t>(str.size());
    writeBinaryPod(out, len);
    if (len > 0) {
        out.write(str.data(), static_cast<std::streamsize>(len));
        if (!out) {
            throw exceptions::FileIOException("Failed while writing binary string.");
        }
    }
}

/** Reads a length-prefixed std::string safely from a binary stream. */
inline std::string readBinaryString(std::istream& in) {
    std::uint32_t len = 0;
    readBinaryPod(in, len);
    constexpr std::uint32_t kMaxStringBytes = 1024U * 1024U;
    if (len > kMaxStringBytes) {
        throw exceptions::FileIOException("Corrupted string length in binary file.");
    }
    std::string str(len, '\0');
    if (len > 0) {
        in.read(&str[0], static_cast<std::streamsize>(len));
        if (!in) {
            throw exceptions::FileIOException("Unexpected EOF while reading binary string.");
        }
    }
    return str;
}

} // namespace erl_hub::utils

// ============================================================================
// SECTION 3: CORE MEMORY & OPERATOR-OVERLOADED TYPES (Units I & II)
// ============================================================================
namespace erl_hub::core {

/**
 * @class TelemetryBuffer
 * @brief Demonstrates manual dynamic memory management (new[]/delete[]),
 *        deep copy constructor, copy assignment, move semantics, and operator[].
 */
class TelemetryBuffer {
private:
    char* sensorTag_;
    int* readings_;
    std::size_t capacity_;
    std::size_t count_;

    static char* duplicateCString(const char* src) {
        const char* safeSrc = (src != nullptr) ? src : "DEFAULT_SENSOR";
        const std::size_t len = std::strlen(safeSrc);
        char* copy = new char[len + 1];
        std::memcpy(copy, safeSrc, len + 1);
        return copy;
    }

public:
    explicit TelemetryBuffer(const char* tag = "CORE_TELEM", std::size_t capacity = 8)
        : sensorTag_(duplicateCString(tag)),
          readings_(nullptr),
          capacity_(capacity == 0 ? 1 : capacity),
          count_(0) {
        readings_ = new int[capacity_]();
    }

    /** Deep copy constructor: allocates independent heap buffers. */
    TelemetryBuffer(const TelemetryBuffer& other)
        : sensorTag_(duplicateCString(other.sensorTag_)),
          readings_(new int[other.capacity_]()),
          capacity_(other.capacity_),
          count_(other.count_) {
        for (std::size_t i = 0; i < count_; ++i) {
            readings_[i] = other.readings_[i];
        }
    }

    /** Deep copy assignment operator with self-assignment protection. */
    TelemetryBuffer& operator=(const TelemetryBuffer& other) {
        if (this == &other) {
            return *this;
        }
        char* newTag = duplicateCString(other.sensorTag_);
        int* newReadings = new int[other.capacity_]();
        for (std::size_t i = 0; i < other.count_; ++i) {
            newReadings[i] = other.readings_[i];
        }
        delete[] sensorTag_;
        delete[] readings_;
        sensorTag_ = newTag;
        readings_ = newReadings;
        capacity_ = other.capacity_;
        count_ = other.count_;
        return *this;
    }

    /** Move constructor. */
    TelemetryBuffer(TelemetryBuffer&& other) noexcept
        : sensorTag_(other.sensorTag_),
          readings_(other.readings_),
          capacity_(other.capacity_),
          count_(other.count_) {
        other.sensorTag_ = nullptr;
        other.readings_ = nullptr;
        other.capacity_ = 0;
        other.count_ = 0;
    }

    /** Move assignment operator. */
    TelemetryBuffer& operator=(TelemetryBuffer&& other) noexcept {
        if (this == &other) {
            return *this;
        }
        delete[] sensorTag_;
        delete[] readings_;
        sensorTag_ = other.sensorTag_;
        readings_ = other.readings_;
        capacity_ = other.capacity_;
        count_ = other.count_;
        other.sensorTag_ = nullptr;
        other.readings_ = nullptr;
        other.capacity_ = 0;
        other.count_ = 0;
        return *this;
    }

    ~TelemetryBuffer() {
        delete[] sensorTag_;
        delete[] readings_;
    }

    void setSensorTag(const char* tag) {
        char* next = duplicateCString(tag);
        delete[] sensorTag_;
        sensorTag_ = next;
    }

    const char* getSensorTag() const {
        return sensorTag_ ? sensorTag_ : "";
    }

    void recordReading(int value) {
        if (count_ < capacity_) {
            readings_[count_++] = value;
            return;
        }
        // Shift left to act as a rolling telemetry window.
        for (std::size_t i = 1; i < capacity_; ++i) {
            readings_[i - 1] = readings_[i];
        }
        readings_[capacity_ - 1] = value;
    }

    int& operator[](std::size_t index) {
        if (index >= count_) {
            throw exceptions::InvalidInputException("TelemetryBuffer index out of bounds.");
        }
        return readings_[index];
    }

    const int& operator[](std::size_t index) const {
        if (index >= count_) {
            throw exceptions::InvalidInputException("TelemetryBuffer index out of bounds.");
        }
        return readings_[index];
    }

    std::size_t size() const { return count_; }
    std::size_t capacity() const { return capacity_; }
    const void* rawReadingsAddress() const { return static_cast<const void*>(readings_); }

    double averageReading() const {
        if (count_ == 0) {
            return 0.0;
        }
        long long sum = 0;
        for (std::size_t i = 0; i < count_; ++i) {
            sum += readings_[i];
        }
        return static_cast<double>(sum) / static_cast<double>(count_);
    }

    void writeBinary(std::ostream& out) const {
        utils::writeBinaryString(out, getSensorTag());
        const std::uint32_t cap = static_cast<std::uint32_t>(capacity_);
        const std::uint32_t cnt = static_cast<std::uint32_t>(count_);
        utils::writeBinaryPod(out, cap);
        utils::writeBinaryPod(out, cnt);
        for (std::size_t i = 0; i < count_; ++i) {
            const std::int32_t val = static_cast<std::int32_t>(readings_[i]);
            utils::writeBinaryPod(out, val);
        }
    }

    void readBinary(std::istream& in) {
        const std::string tag = utils::readBinaryString(in);
        std::uint32_t cap = 0;
        std::uint32_t cnt = 0;
        utils::readBinaryPod(in, cap);
        utils::readBinaryPod(in, cnt);
        if (cap == 0 || cap > 4096U || cnt > cap) {
            throw exceptions::FileIOException("Invalid TelemetryBuffer dimensions in binary file.");
        }
        TelemetryBuffer loaded(tag.c_str(), cap);
        for (std::uint32_t i = 0; i < cnt; ++i) {
            std::int32_t val = 0;
            utils::readBinaryPod(in, val);
            loaded.recordReading(val);
        }
        *this = std::move(loaded);
    }
};

/**
 * @class SupplyBatch
 * @brief Relief supply stockpile demonstrating rich operator overloading:
 *        +, ==, <, ++ (prefix/postfix), [], <<, >>.
 */
class SupplyBatch {
private:
    std::string batchName_;
    int medicalKits_;
    int foodPacks_;
    int waterLiters_;
    int fuelLiters_;

public:
    SupplyBatch(std::string name = "Central Stockpile",
                int medicalKits = 0,
                int foodPacks = 0,
                int waterLiters = 0,
                int fuelLiters = 0)
        : batchName_(std::move(name)),
          medicalKits_(std::max(0, medicalKits)),
          foodPacks_(std::max(0, foodPacks)),
          waterLiters_(std::max(0, waterLiters)),
          fuelLiters_(std::max(0, fuelLiters)) {}

    const std::string& getBatchName() const { return batchName_; }
    int getMedicalKits() const { return medicalKits_; }
    int getFoodPacks() const { return foodPacks_; }
    int getWaterLiters() const { return waterLiters_; }
    int getFuelLiters() const { return fuelLiters_; }

    int totalUnits() const {
        return medicalKits_ + foodPacks_ + waterLiters_ + fuelLiters_;
    }

    void consumeForMission(int medKits, int food, int water, int fuel) {
        if (medKits > medicalKits_ || food > foodPacks_ ||
            water > waterLiters_ || fuel > fuelLiters_) {
            throw exceptions::InsufficientResourceException(
                "Hub stockpile lacks required supplies for this dispatch.");
        }
        medicalKits_ -= medKits;
        foodPacks_ -= food;
        waterLiters_ -= water;
        fuelLiters_ -= fuel;
    }

    /** Combines two supply batches into a merged batch. */
    SupplyBatch operator+(const SupplyBatch& rhs) const {
        return SupplyBatch(
            batchName_ + " + " + rhs.batchName_,
            medicalKits_ + rhs.medicalKits_,
            foodPacks_ + rhs.foodPacks_,
            waterLiters_ + rhs.waterLiters_,
            fuelLiters_ + rhs.fuelLiters_);
    }

    /** Prefix ++: standard emergency restock (+5 kits, +20 food, +50 water, +50 fuel). */
    SupplyBatch& operator++() {
        medicalKits_ += 5;
        foodPacks_ += 20;
        waterLiters_ += 50;
        fuelLiters_ += 50;
        return *this;
    }

    /** Postfix ++: returns previous state after applying standard restock. */
    SupplyBatch operator++(int) {
        SupplyBatch snapshot(*this);
        ++(*this);
        return snapshot;
    }

    /** Subscript access: 0=medicalKits, 1=foodPacks, 2=waterLiters, 3=fuelLiters. */
    int& operator[](std::size_t index) {
        switch (index) {
            case 0: return medicalKits_;
            case 1: return foodPacks_;
            case 2: return waterLiters_;
            case 3: return fuelLiters_;
            default:
                throw exceptions::InvalidInputException(
                    "SupplyBatch index must be between 0 and 3.");
        }
    }

    const int& operator[](std::size_t index) const {
        switch (index) {
            case 0: return medicalKits_;
            case 1: return foodPacks_;
            case 2: return waterLiters_;
            case 3: return fuelLiters_;
            default:
                throw exceptions::InvalidInputException(
                    "SupplyBatch index must be between 0 and 3.");
        }
    }

    bool operator==(const SupplyBatch& rhs) const {
        return medicalKits_ == rhs.medicalKits_ &&
               foodPacks_ == rhs.foodPacks_ &&
               waterLiters_ == rhs.waterLiters_ &&
               fuelLiters_ == rhs.fuelLiters_;
    }

    bool operator<(const SupplyBatch& rhs) const {
        return totalUnits() < rhs.totalUnits();
    }

    friend std::ostream& operator<<(std::ostream& os, const SupplyBatch& b) {
        os << "Batch[" << b.batchName_ << "] -> "
           << "MedKits: " << b.medicalKits_
           << ", FoodPacks: " << b.foodPacks_
           << ", Water(L): " << b.waterLiters_
           << ", Fuel(L): " << b.fuelLiters_
           << " (Total Units: " << b.totalUnits() << ")";
        return os;
    }

    friend std::istream& operator>>(std::istream& is, SupplyBatch& b) {
        std::string name;
        int med = 0, food = 0, water = 0, fuel = 0;
        if (!(is >> name >> med >> food >> water >> fuel)) {
            return is;
        }
        if (med < 0 || food < 0 || water < 0 || fuel < 0) {
            is.setstate(std::ios::failbit);
            return is;
        }
        b.batchName_ = std::move(name);
        b.medicalKits_ = med;
        b.foodPacks_ = food;
        b.waterLiters_ = water;
        b.fuelLiters_ = fuel;
        return is;
    }

    void writeBinary(std::ostream& out) const {
        utils::writeBinaryString(out, batchName_);
        utils::writeBinaryPod(out, static_cast<std::int32_t>(medicalKits_));
        utils::writeBinaryPod(out, static_cast<std::int32_t>(foodPacks_));
        utils::writeBinaryPod(out, static_cast<std::int32_t>(waterLiters_));
        utils::writeBinaryPod(out, static_cast<std::int32_t>(fuelLiters_));
    }

    void readBinary(std::istream& in) {
        batchName_ = utils::readBinaryString(in);
        std::int32_t med = 0, food = 0, water = 0, fuel = 0;
        utils::readBinaryPod(in, med);
        utils::readBinaryPod(in, food);
        utils::readBinaryPod(in, water);
        utils::readBinaryPod(in, fuel);
        medicalKits_ = med;
        foodPacks_ = food;
        waterLiters_ = water;
        fuelLiters_ = fuel;
    }
};

} // namespace erl_hub::core

// Forward declaration of friend auditor class across namespaces.
namespace erl_hub::audit {
class HubAuditor;
}

// ============================================================================
// SECTION 4: DOMAIN MODELS, VIRTUAL INHERITANCE & POLYMORPHISM (Units II & III)
// ============================================================================
namespace erl_hub::models {

enum class EntityType : std::uint8_t {
    Transport = 1,
    Medical = 2,
    AirAmbulance = 3
};

enum class UnitStatus : std::uint8_t {
    Available = 0,
    Dispatched = 1,
    Maintenance = 2
};

inline std::string statusToString(UnitStatus status) {
    switch (status) {
        case UnitStatus::Available: return "AVAILABLE";
        case UnitStatus::Dispatched: return "DISPATCHED";
        case UnitStatus::Maintenance: return "MAINTENANCE";
    }
    return "UNKNOWN";
}

/**
 * @class HubEntity
 * @brief Abstract virtual base class for all emergency response units.
 *        Inherited virtually by TransportUnit and MedicalUnit so AirAmbulance
 *        forms a clean diamond hierarchy with a single shared HubEntity subobject.
 */
class HubEntity {
    friend class erl_hub::audit::HubAuditor;

protected:
    int id_;
    std::string callsign_;
    std::string zone_;
    UnitStatus status_;
    core::TelemetryBuffer telemetry_;
    static int totalUnitsCreated_;

public:
    HubEntity(int id = 0,
              std::string callsign = "UNIT-0",
              std::string zone = "ZONE-A",
              UnitStatus status = UnitStatus::Available,
              const char* sensorTag = "BASE_SENSOR")
        : id_(id),
          callsign_(std::move(callsign)),
          zone_(std::move(zone)),
          status_(status),
          telemetry_(sensorTag, 6) {
        telemetry_.recordReading(88);
        telemetry_.recordReading(94);
        ++totalUnitsCreated_;
    }

    HubEntity(const HubEntity& other)
        : id_(other.id_),
          callsign_(other.callsign_),
          zone_(other.zone_),
          status_(other.status_),
          telemetry_(other.telemetry_) {
        ++totalUnitsCreated_;
    }

    HubEntity& operator=(const HubEntity& other) = default;
    virtual ~HubEntity() = default;

    // Pure virtual interface (Runtime Polymorphism)
    virtual EntityType getType() const = 0;
    virtual std::string getRoleName() const = 0;
    virtual double calculateReadinessScore() const = 0;
    virtual void displayDetails(std::ostream& os) const = 0;
    virtual std::unique_ptr<HubEntity> clone() const = 0;

    virtual bool canCarryCargo(int requiredKg) const {
        (void)requiredKg;
        return false;
    }

    virtual bool supportsAirDispatch() const { return false; }

    virtual void saveToBinary(std::ostream& out) const {
        utils::writeBinaryPod(out, static_cast<std::int32_t>(id_));
        utils::writeBinaryString(out, callsign_);
        utils::writeBinaryString(out, zone_);
        utils::writeBinaryPod(out, static_cast<std::uint8_t>(status_));
        telemetry_.writeBinary(out);
    }

    virtual void loadFromBinary(std::istream& in) {
        std::int32_t id = 0;
        std::uint8_t st = 0;
        utils::readBinaryPod(in, id);
        callsign_ = utils::readBinaryString(in);
        zone_ = utils::readBinaryString(in);
        utils::readBinaryPod(in, st);
        if (st > 2) {
            throw exceptions::FileIOException("Invalid UnitStatus value in binary file.");
        }
        id_ = id;
        status_ = static_cast<UnitStatus>(st);
        telemetry_.readBinary(in);
    }

    // Accessors & mutators
    int getId() const { return id_; }
    const std::string& getCallsign() const { return callsign_; }
    const std::string& getZone() const { return zone_; }
    UnitStatus getStatus() const { return status_; }
    void setStatus(UnitStatus status) { status_ = status; }
    void setZone(std::string zone) { zone_ = std::move(zone); }
    void recordTelemetry(int val) { telemetry_.recordReading(val); }

    static int getTotalUnitsCreated() { return totalUnitsCreated_; }

    friend std::ostream& operator<<(std::ostream& os, const HubEntity& entity) {
        entity.displayDetails(os);
        return os;
    }
};

int HubEntity::totalUnitsCreated_ = 0;

/**
 * @class TransportUnit
 * @brief Ground logistics & heavy cargo transport unit (virtually inherits HubEntity).
 */
class TransportUnit : virtual public HubEntity {
protected:
    double maxSpeedKmh_;
    double fuelPercent_;
    int cargoCapacityKg_;

public:
    TransportUnit(int id = 0,
                  std::string callsign = "TRN-0",
                  std::string zone = "ZONE-A",
                  double maxSpeedKmh = 95.0,
                  double fuelPercent = 100.0,
                  int cargoCapacityKg = 2500)
        : HubEntity(id, std::move(callsign), std::move(zone),
                    UnitStatus::Available, "DRIVETRAIN_TEMP"),
          maxSpeedKmh_(utils::clampValue(maxSpeedKmh, 10.0, 900.0)),
          fuelPercent_(utils::clampValue(fuelPercent, 0.0, 100.0)),
          cargoCapacityKg_(std::max(0, cargoCapacityKg)) {}

    EntityType getType() const override { return EntityType::Transport; }
    std::string getRoleName() const override { return "Transport Convoy"; }

    double calculateReadinessScore() const override {
        if (status_ == UnitStatus::Maintenance) {
            return 0.0;
        }
        const double speedFactor = utils::clampValue(maxSpeedKmh_ / 140.0, 0.0, 1.0) * 25.0;
        const double fuelFactor = fuelPercent_ * 0.55;
        const double cargoFactor = utils::clampValue(cargoCapacityKg_ / 5000.0, 0.0, 1.0) * 20.0;
        return speedFactor + fuelFactor + cargoFactor;
    }

    bool canCarryCargo(int requiredKg) const override {
        return cargoCapacityKg_ >= requiredKg;
    }

    void displayDetails(std::ostream& os) const override {
        os << "[#" << id_ << " | " << getRoleName() << "] "
           << callsign_ << " | Zone: " << zone_
           << " | Status: " << statusToString(status_)
           << " | Speed: " << std::fixed << std::setprecision(1) << maxSpeedKmh_ << " km/h"
           << " | Fuel: " << fuelPercent_ << "%"
           << " | Cargo: " << cargoCapacityKg_ << " kg"
           << " | Readiness: " << calculateReadinessScore();
    }

    std::unique_ptr<HubEntity> clone() const override {
        return std::make_unique<TransportUnit>(*this);
    }

    void saveToBinary(std::ostream& out) const override {
        HubEntity::saveToBinary(out);
        utils::writeBinaryPod(out, maxSpeedKmh_);
        utils::writeBinaryPod(out, fuelPercent_);
        utils::writeBinaryPod(out, static_cast<std::int32_t>(cargoCapacityKg_));
    }

    void loadFromBinary(std::istream& in) override {
        HubEntity::loadFromBinary(in);
        std::int32_t cargo = 0;
        utils::readBinaryPod(in, maxSpeedKmh_);
        utils::readBinaryPod(in, fuelPercent_);
        utils::readBinaryPod(in, cargo);
        cargoCapacityKg_ = cargo;
    }

    double getMaxSpeedKmh() const { return maxSpeedKmh_; }
    double getFuelPercent() const { return fuelPercent_; }
    int getCargoCapacityKg() const { return cargoCapacityKg_; }
};

/**
 * @class MedicalUnit
 * @brief Mobile trauma & medical support unit (virtually inherits HubEntity).
 */
class MedicalUnit : virtual public HubEntity {
protected:
    int bedCapacity_;
    int oxygenCylinders_;
    int paramedicCount_;

public:
    MedicalUnit(int id = 0,
                std::string callsign = "MED-0",
                std::string zone = "ZONE-A",
                int bedCapacity = 6,
                int oxygenCylinders = 12,
                int paramedicCount = 4)
        : HubEntity(id, std::move(callsign), std::move(zone),
                    UnitStatus::Available, "O2_PRESSURE"),
          bedCapacity_(std::max(1, bedCapacity)),
          oxygenCylinders_(std::max(0, oxygenCylinders)),
          paramedicCount_(std::max(1, paramedicCount)) {}

    EntityType getType() const override { return EntityType::Medical; }
    std::string getRoleName() const override { return "Mobile Medical Unit"; }

    double calculateReadinessScore() const override {
        if (status_ == UnitStatus::Maintenance) {
            return 0.0;
        }
        const double bedScore = utils::clampValue(bedCapacity_ / 12.0, 0.0, 1.0) * 35.0;
        const double oxyScore = utils::clampValue(oxygenCylinders_ / 20.0, 0.0, 1.0) * 35.0;
        const double staffScore = utils::clampValue(paramedicCount_ / 8.0, 0.0, 1.0) * 30.0;
        return bedScore + oxyScore + staffScore;
    }

    bool canCarryCargo(int requiredKg) const override {
        return requiredKg <= 400;
    }

    void displayDetails(std::ostream& os) const override {
        os << "[#" << id_ << " | " << getRoleName() << "] "
           << callsign_ << " | Zone: " << zone_
           << " | Status: " << statusToString(status_)
           << " | Beds: " << bedCapacity_
           << " | O2 Cylinders: " << oxygenCylinders_
           << " | Paramedics: " << paramedicCount_
           << " | Readiness: " << std::fixed << std::setprecision(1)
           << calculateReadinessScore();
    }

    std::unique_ptr<HubEntity> clone() const override {
        return std::make_unique<MedicalUnit>(*this);
    }

    void saveToBinary(std::ostream& out) const override {
        HubEntity::saveToBinary(out);
        utils::writeBinaryPod(out, static_cast<std::int32_t>(bedCapacity_));
        utils::writeBinaryPod(out, static_cast<std::int32_t>(oxygenCylinders_));
        utils::writeBinaryPod(out, static_cast<std::int32_t>(paramedicCount_));
    }

    void loadFromBinary(std::istream& in) override {
        HubEntity::loadFromBinary(in);
        std::int32_t beds = 0, oxy = 0, staff = 0;
        utils::readBinaryPod(in, beds);
        utils::readBinaryPod(in, oxy);
        utils::readBinaryPod(in, staff);
        bedCapacity_ = beds;
        oxygenCylinders_ = oxy;
        paramedicCount_ = staff;
    }

    int getBedCapacity() const { return bedCapacity_; }
    int getOxygenCylinders() const { return oxygenCylinders_; }
    int getParamedicCount() const { return paramedicCount_; }
};

/**
 * @class AirAmbulance
 * @brief Hybrid aerial medical & rapid transport unit solving the diamond problem
 *        via virtual inheritance from HubEntity.
 */
class AirAmbulance : public TransportUnit, public MedicalUnit {
private:
    double maxAltitudeMeters_;
    bool nightVisionEquipped_;

public:
    AirAmbulance(int id = 0,
                 std::string callsign = "AIR-0",
                 std::string zone = "ZONE-A",
                 double maxSpeedKmh = 280.0,
                 double fuelPercent = 100.0,
                 int cargoCapacityKg = 1200,
                 int bedCapacity = 4,
                 int oxygenCylinders = 10,
                 int paramedicCount = 3,
                 double maxAltitudeMeters = 4500.0,
                 bool nightVisionEquipped = true)
        : HubEntity(id, std::move(callsign), std::move(zone),
                    UnitStatus::Available, "AVIONICS_BUS"),
          TransportUnit(id, "", "", maxSpeedKmh, fuelPercent, cargoCapacityKg),
          MedicalUnit(id, "", "", bedCapacity, oxygenCylinders, paramedicCount),
          maxAltitudeMeters_(utils::clampValue(maxAltitudeMeters, 500.0, 12000.0)),
          nightVisionEquipped_(nightVisionEquipped) {}

    EntityType getType() const override { return EntityType::AirAmbulance; }
    std::string getRoleName() const override { return "Air Ambulance"; }
    bool supportsAirDispatch() const override { return true; }

    bool canCarryCargo(int requiredKg) const override {
        return cargoCapacityKg_ >= requiredKg;
    }

    double calculateReadinessScore() const override {
        if (status_ == UnitStatus::Maintenance) {
            return 0.0;
        }
        const double transportPart = TransportUnit::calculateReadinessScore() * 0.45;
        const double medicalPart = MedicalUnit::calculateReadinessScore() * 0.45;
        const double avionicsBonus = nightVisionEquipped_ ? 10.0 : 4.0;
        return utils::clampValue(transportPart + medicalPart + avionicsBonus, 0.0, 100.0);
    }

    void displayDetails(std::ostream& os) const override {
        os << "[#" << id_ << " | " << getRoleName() << "] "
           << callsign_ << " | Zone: " << zone_
           << " | Status: " << statusToString(status_)
           << " | Speed: " << std::fixed << std::setprecision(1) << maxSpeedKmh_ << " km/h"
           << " | Fuel: " << fuelPercent_ << "%"
           << " | Cargo: " << cargoCapacityKg_ << " kg"
           << " | Beds: " << bedCapacity_
           << " | O2: " << oxygenCylinders_
           << " | Alt: " << maxAltitudeMeters_ << " m"
           << " | NVG: " << (nightVisionEquipped_ ? "YES" : "NO")
           << " | Readiness: " << calculateReadinessScore();
    }

    std::unique_ptr<HubEntity> clone() const override {
        return std::make_unique<AirAmbulance>(*this);
    }

    void saveToBinary(std::ostream& out) const override {
        HubEntity::saveToBinary(out);
        utils::writeBinaryPod(out, maxSpeedKmh_);
        utils::writeBinaryPod(out, fuelPercent_);
        utils::writeBinaryPod(out, static_cast<std::int32_t>(cargoCapacityKg_));
        utils::writeBinaryPod(out, static_cast<std::int32_t>(bedCapacity_));
        utils::writeBinaryPod(out, static_cast<std::int32_t>(oxygenCylinders_));
        utils::writeBinaryPod(out, static_cast<std::int32_t>(paramedicCount_));
        utils::writeBinaryPod(out, maxAltitudeMeters_);
        utils::writeBinaryPod(out, static_cast<std::uint8_t>(nightVisionEquipped_ ? 1 : 0));
    }

    void loadFromBinary(std::istream& in) override {
        HubEntity::loadFromBinary(in);
        std::int32_t cargo = 0, beds = 0, oxy = 0, staff = 0;
        std::uint8_t nvg = 0;
        utils::readBinaryPod(in, maxSpeedKmh_);
        utils::readBinaryPod(in, fuelPercent_);
        utils::readBinaryPod(in, cargo);
        utils::readBinaryPod(in, beds);
        utils::readBinaryPod(in, oxy);
        utils::readBinaryPod(in, staff);
        utils::readBinaryPod(in, maxAltitudeMeters_);
        utils::readBinaryPod(in, nvg);
        cargoCapacityKg_ = cargo;
        bedCapacity_ = beds;
        oxygenCylinders_ = oxy;
        paramedicCount_ = staff;
        nightVisionEquipped_ = (nvg != 0);
    }

    /** Proves single shared virtual base subobject during viva inspection. */
    std::pair<const HubEntity*, const HubEntity*> virtualBasePointers() const {
        const TransportUnit* asTransport = this;
        const MedicalUnit* asMedical = this;
        return {static_cast<const HubEntity*>(asTransport),
                static_cast<const HubEntity*>(asMedical)};
    }
};

/** Factory function reconstructing polymorphic units from EntityType tag. */
inline std::unique_ptr<HubEntity> createUnitByType(EntityType type) {
    switch (type) {
        case EntityType::Transport:
            return std::make_unique<TransportUnit>();
        case EntityType::Medical:
            return std::make_unique<MedicalUnit>();
        case EntityType::AirAmbulance:
            return std::make_unique<AirAmbulance>();
    }
    throw exceptions::FileIOException("Unknown EntityType encountered during binary load.");
}

/**
 * @class EmergencyIncident
 * @brief Represents an emergency event queued inside PriorityDispatchQueue.
 */
class EmergencyIncident {
private:
    int incidentId_;
    std::string title_;
    std::string zone_;
    int severity_; // 1 (Low) to 10 (Catastrophic)
    int requiredCargoKg_;
    int casualties_;
    bool requiresAirSupport_;

public:
    EmergencyIncident(int incidentId = 0,
                      std::string title = "Unnamed Incident",
                      std::string zone = "ZONE-A",
                      int severity = 5,
                      int requiredCargoKg = 200,
                      int casualties = 1,
                      bool requiresAirSupport = false)
        : incidentId_(incidentId),
          title_(std::move(title)),
          zone_(std::move(zone)),
          severity_(utils::clampValue(severity, 1, 10)),
          requiredCargoKg_(std::max(0, requiredCargoKg)),
          casualties_(std::max(0, casualties)),
          requiresAirSupport_(requiresAirSupport) {}

    int getIncidentId() const { return incidentId_; }
    const std::string& getTitle() const { return title_; }
    const std::string& getZone() const { return zone_; }
    int getSeverity() const { return severity_; }
    int getRequiredCargoKg() const { return requiredCargoKg_; }
    int getCasualties() const { return casualties_; }
    bool requiresAirSupport() const { return requiresAirSupport_; }

    /** Prefix ++ escalates severity by 1 up to 10. */
    EmergencyIncident& operator++() {
        severity_ = utils::clampValue(severity_ + 1, 1, 10);
        return *this;
    }

    /** Higher severity, more casualties, and earlier ID yield higher priority. */
    bool operator<(const EmergencyIncident& other) const {
        if (severity_ != other.severity_) {
            return severity_ < other.severity_;
        }
        if (casualties_ != other.casualties_) {
            return casualties_ < other.casualties_;
        }
        return incidentId_ > other.incidentId_;
    }

    bool operator==(const EmergencyIncident& other) const {
        return incidentId_ == other.incidentId_;
    }

    friend std::ostream& operator<<(std::ostream& os, const EmergencyIncident& inc) {
        os << "[INC-" << inc.incidentId_ << "] " << inc.title_
           << " | Zone: " << inc.zone_
           << " | Severity: " << inc.severity_ << "/10"
           << " | Casualties: " << inc.casualties_
           << " | CargoReq: " << inc.requiredCargoKg_ << " kg"
           << " | AirReq: " << (inc.requiresAirSupport_ ? "YES" : "NO");
        return os;
    }

    void saveToBinary(std::ostream& out) const {
        utils::writeBinaryPod(out, static_cast<std::int32_t>(incidentId_));
        utils::writeBinaryString(out, title_);
        utils::writeBinaryString(out, zone_);
        utils::writeBinaryPod(out, static_cast<std::int32_t>(severity_));
        utils::writeBinaryPod(out, static_cast<std::int32_t>(requiredCargoKg_));
        utils::writeBinaryPod(out, static_cast<std::int32_t>(casualties_));
        utils::writeBinaryPod(out, static_cast<std::uint8_t>(requiresAirSupport_ ? 1 : 0));
    }

    void loadFromBinary(std::istream& in) {
        std::int32_t id = 0, sev = 0, cargo = 0, cas = 0;
        std::uint8_t air = 0;
        utils::readBinaryPod(in, id);
        title_ = utils::readBinaryString(in);
        zone_ = utils::readBinaryString(in);
        utils::readBinaryPod(in, sev);
        utils::readBinaryPod(in, cargo);
        utils::readBinaryPod(in, cas);
        utils::readBinaryPod(in, air);
        incidentId_ = id;
        severity_ = utils::clampValue(static_cast<int>(sev), 1, 10);
        requiredCargoKg_ = std::max(0, static_cast<int>(cargo));
        casualties_ = std::max(0, static_cast<int>(cas));
        requiresAirSupport_ = (air != 0);
    }
};

/**
 * @struct DispatchRecord
 * @brief Immutable audit entry stored in dispatch history deque.
 */
struct DispatchRecord {
    int incidentId = 0;
    int unitId = 0;
    std::string unitCallsign;
    std::string incidentTitle;
    std::string zone;
    int severity = 0;
    double readinessAtDispatch = 0.0;

    void saveToBinary(std::ostream& out) const {
        utils::writeBinaryPod(out, static_cast<std::int32_t>(incidentId));
        utils::writeBinaryPod(out, static_cast<std::int32_t>(unitId));
        utils::writeBinaryString(out, unitCallsign);
        utils::writeBinaryString(out, incidentTitle);
        utils::writeBinaryString(out, zone);
        utils::writeBinaryPod(out, static_cast<std::int32_t>(severity));
        utils::writeBinaryPod(out, readinessAtDispatch);
    }

    void loadFromBinary(std::istream& in) {
        std::int32_t incId = 0, uId = 0, sev = 0;
        utils::readBinaryPod(in, incId);
        utils::readBinaryPod(in, uId);
        unitCallsign = utils::readBinaryString(in);
        incidentTitle = utils::readBinaryString(in);
        zone = utils::readBinaryString(in);
        utils::readBinaryPod(in, sev);
        utils::readBinaryPod(in, readinessAtDispatch);
        incidentId = incId;
        unitId = uId;
        severity = sev;
    }
};

} // namespace erl_hub::models

// ============================================================================
// SECTION 5: PRIORITY DISPATCH QUEUE TEMPLATE (Unit III)
// ============================================================================
namespace erl_hub::containers {

/**
 * @class PriorityDispatchQueue
 * @brief Generic binary-max-heap priority queue template with custom comparator.
 */
template <typename T, typename Compare = std::less<T>>
class PriorityDispatchQueue {
private:
    std::vector<T> heap_;
    Compare comp_;

    void siftUp(std::size_t idx) {
        while (idx > 0) {
            const std::size_t parent = (idx - 1) / 2;
            if (comp_(heap_[parent], heap_[idx])) {
                std::swap(heap_[parent], heap_[idx]);
                idx = parent;
            } else {
                break;
            }
        }
    }

    void siftDown(std::size_t idx) {
        const std::size_t n = heap_.size();
        while (true) {
            const std::size_t left = 2 * idx + 1;
            const std::size_t right = 2 * idx + 2;
            std::size_t best = idx;

            if (left < n && comp_(heap_[best], heap_[left])) {
                best = left;
            }
            if (right < n && comp_(heap_[best], heap_[right])) {
                best = right;
            }
            if (best == idx) {
                break;
            }
            std::swap(heap_[idx], heap_[best]);
            idx = best;
        }
    }

public:
    PriorityDispatchQueue() = default;
    explicit PriorityDispatchQueue(Compare comp) : comp_(std::move(comp)) {}

    void push(const T& item) {
        heap_.push_back(item);
        siftUp(heap_.size() - 1);
    }

    void push(T&& item) {
        heap_.push_back(std::move(item));
        siftUp(heap_.size() - 1);
    }

    const T& top() const {
        if (heap_.empty()) {
            throw exceptions::QueueEmptyException("Cannot inspect top of an empty queue.");
        }
        return heap_.front();
    }

    T pop() {
        if (heap_.empty()) {
            throw exceptions::QueueEmptyException("Cannot pop from an empty dispatch queue.");
        }
        T topItem = std::move(heap_.front());
        if (heap_.size() > 1) {
            heap_.front() = std::move(heap_.back());
            heap_.pop_back();
            siftDown(0);
        } else {
            heap_.pop_back();
        }
        return topItem;
    }

    bool empty() const { return heap_.empty(); }
    std::size_t size() const { return heap_.size(); }
    void clear() { heap_.clear(); }

    /** Returns a priority-sorted snapshot without mutating the queue. */
    std::vector<T> orderedSnapshot() const {
        PriorityDispatchQueue<T, Compare> copy(*this);
        std::vector<T> result;
        result.reserve(copy.size());
        while (!copy.empty()) {
            result.push_back(copy.pop());
        }
        return result;
    }

    /** Direct read-only access to underlying heap storage (used for binary save). */
    const std::vector<T>& rawData() const { return heap_; }

    /** Rebuilds heap invariants from an unsorted vector (used for binary load). */
    void loadFromVector(std::vector<T> items) {
        heap_ = std::move(items);
        if (heap_.size() > 1) {
            for (std::size_t i = heap_.size() / 2; i > 0; --i) {
                siftDown(i - 1);
            }
        }
    }
};

} // namespace erl_hub::containers

// ============================================================================
// SECTION 6: FRIEND CLASS AUDITOR (Unit I)
// ============================================================================
namespace erl_hub::audit {

/**
 * @class HubAuditor
 * @brief Friend class of HubEntity that directly inspects protected/private fields
 *        and internal TelemetryBuffer heap state.
 */
class HubAuditor {
public:
    void inspectUnit(const models::HubEntity& unit, std::ostream& os) const {
        os << "  [AUDIT] Unit #" << unit.id_
           << " (" << unit.callsign_ << " | " << unit.getRoleName() << ")\n"
           << "          Zone: " << unit.zone_
           << " | Status: " << models::statusToString(unit.status_)
           << " | Readiness: " << std::fixed << std::setprecision(1)
           << unit.calculateReadinessScore() << "\n"
           << "          Sensor Tag: " << unit.telemetry_.getSensorTag()
           << " | Samples: " << unit.telemetry_.size() << "/" << unit.telemetry_.capacity()
           << " | Avg Telemetry: " << unit.telemetry_.averageReading()
           << " | HeapPtr: " << unit.telemetry_.rawReadingsAddress() << "\n";

        if (const auto* air = dynamic_cast<const models::AirAmbulance*>(&unit)) {
            const auto ptrs = air->virtualBasePointers();
            os << "          Virtual Base Check -> Transport* == Medical*: "
               << (ptrs.first == ptrs.second ? "YES (Single HubEntity)" : "NO")
               << " (" << static_cast<const void*>(ptrs.first) << ")\n";
        }
    }

    /** Demonstrates deep copy constructor isolation on TelemetryBuffer. */
    void verifyDeepCopy(const models::HubEntity& unit, std::ostream& os) const {
        core::TelemetryBuffer original = unit.telemetry_;
        core::TelemetryBuffer deepCopied(original); // Explicit deep copy constructor
        deepCopied.recordReading(999);
        deepCopied.setSensorTag("AUDIT_CLONE_TAG");

        os << "  [DEEP COPY CHECK] Unit #" << unit.id_ << " (" << unit.callsign_ << ")\n"
           << "    Original Tag: " << original.getSensorTag()
           << " | HeapPtr: " << original.rawReadingsAddress()
           << " | Avg: " << std::fixed << std::setprecision(1) << original.averageReading() << "\n"
           << "    Cloned   Tag: " << deepCopied.getSensorTag()
           << " | HeapPtr: " << deepCopied.rawReadingsAddress()
           << " | Avg: " << deepCopied.averageReading() << "\n"
           << "    Distinct Heap Buffers: "
           << (original.rawReadingsAddress() != deepCopied.rawReadingsAddress() ? "PASS" : "FAIL")
           << "\n";
    }
};

} // namespace erl_hub::audit

// ============================================================================
// SECTION 7: BINARY STORAGE & HUB MANAGEMENT SYSTEM (Units III & IV)
// ============================================================================
namespace erl_hub::system {

/**
 * @class ERLHubManager
 * @brief Coordinates response units, priority dispatch queue, supply stockpile,
 *        STL analytics, and binary file persistence.
 */
class ERLHubManager {
private:
    static constexpr char kMagicHeader[4] = {'E', 'R', 'L', 'H'};
    static constexpr std::uint32_t kFormatVersion = 1;

    std::vector<std::unique_ptr<models::HubEntity>> units_;
    containers::PriorityDispatchQueue<models::EmergencyIncident> incidentQueue_;
    std::deque<models::DispatchRecord> dispatchHistory_;
    std::map<std::string, int> zoneIncidentCounts_;
    std::set<std::string> activeZones_;
    core::SupplyBatch hubStockpile_;
    int nextUnitId_ = 101;
    int nextIncidentId_ = 1001;

    models::HubEntity* findUnitRaw(int id) {
        auto it = std::find_if(units_.begin(), units_.end(),
                               [id](const std::unique_ptr<models::HubEntity>& u) {
                                   return u->getId() == id;
                               });
        return (it != units_.end()) ? it->get() : nullptr;
    }

    const models::HubEntity* findUnitRaw(int id) const {
        auto it = std::find_if(units_.begin(), units_.end(),
                               [id](const std::unique_ptr<models::HubEntity>& u) {
                                   return u->getId() == id;
                               });
        return (it != units_.end()) ? it->get() : nullptr;
    }

public:
    ERLHubManager()
        : hubStockpile_("Main Hub Depot", 40, 120, 500, 600) {}

    int allocateUnitId() { return nextUnitId_++; }
    int allocateIncidentId() { return nextIncidentId_++; }

    void registerUnit(std::unique_ptr<models::HubEntity> unit) {
        if (!unit) {
            throw exceptions::InvalidInputException("Cannot register a null unit.");
        }
        if (findUnitRaw(unit->getId()) != nullptr) {
            throw exceptions::DuplicateIdException(
                "Unit ID " + std::to_string(unit->getId()) + " already exists.");
        }
        activeZones_.insert(unit->getZone());
        if (unit->getId() >= nextUnitId_) {
            nextUnitId_ = unit->getId() + 1;
        }
        units_.push_back(std::move(unit));
    }

    int enqueueIncident(const std::string& title,
                        const std::string& zone,
                        int severity,
                        int requiredCargoKg,
                        int casualties,
                        bool requiresAirSupport) {
        if (title.empty() || zone.empty()) {
            throw exceptions::InvalidInputException("Incident title and zone cannot be empty.");
        }
        if (severity < 1 || severity > 10) {
            throw exceptions::InvalidInputException("Severity must be between 1 and 10.");
        }
        const int id = allocateIncidentId();
        models::EmergencyIncident inc(
            id, title, zone, severity, requiredCargoKg, casualties, requiresAirSupport);
        incidentQueue_.push(inc);
        activeZones_.insert(zone);
        ++zoneIncidentCounts_[zone];
        return id;
    }

    /** Dispatches the top-priority incident to the highest-readiness compatible unit. */
    models::DispatchRecord dispatchNextIncident() {
        if (incidentQueue_.empty()) {
            throw exceptions::QueueEmptyException("No pending incidents to dispatch.");
        }

        const models::EmergencyIncident topPreview = incidentQueue_.top();

        // Select best available compatible unit using STL find/comparison.
        models::HubEntity* bestUnit = nullptr;
        double bestScore = -1.0;

        for (const auto& u : units_) {
            if (u->getStatus() != models::UnitStatus::Available) {
                continue;
            }
            if (topPreview.requiresAirSupport() && !u->supportsAirDispatch()) {
                continue;
            }
            if (!u->canCarryCargo(topPreview.getRequiredCargoKg())) {
                continue;
            }
            double score = u->calculateReadinessScore();
            if (u->getZone() == topPreview.getZone()) {
                score += 10.0; // Local-zone response bonus
            }
            if (score > bestScore) {
                bestScore = score;
                bestUnit = u.get();
            }
        }

        if (bestUnit == nullptr) {
            throw exceptions::InsufficientResourceException(
                "No available compatible unit for incident #" +
                std::to_string(topPreview.getIncidentId()) + " (" + topPreview.getTitle() + ").");
        }

        // Deduct proportional supplies from hub stockpile before popping queue.
        const int medNeed = std::max(1, topPreview.getCasualties());
        const int foodNeed = std::max(2, topPreview.getCasualties() * 2);
        const int waterNeed = std::max(5, topPreview.getCasualties() * 4);
        const int fuelNeed = topPreview.requiresAirSupport() ? 40 : 20;
        hubStockpile_.consumeForMission(medNeed, foodNeed, waterNeed, fuelNeed);

        const models::EmergencyIncident dispatchedInc = incidentQueue_.pop();
        bestUnit->setStatus(models::UnitStatus::Dispatched);
        bestUnit->setZone(dispatchedInc.getZone());
        bestUnit->recordTelemetry(90 + dispatchedInc.getSeverity());

        models::DispatchRecord rec{
            dispatchedInc.getIncidentId(),
            bestUnit->getId(),
            bestUnit->getCallsign(),
            dispatchedInc.getTitle(),
            dispatchedInc.getZone(),
            dispatchedInc.getSeverity(),
            bestUnit->calculateReadinessScore()
        };
        dispatchHistory_.push_front(rec);
        return rec;
    }

    void recallUnit(int unitId) {
        models::HubEntity* unit = findUnitRaw(unitId);
        if (!unit) {
            throw exceptions::EntityNotFoundException("Unit #" + std::to_string(unitId) + " not found.");
        }
        unit->setStatus(models::UnitStatus::Available);
        unit->recordTelemetry(95);
    }

    void setUnitMaintenance(int unitId, bool inMaintenance) {
        models::HubEntity* unit = findUnitRaw(unitId);
        if (!unit) {
            throw exceptions::EntityNotFoundException("Unit #" + std::to_string(unitId) + " not found.");
        }
        unit->setStatus(inMaintenance ? models::UnitStatus::Maintenance : models::UnitStatus::Available);
    }

    const models::HubEntity& getUnitById(int unitId) const {
        const models::HubEntity* unit = findUnitRaw(unitId);
        if (!unit) {
            throw exceptions::EntityNotFoundException("Unit #" + std::to_string(unitId) + " not found.");
        }
        return *unit;
    }

    /** Returns sorted pointers to units ordered by descending readiness score (STL sort). */
    std::vector<const models::HubEntity*> getUnitsSortedByReadiness() const {
        std::vector<const models::HubEntity*> view;
        view.reserve(units_.size());
        std::transform(units_.begin(), units_.end(), std::back_inserter(view),
                       [](const std::unique_ptr<models::HubEntity>& u) { return u.get(); });
        std::sort(view.begin(), view.end(),
                  [](const models::HubEntity* a, const models::HubEntity* b) {
                      return a->calculateReadinessScore() > b->calculateReadinessScore();
                  });
        return view;
    }

    /** Filters units by zone (case-insensitive substring or exact match). */
    std::vector<const models::HubEntity*> filterUnitsByZone(const std::string& zone) const {
        std::vector<const models::HubEntity*> matches;
        std::for_each(units_.begin(), units_.end(),
                      [&](const std::unique_ptr<models::HubEntity>& u) {
                          if (u->getZone() == zone) {
                              matches.push_back(u.get());
                          }
                      });
        return matches;
    }

    void displayAllUnits(std::ostream& os) const {
        if (units_.empty()) {
            os << "  No response units registered.\n";
            return;
        }
        for (const auto& u : units_) {
            os << "  " << *u << "\n";
        }
    }

    void displayPendingQueue(std::ostream& os) const {
        const auto snapshot = incidentQueue_.orderedSnapshot();
        if (snapshot.empty()) {
            os << "  Dispatch queue is empty.\n";
            return;
        }
        int rank = 1;
        for (const auto& inc : snapshot) {
            os << "  " << rank++ << ". " << inc << "\n";
        }
    }

    void displayAnalytics(std::ostream& os) const {
        const std::size_t availableCount = utils::countMatching(
            units_, [](const std::unique_ptr<models::HubEntity>& u) {
                return u->getStatus() == models::UnitStatus::Available;
            });
        const std::size_t dispatchedCount = utils::countMatching(
            units_, [](const std::unique_ptr<models::HubEntity>& u) {
                return u->getStatus() == models::UnitStatus::Dispatched;
            });

        const double totalReadiness = std::accumulate(
            units_.begin(), units_.end(), 0.0,
            [](double acc, const std::unique_ptr<models::HubEntity>& u) {
                return acc + u->calculateReadinessScore();
            });
        const double avgReadiness = units_.empty()
                                        ? 0.0
                                        : totalReadiness / static_cast<double>(units_.size());

        os << "=== ERL-HUB ANALYTICS SUMMARY ===\n"
           << "  Total Registered Units : " << units_.size()
           << " (Lifetime constructed: " << models::HubEntity::getTotalUnitsCreated() << ")\n"
           << "  Available / Dispatched : " << availableCount << " / " << dispatchedCount << "\n"
           << "  Average Readiness Score: " << std::fixed << std::setprecision(2) << avgReadiness << "\n"
           << "  Pending Incidents      : " << incidentQueue_.size() << "\n"
           << "  Completed Dispatches   : " << dispatchHistory_.size() << "\n"
           << "  Active Zones (" << activeZones_.size() << ")       : ";
        for (const auto& z : activeZones_) {
            os << z << " ";
        }
        os << "\n  Incidents Per Zone     :\n";
        for (const auto& [zone, count] : zoneIncidentCounts_) {
            os << "    - " << zone << ": " << count << "\n";
        }
        os << "  Supply Stockpile       : " << hubStockpile_ << "\n";

        if (!dispatchHistory_.empty()) {
            os << "  Recent Dispatches:\n";
            const std::size_t limit = std::min<std::size_t>(dispatchHistory_.size(), 5);
            for (std::size_t i = 0; i < limit; ++i) {
                const auto& r = dispatchHistory_[i];
                os << "    * INC-" << r.incidentId << " (" << r.incidentTitle
                   << ", Sev " << r.severity << ") -> " << r.unitCallsign
                   << " [#" << r.unitId << "] in " << r.zone << "\n";
            }
        }
    }

    void runAuditorReport(std::ostream& os) const {
        audit::HubAuditor auditor;
        if (units_.empty()) {
            os << "  No units available to audit.\n";
            return;
        }
        for (const auto& u : units_) {
            auditor.inspectUnit(*u, os);
        }
        auditor.verifyDeepCopy(*units_.front(), os);
    }

    core::SupplyBatch& stockpile() { return hubStockpile_; }
    const core::SupplyBatch& stockpile() const { return hubStockpile_; }
    std::size_t unitCount() const { return units_.size(); }
    std::size_t pendingIncidentCount() const { return incidentQueue_.size(); }
    std::size_t historyCount() const { return dispatchHistory_.size(); }

    void clearAll() {
        units_.clear();
        incidentQueue_.clear();
        dispatchHistory_.clear();
        zoneIncidentCounts_.clear();
        activeZones_.clear();
        hubStockpile_ = core::SupplyBatch("Main Hub Depot", 40, 120, 500, 600);
        nextUnitId_ = 101;
        nextIncidentId_ = 1001;
    }

    void seedSampleData() {
        clearAll();
        registerUnit(std::make_unique<models::TransportUnit>(
            allocateUnitId(), "ALPHA-TRN", "NORTH", 110.0, 92.0, 4000));
        registerUnit(std::make_unique<models::MedicalUnit>(
            allocateUnitId(), "BRAVO-MED", "CENTRAL", 10, 18, 6));
        registerUnit(std::make_unique<models::AirAmbulance>(
            allocateUnitId(), "EAGLE-AIR", "COASTAL", 295.0, 96.0, 1500, 4, 12, 4, 5200.0, true));
        registerUnit(std::make_unique<models::TransportUnit>(
            allocateUnitId(), "DELTA-TRN", "COASTAL", 88.0, 84.0, 5200));

        enqueueIncident("Highway Multi-Vehicle Pileup", "NORTH", 8, 600, 5, false);
        enqueueIncident("Offshore Oil Rig Trauma Evacuation", "COASTAL", 10, 300, 3, true);
        enqueueIncident("Flood Relief Water Delivery", "CENTRAL", 6, 1800, 2, false);
    }

    /** Saves complete hub state to a binary file (creating parent directories if needed). */
    void saveToBinaryFile(const std::string& filepath) const {
        const std::filesystem::path p(filepath);
        if (p.has_parent_path()) {
            std::filesystem::create_directories(p.parent_path());
        }

        std::ofstream out(filepath, std::ios::binary | std::ios::trunc);
        if (!out) {
            throw exceptions::FileIOException("Cannot open file for binary write: " + filepath);
        }

        out.write(kMagicHeader, sizeof(kMagicHeader));
        utils::writeBinaryPod(out, kFormatVersion);
        utils::writeBinaryPod(out, static_cast<std::int32_t>(nextUnitId_));
        utils::writeBinaryPod(out, static_cast<std::int32_t>(nextIncidentId_));

        hubStockpile_.writeBinary(out);

        // 1. Units
        utils::writeBinaryPod(out, static_cast<std::uint32_t>(units_.size()));
        for (const auto& u : units_) {
            utils::writeBinaryPod(out, static_cast<std::uint8_t>(u->getType()));
            u->saveToBinary(out);
        }

        // 2. Pending Incidents
        const auto& rawIncidents = incidentQueue_.rawData();
        utils::writeBinaryPod(out, static_cast<std::uint32_t>(rawIncidents.size()));
        for (const auto& inc : rawIncidents) {
            inc.saveToBinary(out);
        }

        // 3. Dispatch History
        utils::writeBinaryPod(out, static_cast<std::uint32_t>(dispatchHistory_.size()));
        for (const auto& rec : dispatchHistory_) {
            rec.saveToBinary(out);
        }

        // 4. Zone counts & active zones
        utils::writeBinaryPod(out, static_cast<std::uint32_t>(zoneIncidentCounts_.size()));
        for (const auto& [zone, count] : zoneIncidentCounts_) {
            utils::writeBinaryString(out, zone);
            utils::writeBinaryPod(out, static_cast<std::int32_t>(count));
        }

        utils::writeBinaryPod(out, static_cast<std::uint32_t>(activeZones_.size()));
        for (const auto& zone : activeZones_) {
            utils::writeBinaryString(out, zone);
        }

        out.flush();
        if (!out) {
            throw exceptions::FileIOException("Error flushing binary file: " + filepath);
        }
    }

    /** Loads complete hub state from a binary file atomically into temporary state. */
    void loadFromBinaryFile(const std::string& filepath) {
        std::ifstream in(filepath, std::ios::binary);
        if (!in) {
            throw exceptions::FileIOException("Cannot open file for binary read: " + filepath);
        }

        char magic[4] = {};
        in.read(magic, sizeof(magic));
        if (!in || std::memcmp(magic, kMagicHeader, sizeof(kMagicHeader)) != 0) {
            throw exceptions::FileIOException("Invalid ERL-HUB binary file signature.");
        }

        std::uint32_t version = 0;
        utils::readBinaryPod(in, version);
        if (version != kFormatVersion) {
            throw exceptions::FileIOException("Unsupported ERL-HUB binary file version.");
        }

        std::int32_t loadedNextUnitId = 101;
        std::int32_t loadedNextIncId = 1001;
        utils::readBinaryPod(in, loadedNextUnitId);
        utils::readBinaryPod(in, loadedNextIncId);

        core::SupplyBatch loadedStockpile;
        loadedStockpile.readBinary(in);

        // 1. Units
        std::uint32_t uCount = 0;
        utils::readBinaryPod(in, uCount);
        std::vector<std::unique_ptr<models::HubEntity>> loadedUnits;
        loadedUnits.reserve(uCount);
        for (std::uint32_t i = 0; i < uCount; ++i) {
            std::uint8_t rawType = 0;
            utils::readBinaryPod(in, rawType);
            auto unit = models::createUnitByType(static_cast<models::EntityType>(rawType));
            unit->loadFromBinary(in);
            loadedUnits.push_back(std::move(unit));
        }

        // 2. Pending Incidents
        std::uint32_t incCount = 0;
        utils::readBinaryPod(in, incCount);
        std::vector<models::EmergencyIncident> loadedIncidents(incCount);
        for (std::uint32_t i = 0; i < incCount; ++i) {
            loadedIncidents[i].loadFromBinary(in);
        }

        // 3. Dispatch History
        std::uint32_t histCount = 0;
        utils::readBinaryPod(in, histCount);
        std::deque<models::DispatchRecord> loadedHistory;
        for (std::uint32_t i = 0; i < histCount; ++i) {
            models::DispatchRecord rec;
            rec.loadFromBinary(in);
            loadedHistory.push_back(std::move(rec));
        }

        // 4. Zone counts & active zones
        std::uint32_t mapCount = 0;
        utils::readBinaryPod(in, mapCount);
        std::map<std::string, int> loadedZoneMap;
        for (std::uint32_t i = 0; i < mapCount; ++i) {
            std::string z = utils::readBinaryString(in);
            std::int32_t c = 0;
            utils::readBinaryPod(in, c);
            loadedZoneMap[std::move(z)] = c;
        }

        std::uint32_t setCount = 0;
        utils::readBinaryPod(in, setCount);
        std::set<std::string> loadedZones;
        for (std::uint32_t i = 0; i < setCount; ++i) {
            loadedZones.insert(utils::readBinaryString(in));
        }

        // Commit loaded state only after all reads succeed.
        units_ = std::move(loadedUnits);
        incidentQueue_.loadFromVector(std::move(loadedIncidents));
        dispatchHistory_ = std::move(loadedHistory);
        zoneIncidentCounts_ = std::move(loadedZoneMap);
        activeZones_ = std::move(loadedZones);
        hubStockpile_ = std::move(loadedStockpile);
        nextUnitId_ = loadedNextUnitId;
        nextIncidentId_ = loadedNextIncId;
    }
};

} // namespace erl_hub::system

// ============================================================================
// SECTION 8: AUTOMATED SELF-TEST SUITE (Viva & Regression Verification)
// ============================================================================
namespace erl_hub::tests {

inline bool runAllSelfTests(std::ostream& os) {
    int passed = 0;
    int failed = 0;

    auto check = [&](const std::string& name, bool condition) {
        if (condition) {
            os << "  [PASS] " << name << "\n";
            ++passed;
        } else {
            os << "  [FAIL] " << name << "\n";
            ++failed;
        }
    };

    os << "\n=== RUNNING ERL-HUB BUILT-IN SELF-TESTS ===\n";

    // Test 1: Deep Copy Constructor & Dynamic Memory Isolation
    {
        core::TelemetryBuffer buf1("TEST_TAG", 4);
        buf1.recordReading(10);
        buf1.recordReading(20);
        core::TelemetryBuffer buf2(buf1); // Deep copy
        buf2[0] = 999;
        buf2.setSensorTag("MODIFIED");
        check("Deep copy allocates separate buffers and preserves original",
              buf1[0] == 10 && buf2[0] == 999 &&
              std::string(buf1.getSensorTag()) == "TEST_TAG" &&
              buf1.rawReadingsAddress() != buf2.rawReadingsAddress());
    }

    // Test 2: Operator Overloading (+, ++, [], ==, <)
    {
        core::SupplyBatch a("A", 10, 20, 30, 40);
        core::SupplyBatch b("B", 5, 10, 20, 30);
        core::SupplyBatch merged = a + b;
        ++b;
        check("SupplyBatch operator+ and operator[] work",
              merged[0] == 15 && merged[1] == 30 && merged[2] == 50 && merged[3] == 70);
        check("SupplyBatch prefix ++ and comparison < work",
              b[0] == 10 && b[1] == 30 && a < merged);
    }

    // Test 3: Virtual Inheritance (Diamond Problem Resolution) & Runtime Polymorphism
    {
        models::AirAmbulance air(501, "VIVA-AIR", "ALPINE", 300.0, 90.0, 1000, 4, 8, 3, 5000.0, true);
        const auto ptrs = air.virtualBasePointers();
        const models::HubEntity& polyRef = air;
        check("Virtual inheritance shares single HubEntity base subobject",
              ptrs.first == ptrs.second);
        check("Runtime polymorphism resolves AirAmbulance role and air capability",
              polyRef.getRoleName() == "Air Ambulance" && polyRef.supportsAirDispatch());
    }

    // Test 4: PriorityDispatchQueue Template Ordering & Exception Handling
    {
        containers::PriorityDispatchQueue<models::EmergencyIncident> pq;
        bool threwOnEmpty = false;
        try {
            pq.pop();
        } catch (const exceptions::QueueEmptyException&) {
            threwOnEmpty = true;
        }
        pq.push(models::EmergencyIncident(1, "Minor Spill", "Z1", 3, 100, 0, false));
        pq.push(models::EmergencyIncident(2, "Earthquake Rescue", "Z2", 10, 500, 8, true));
        pq.push(models::EmergencyIncident(3, "Road Block", "Z3", 6, 200, 2, false));
        const auto top = pq.pop();
        check("PriorityDispatchQueue throws QueueEmptyException on empty pop", threwOnEmpty);
        check("PriorityDispatchQueue dequeues highest severity incident first",
              top.getIncidentId() == 2 && top.getSeverity() == 10);
    }

    // Test 5: Dispatch Logic & Binary Save/Load Persistence Round-Trip
    {
        const std::string testBinPath = "data/erl_hub_selftest.bin";
        system::ERLHubManager mgr;
        mgr.seedSampleData();
        const auto dispatched = mgr.dispatchNextIncident();
        check("Dispatcher assigns AirAmbulance to severity-10 air incident",
              dispatched.severity == 10 && dispatched.unitCallsign == "EAGLE-AIR");

        const std::size_t origUnits = mgr.unitCount();
        const std::size_t origPending = mgr.pendingIncidentCount();
        const std::size_t origHistory = mgr.historyCount();
        const int origMedKits = mgr.stockpile()[0];

        mgr.saveToBinaryFile(testBinPath);

        system::ERLHubManager reloaded;
        reloaded.loadFromBinaryFile(testBinPath);
        check("Binary save/load restores exact counts and supply state",
              reloaded.unitCount() == origUnits &&
              reloaded.pendingIncidentCount() == origPending &&
              reloaded.historyCount() == origHistory &&
              reloaded.stockpile()[0] == origMedKits);

        std::error_code ec;
        std::filesystem::remove(testBinPath, ec);
    }

    os << "=== SELF-TEST SUMMARY: " << passed << " passed, " << failed << " failed ===\n";
    return failed == 0;
}

} // namespace erl_hub::tests

// ============================================================================
// SECTION 9: CONSOLE UI & INPUT HELPERS
// ============================================================================
namespace erl_hub::ui {

inline void clearInputStream() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

inline int readInt(const std::string& prompt, int minVal, int maxVal) {
    while (true) {
        std::cout << prompt;
        int val = 0;
        if (std::cin >> val && val >= minVal && val <= maxVal) {
            clearInputStream();
            return val;
        }
        clearInputStream();
        std::cout << "  Please enter an integer between " << minVal << " and " << maxVal << ".\n";
    }
}

inline double readDouble(const std::string& prompt, double minVal, double maxVal) {
    while (true) {
        std::cout << prompt;
        double val = 0.0;
        if (std::cin >> val && val >= minVal && val <= maxVal) {
            clearInputStream();
            return val;
        }
        clearInputStream();
        std::cout << "  Please enter a number between " << minVal << " and " << maxVal << ".\n";
    }
}

inline std::string readNonEmptyLine(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        std::string line;
        std::getline(std::cin, line);
        const std::size_t first = line.find_first_not_of(" \t\r\n");
        if (first != std::string::npos) {
            const std::size_t last = line.find_last_not_of(" \t\r\n");
            return line.substr(first, last - first + 1);
        }
        std::cout << "  Input cannot be empty.\n";
    }
}

inline bool readYesNo(const std::string& prompt) {
    while (true) {
        std::cout << prompt << " (y/n): ";
        std::string line;
        std::getline(std::cin, line);
        if (!line.empty()) {
            const char c = static_cast<char>(std::tolower(static_cast<unsigned char>(line[0])));
            if (c == 'y') return true;
            if (c == 'n') return false;
        }
        std::cout << "  Please enter 'y' or 'n'.\n";
    }
}

inline void handleRegisterUnit(system::ERLHubManager& hub) {
    std::cout << "\n--- Register Response Unit ---\n"
              << "  1. Transport Convoy\n"
              << "  2. Mobile Medical Unit\n"
              << "  3. Air Ambulance (Virtual Diamond Hybrid)\n";
    const int kind = readInt("Select unit type (1-3): ", 1, 3);
    const std::string callsign = readNonEmptyLine("Enter callsign (e.g. RESCUE-1): ");
    const std::string zone = readNonEmptyLine("Enter assigned zone (e.g. NORTH): ");
    const int id = hub.allocateUnitId();

    if (kind == 1) {
        const double speed = readDouble("Max speed (km/h, 10-300): ", 10.0, 300.0);
        const double fuel = readDouble("Fuel percentage (0-100): ", 0.0, 100.0);
        const int cargo = readInt("Cargo capacity (kg, 100-20000): ", 100, 20000);
        hub.registerUnit(std::make_unique<models::TransportUnit>(
            id, callsign, zone, speed, fuel, cargo));
    } else if (kind == 2) {
        const int beds = readInt("Bed capacity (1-50): ", 1, 50);
        const int oxy = readInt("Oxygen cylinders (0-100): ", 0, 100);
        const int staff = readInt("Paramedic count (1-30): ", 1, 30);
        hub.registerUnit(std::make_unique<models::MedicalUnit>(
            id, callsign, zone, beds, oxy, staff));
    } else {
        const double speed = readDouble("Max speed (km/h, 80-600): ", 80.0, 600.0);
        const double fuel = readDouble("Fuel percentage (0-100): ", 0.0, 100.0);
        const int cargo = readInt("Cargo capacity (kg, 100-10000): ", 100, 10000);
        const int beds = readInt("Bed capacity (1-20): ", 1, 20);
        const int oxy = readInt("Oxygen cylinders (0-60): ", 0, 60);
        const int staff = readInt("Paramedic count (1-15): ", 1, 15);
        const double alt = readDouble("Max altitude (m, 500-12000): ", 500.0, 12000.0);
        const bool nvg = readYesNo("Night vision equipped?");
        hub.registerUnit(std::make_unique<models::AirAmbulance>(
            id, callsign, zone, speed, fuel, cargo, beds, oxy, staff, alt, nvg));
    }
    std::cout << "  Registered unit #" << id << " (" << callsign << ") successfully.\n";
}

inline void handleSupplyMenu(system::ERLHubManager& hub) {
    std::cout << "\n--- Supply Stockpile & Operator Overloading ---\n"
              << "  Current: " << hub.stockpile() << "\n"
              << "  1. Apply Standard Emergency Restock (++stockpile)\n"
              << "  2. Merge Incoming Supply Shipment (operator+)\n"
              << "  3. Inspect Individual Resource via operator[]\n";
    const int sub = readInt("Choose action (1-3): ", 1, 3);
    if (sub == 1) {
        ++hub.stockpile();
        std::cout << "  Updated: " << hub.stockpile() << "\n";
    } else if (sub == 2) {
        const std::string name = readNonEmptyLine("Shipment batch name: ");
        const int med = readInt("Medical kits: ", 0, 10000);
        const int food = readInt("Food packs: ", 0, 10000);
        const int water = readInt("Water (L): ", 0, 50000);
        const int fuel = readInt("Fuel (L): ", 0, 50000);
        core::SupplyBatch incoming(name, med, food, water, fuel);
        hub.stockpile() = hub.stockpile() + incoming;
        std::cout << "  Merged: " << hub.stockpile() << "\n";
    } else {
        const std::size_t idx = static_cast<std::size_t>(
            readInt("Resource index (0=Med, 1=Food, 2=Water, 3=Fuel): ", 0, 3));
        std::cout << "  stockpile[" << idx << "] = " << hub.stockpile()[idx] << "\n";
    }
}

inline void printMenu() {
    std::cout << "\n====================================================\n"
              << "   ERL-HUB :: Emergency Response & Logistics Hub\n"
              << "====================================================\n"
              << "  1. Register Response Unit\n"
              << "  2. View All Response Units (Polymorphic Display)\n"
              << "  3. View Units Sorted by Readiness / Filter by Zone\n"
              << "  4. Enqueue Emergency Incident (Priority Queue)\n"
              << "  5. View Pending Dispatch Queue\n"
              << "  6. Dispatch Top-Priority Incident\n"
              << "  7. Recall Unit / Toggle Maintenance Status\n"
              << "  8. Manage Supply Stockpile (Operator Overloading)\n"
              << "  9. Run HubAuditor Report (Friend Class + Deep Copy)\n"
              << " 10. View Analytics & Dispatch History (STL)\n"
              << " 11. Save Hub State to Binary File (data/erl_hub.bin)\n"
              << " 12. Load Hub State from Binary File (data/erl_hub.bin)\n"
              << " 13. Seed Sample Demo Data\n"
              << " 14. Run Built-in Self-Tests\n"
              << "  0. Exit\n"
              << "----------------------------------------------------\n";
}

inline void runInteractiveMenu(system::ERLHubManager& hub) {
    const std::string defaultDataPath = "data/erl_hub.bin";

    while (true) {
        printMenu();
        const int choice = readInt("Enter choice: ", 0, 14);
        if (choice == 0) {
            std::cout << "Shutting down ERL-HUB. Goodbye!\n";
            break;
        }

        try {
            switch (choice) {
                case 1:
                    handleRegisterUnit(hub);
                    break;
                case 2:
                    std::cout << "\n--- Registered Response Units ---\n";
                    hub.displayAllUnits(std::cout);
                    break;
                case 3: {
                    std::cout << "\n  1. Sort all units by readiness (descending)\n"
                              << "  2. Filter units by zone\n";
                    const int mode = readInt("Select view (1-2): ", 1, 2);
                    if (mode == 1) {
                        const auto sorted = hub.getUnitsSortedByReadiness();
                        if (sorted.empty()) {
                            std::cout << "  No units registered.\n";
                        } else {
                            for (const auto* u : sorted) {
                                std::cout << "  " << *u << "\n";
                            }
                        }
                    } else {
                        const std::string z = readNonEmptyLine("Enter zone name: ");
                        const auto filtered = hub.filterUnitsByZone(z);
                        if (filtered.empty()) {
                            std::cout << "  No units found in zone '" << z << "'.\n";
                        } else {
                            for (const auto* u : filtered) {
                                std::cout << "  " << *u << "\n";
                            }
                        }
                    }
                    break;
                }
                case 4: {
                    const std::string title = readNonEmptyLine("Incident title: ");
                    const std::string zone = readNonEmptyLine("Incident zone: ");
                    const int sev = readInt("Severity (1-10): ", 1, 10);
                    const int cargo = readInt("Required cargo (kg): ", 0, 20000);
                    const int cas = readInt("Estimated casualties: ", 0, 1000);
                    const bool air = readYesNo("Requires air support?");
                    const int id = hub.enqueueIncident(title, zone, sev, cargo, cas, air);
                    std::cout << "  Enqueued incident INC-" << id << ".\n";
                    break;
                }
                case 5:
                    std::cout << "\n--- Pending Priority Dispatch Queue ---\n";
                    hub.displayPendingQueue(std::cout);
                    break;
                case 6: {
                    const auto rec = hub.dispatchNextIncident();
                    std::cout << "  DISPATCHED INC-" << rec.incidentId
                              << " (" << rec.incidentTitle << ") -> "
                              << rec.unitCallsign << " [#" << rec.unitId
                              << "] | Readiness: " << std::fixed << std::setprecision(1)
                              << rec.readinessAtDispatch << "\n";
                    break;
                }
                case 7: {
                    const int id = readInt("Enter Unit ID: ", 1, 999999);
                    std::cout << "  1. Recall to Available\n"
                              << "  2. Send to Maintenance\n";
                    const int action = readInt("Select action (1-2): ", 1, 2);
                    if (action == 1) {
                        hub.recallUnit(id);
                        std::cout << "  Unit #" << id << " recalled to AVAILABLE.\n";
                    } else {
                        hub.setUnitMaintenance(id, true);
                        std::cout << "  Unit #" << id << " placed in MAINTENANCE.\n";
                    }
                    break;
                }
                case 8:
                    handleSupplyMenu(hub);
                    break;
                case 9:
                    std::cout << "\n--- HubAuditor Diagnostic Report ---\n";
                    hub.runAuditorReport(std::cout);
                    break;
                case 10:
                    std::cout << "\n";
                    hub.displayAnalytics(std::cout);
                    break;
                case 11: {
                    std::cout << "Save path [Enter for " << defaultDataPath << "]: ";
                    std::string path;
                    std::getline(std::cin, path);
                    if (path.empty()) path = defaultDataPath;
                    hub.saveToBinaryFile(path);
                    std::cout << "  Saved hub state to '" << path << "'.\n";
                    break;
                }
                case 12: {
                    std::cout << "Load path [Enter for " << defaultDataPath << "]: ";
                    std::string path;
                    std::getline(std::cin, path);
                    if (path.empty()) path = defaultDataPath;
                    hub.loadFromBinaryFile(path);
                    std::cout << "  Loaded hub state from '" << path << "' ("
                              << hub.unitCount() << " units, "
                              << hub.pendingIncidentCount() << " pending incidents).\n";
                    break;
                }
                case 13:
                    hub.seedSampleData();
                    std::cout << "  Seeded sample demo data (" << hub.unitCount()
                              << " units, " << hub.pendingIncidentCount() << " incidents).\n";
                    break;
                case 14:
                    tests::runAllSelfTests(std::cout);
                    break;
                default:
                    break;
            }
        } catch (const exceptions::HubException& ex) {
            std::cout << "  [ERROR] " << ex.what() << "\n";
        } catch (const std::exception& ex) {
            std::cout << "  [UNEXPECTED ERROR] " << ex.what() << "\n";
        }
    }
}

} // namespace erl_hub::ui

// ============================================================================
// SECTION 10: APPLICATION ENTRY POINT
// ============================================================================
int main(int argc, char* argv[]) {
    if (argc > 1 && std::string(argv[1]) == "--self-test") {
        const bool ok = erl_hub::tests::runAllSelfTests(std::cout);
        return ok ? 0 : 1;
    }

    erl_hub::system::ERLHubManager hub;
    erl_hub::ui::runInteractiveMenu(hub);
    return 0;
}
