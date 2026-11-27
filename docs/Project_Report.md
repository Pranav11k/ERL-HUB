# ERL-HUB Project Report

## 1. Overview

**ERL-HUB (Emergency Response & Logistics Hub)** is a C++17 console application designed to simulate an integrated emergency dispatch and relief logistics command center. The entire application resides in a single, cleanly sectioned source file ([main.cpp](file:///c:/project_cpp/main.cpp)) with zero external dependencies, making it straightforward to compile, inspect, and demonstrate during an OOP viva.

## 2. Logical Namespace Architecture

Inside `main.cpp`, components are organized into cohesive namespaces:

| Namespace | Responsibility |
| :--- | :--- |
| `erl_hub::exceptions` | Custom exception hierarchy rooted at `HubException : public std::exception` |
| `erl_hub::utils` | Generic helper templates (`clampValue`, `countMatching`) and safe binary stream helpers |
| `erl_hub::core` | `TelemetryBuffer` (manual `new[]`/`delete[]` + Rule of Five) and `SupplyBatch` (operator overloading) |
| `erl_hub::models` | Virtual base `HubEntity`, derived units (`TransportUnit`, `MedicalUnit`, `AirAmbulance`), `EmergencyIncident`, and `DispatchRecord` |
| `erl_hub::containers` | Custom generic `PriorityDispatchQueue<T, Compare>` binary max-heap template |
| `erl_hub::audit` | `HubAuditor` friend class for internal telemetry inspection and deep copy verification |
| `erl_hub::system` | `ERLHubManager` controller managing fleet state, STL analytics, dispatch matching, and binary file I/O |
| `erl_hub::tests` | Built-in self-test suite (`runAllSelfTests`, runnable via menu option 14 or `--self-test`) |
| `erl_hub::ui` | Resilient interactive console menu and input validation helpers |

## 3. Domain Hierarchy (Diamond Inheritance)

```text
           HubEntity (Abstract Virtual Base)
            /                        \
    (virtual public)          (virtual public)
          /                            \
    TransportUnit                  MedicalUnit
          \                            /
           \                          /
            +-----> AirAmbulance <---+
```

Because both `TransportUnit` and `MedicalUnit` inherit from `HubEntity` using `virtual public HubEntity`, `AirAmbulance` contains **one shared `HubEntity` subobject** rather than duplicate copies of `id_`, `callsign_`, `zone_`, `status_`, and `telemetry_`.

## 4. Binary Persistence Design

`ERLHubManager::saveToBinaryFile` and `ERLHubManager::loadFromBinaryFile` persist the entire system state in a structured binary format:

1. 4-byte magic signature (`ERLH`) and format version (`1`)
2. ID allocation counters (`nextUnitId_`, `nextIncidentId_`)
3. `SupplyBatch` stockpile
4. Polymorphic unit records prefixed by `EntityType` (`Transport`, `Medical`, `AirAmbulance`)
5. Raw heap contents of `PriorityDispatchQueue<EmergencyIncident>` (re-heapified on load via `loadFromVector`)
6. `std::deque<DispatchRecord>` history
7. Zone incident map (`std::map<std::string, int>`) and active zone set (`std::set<std::string>`)

`loadFromBinaryFile` reads into temporary containers first and commits atomically only after all reads succeed, protecting existing state on corrupt or missing files.
