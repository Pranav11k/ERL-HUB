# ERL-HUB Testing Report

## 1. Compilation Verification

Compiled on Windows (MSYS2 `g++ 15.2.0`) with strict C++17 warning flags:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp -o erl_hub
```

- **Exit Code**: `0`
- **Warnings / Errors**: `0` warnings, `0` errors.

## 2. Built-in Self-Test Suite (`./erl_hub --self-test`)

All 9 automated checks passed (`9 passed, 0 failed`):

| # | Test Case | Result |
| :--- | :--- | :--- |
| 1 | `TelemetryBuffer` deep copy allocates separate heap buffers and preserves original | PASS |
| 2 | `SupplyBatch` `operator+` and `operator[]` | PASS |
| 3 | `SupplyBatch` prefix `++` and `operator<` | PASS |
| 4 | Virtual inheritance shares single `HubEntity` base subobject in `AirAmbulance` | PASS |
| 5 | Runtime polymorphism resolves `AirAmbulance` role and air dispatch capability | PASS |
| 6 | `PriorityDispatchQueue` throws `QueueEmptyException` on empty `pop()` | PASS |
| 7 | `PriorityDispatchQueue` dequeues highest-severity incident first | PASS |
| 8 | Dispatcher assigns `EAGLE-AIR` to severity-10 air-support incident | PASS |
| 9 | Binary save/load restores exact unit, incident, history, and supply counts | PASS |

## 3. End-to-End Interactive Menu & Binary Persistence Test

Verified via scripted console input against `erl_hub.exe`:

1. **Seed Sample Data (Option 13)**: Created 4 units (`ALPHA-TRN`, `BRAVO-MED`, `EAGLE-AIR`, `DELTA-TRN`) and 3 incidents.
2. **Polymorphic Display & Readiness Sort (Options 2 & 3)**: Displayed unit-specific attributes and sorted descending (`86.2`, `83.2`, `81.9`, `69.2`).
3. **Priority Dispatch (Option 6)**: Dispatched `INC-1002` (Severity 10, Air Required) to `EAGLE-AIR [#103]`, updating its status to `DISPATCHED` and deducting supplies (`MedKits: 37, FoodPacks: 114, Water: 488, Fuel: 560`).
4. **Friend Auditor & Deep Copy Check (Option 9)**: Confirmed `Transport* == Medical*` single virtual base pointer (`0x251efdb2718` in that run) and distinct deep-copied `TelemetryBuffer` heap pointers (`PASS`).
5. **Binary Save & Reload (Options 11 & 12)**: Saved state to `data/erl_hub.bin`, registered an additional unit (`#105 TEST-TRN`), reloaded `data/erl_hub.bin`, and verified restoration of the exact 4 saved units, 2 pending incidents, 1 dispatch history entry, and supply stockpile.
