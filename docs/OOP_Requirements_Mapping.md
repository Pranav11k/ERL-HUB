# OOP Requirements Mapping (Units I – IV)

This document maps each syllabus requirement to its exact implementation in [main.cpp](file:///c:/project_cpp/main.cpp).

## Unit I: OOP Fundamentals, Memory Management & Friend Class

- **Classes, Encapsulation & Static Members**:
  - `erl_hub::models::HubEntity` encapsulates `id_`, `callsign_`, `zone_`, `status_`, and `telemetry_`, and tracks `static int totalUnitsCreated_` via `getTotalUnitsCreated()`.
- **Constructors, Destructors & Rule of Five**:
  - `erl_hub::core::TelemetryBuffer` manages raw dynamic heap arrays (`char* sensorTag_`, `int* readings_`) allocated with `new[]` and released in `~TelemetryBuffer()` with `delete[]`.
- **Deep Copy Constructor & Copy Assignment**:
  - `TelemetryBuffer(const TelemetryBuffer&)` allocates fresh heap arrays and copies elements rather than pointers.
  - `TelemetryBuffer::operator=` provides self-assignment protection and exception-safe replacement of buffers.
  - `HubAuditor::verifyDeepCopy` demonstrates distinct heap addresses (`rawReadingsAddress()`) before and after mutation.
- **Friend Class**:
  - `erl_hub::audit::HubAuditor` is declared `friend class` inside `HubEntity`, enabling direct inspection of `id_`, `callsign_`, `zone_`, `status_`, and private `telemetry_` state.

## Unit II: Operator Overloading & Inheritance

- **Operator Overloading**:
  - `SupplyBatch`: `operator+` (merge batches), `operator++` prefix & postfix (standard restock), `operator[]` (indexed resource access with bounds checking), `operator==`, `operator<`, `friend operator<<`, `friend operator>>`.
  - `TelemetryBuffer`: `operator[]` (const and non-const bounds-checked sample access) and `operator=`.
  - `EmergencyIncident`: `operator++` (severity escalation), `operator<` (priority ordering), `operator==`, `friend operator<<`.
  - `HubEntity`: `friend operator<<` delegating to virtual `displayDetails`.
- **Virtual Inheritance (Diamond Problem Resolution)**:
  - `TransportUnit : virtual public HubEntity`
  - `MedicalUnit : virtual public HubEntity`
  - `AirAmbulance : public TransportUnit, public MedicalUnit`
  - `AirAmbulance::virtualBasePointers()` verifies that upcasting via `TransportUnit*` and `MedicalUnit*` yields the identical `HubEntity*` address.

## Unit III: Polymorphism, Templates & Exceptions

- **Abstract Base Class & Runtime Polymorphism**:
  - `HubEntity` declares pure virtual functions `getType()`, `getRoleName()`, `calculateReadinessScore()`, `displayDetails()`, and `clone()`, plus a virtual destructor.
  - `ERLHubManager` stores `std::vector<std::unique_ptr<HubEntity>>` and dispatches virtual calls polymorphically at runtime, using `dynamic_cast<const AirAmbulance*>` in `HubAuditor::inspectUnit`.
- **Generic Templates**:
  - `erl_hub::containers::PriorityDispatchQueue<T, Compare>` implements a generic binary max-heap template (`push`, `pop`, `top`, `empty`, `size`, `clear`, `orderedSnapshot`, `loadFromVector`).
  - Function templates `clampValue<T>` and `countMatching<Container, Predicate>` in `erl_hub::utils`.
- **Custom Exception Hierarchy**:
  - `HubException : public std::exception` with specialized classes `InvalidInputException`, `EntityNotFoundException`, `DuplicateIdException`, `InsufficientResourceException`, `QueueEmptyException`, and `FileIOException`.

## Unit IV: Binary File Handling & STL

- **Binary File Handling**:
  - `ERLHubManager::saveToBinaryFile` and `loadFromBinaryFile` use `std::ofstream` / `std::ifstream` in `std::ios::binary` mode with magic header validation (`ERLH`), version checking, length-prefixed string serialization (`writeBinaryString` / `readBinaryString`), and `EntityType` factory reconstruction (`createUnitByType`).
- **STL Containers**:
  - `std::vector` (units and heap storage), `std::deque` (`dispatchHistory_`), `std::map` (`zoneIncidentCounts_`), `std::set` (`activeZones_`).
- **STL Algorithms**:
  - `std::find_if` (unit lookup by ID), `std::sort` & `std::transform` (descending readiness sorting), `std::for_each` (zone filtering), `std::count_if` (status counts), and `std::accumulate` (average readiness calculation).
