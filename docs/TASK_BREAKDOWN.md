# PushButton Library - Task Breakdown

**Source Design Document:** docs/PushButton_Library_Design.md

This document breaks down the PushButton library implementation into individual tasks
based on the 4-phase implementation plan from the design document.

---

## Overview

The PushButton library provides a reusable Arduino/ESP32 push button interface for the
Adafruit ESP32-S3 Reverse TFT Feather with three press types (short, medium, long) and
callback architecture.

### Task Naming Convention
All tasks use the prefix `PB-XXX` where:
- `PB` = PushButton library
- `XXX` = Sequential task number

---

## Phase 1: Core Library (Priority)

### PB-001: Create PushButtonConfig.h
**Priority:** HIGH
**Category:** feature
**Prerequisites:** None

**Description:**
Create the configuration header file containing all timing constants for the button library.

**Acceptance Criteria:**
- File created at `src/PushButtonConfig.h`
- Contains `constexpr` definitions for:
  - `DEBOUNCE_MS` (default: 50ms)
  - `SHORT_PRESS_MAX_MS` (default: 300ms)
  - `MEDIUM_PRESS_MAX_MS` (default: 1000ms)
  - `LONG_PRESS_MIN_MS` (derived from MEDIUM_PRESS_MAX_MS + 1)
- Include guards present
- Comments explaining each constant's purpose
- File compiles without errors

**Reference:** Design doc Section 3 (Timing Classification)

---

### PB-002: Create PushButton.h API Header
**Priority:** HIGH
**Category:** feature
**Prerequisites:** PB-001

**Description:**
Create the main public API header file defining types, enums, and function declarations.

**Acceptance Criteria:**
- File created at `src/PushButton.h`
- Includes `PushButtonConfig.h`
- Defines `ButtonState` enum (IDLE, PRESSED, RELEASED, DEBOUNCING)
- Defines `PressType` enum (SHORT, MEDIUM, LONG)
- Defines `ButtonContext` struct with volatile members
- Declares `PushButton_init()` function
- Declares `handleButtonInterrupts()` function
- Declares 9 callback function prototypes (doButtonXYPress)
- Include guards present
- Proper use of `extern "C"` for C++ compatibility

**Reference:** Design doc Sections 4, 7 (State Machine, Callback Architecture)

---

### PB-003: Create PushButton.cpp Implementation
**Priority:** HIGH
**Category:** feature
**Prerequisites:** PB-002

**Description:**
Create the main implementation file with state machine logic, ISR handlers, and callback dispatch.

**Acceptance Criteria:**
- File created at `src/PushButton.cpp`
- Includes `PushButton.h`
- Implements ISR handler with `IRAM_ATTR` for ESP32
- Implements `PushButton_init()` to set up pins and attach interrupts
- Implements `handleButtonInterrupts()` with debounce and classification logic
- Implements `classifyPress()` helper function
- Implements `dispatchCallback()` with function pointer table
- Provides weak default implementations for 9 callbacks
- Uses `volatile` correctly for shared ISR variables
- Follows ISR safety rules (no heap, no TFT, minimal work)

**Reference:** Design doc Sections 5, 6, 7 (ISR Design, Loop Handler, Callbacks)

---

### PB-004: Implement 9 Callback Stubs
**Priority:** HIGH
**Category:** feature
**Prerequisites:** PB-003

**Description:**
Ensure all 9 callback stubs are properly declared and have weak default implementations.

**Acceptance Criteria:**
- All 9 callbacks declared: doButton1ShortPress, doButton1MediumPress, doButton1LongPress,
  doButton2ShortPress, doButton2MediumPress, doButton2LongPress,
  doButton3ShortPress, doButton3MediumPress, doButton3LongPress
- Weak attribute applied so users can override
- Default implementations print to Serial for debugging
- Function pointer table correctly initialized

**Reference:** Design doc Section 7 (Callback Architecture)

---

## Phase 2: Example & Docs

### PB-005: Create BasicUsage.ino Example Sketch
**Priority:** MEDIUM
**Category:** feature
**Prerequisites:** PB-003

**Description:**
Create a drop-in example sketch demonstrating basic library usage.

**Acceptance Criteria:**
- File created at `examples/BasicUsage/BasicUsage.ino`
- Includes `PushButton.h`
- Defines placeholder pin constants (with comments to replace)
- Implements `setup()` calling `PushButton_init()`
- Implements `loop()` calling `handleButtonInterrupts()`
- Overrides all 9 callback stubs with Serial.println examples
- Comments explaining each section
- Compiles with Arduino CLI (may need mock headers)

**Reference:** Design doc Section 11 (Example Sketch)

---

### PB-006: Create Integration_Guide.md Documentation
**Priority:** MEDIUM
**Category:** documentation
**Prerequisites:** PB-005

**Description:**
Create integration guide explaining how to add the library to existing projects.

**Acceptance Criteria:**
- File created at `docs/Integration_Guide.md`
- Step-by-step instructions for:
  - Copying library files to project
  - Including headers
  - Initializing in setup()
  - Calling handler in loop()
  - Implementing callbacks
- Pin configuration guidance
- Timing customization instructions
- Troubleshooting section
- At least 50 lines of useful content

**Reference:** Design doc Section 10 (File Structure)

---

## Phase 3: Testing

### PB-007: Create mock_arduino.h Mock Header
**Priority:** MEDIUM
**Category:** feature
**Prerequisites:** PB-003

**Description:**
Create Arduino function mocks for desktop unit testing.

**Acceptance Criteria:**
- File created at `test/mock_arduino.h`
- Mocks `millis()` with controllable time advancement
- Mocks `digitalRead()` with settable pin states
- Mocks `pinMode()`, `attachInterrupt()`, `digitalPinToInterrupt()`
- Provides `advance_millis()`, `mock_press()`, `mock_release()` helpers
- Provides `reset_mocks()` for test isolation
- Compatible with standard C++ compilers (g++, clang++)

**Reference:** Design doc Section 12 (Testing Strategy)

---

### PB-008: Create test_state_machine.cpp Unit Tests
**Priority:** MEDIUM
**Category:** feature
**Prerequisites:** PB-007

**Description:**
Create comprehensive unit tests for the button state machine.

**Acceptance Criteria:**
- File created at `test/test_state_machine.cpp`
- Tests for all test cases from design doc:
  - Short press (100ms)
  - Medium press (500ms)
  - Long press (2000ms)
  - Debounce rejection (<50ms)
  - Boundary tests (300ms, 301ms, 1000ms, 1001ms)
  - Independent button handling
- Uses mock_arduino.h for time simulation
- Tracks which callbacks were invoked
- Reports pass/fail status
- Can be run with g++ on desktop

**Reference:** Design doc Section 12 (Test Cases table)

---

### PB-009: Create run_tests.sh Test Runner
**Priority:** LOW
**Category:** feature
**Prerequisites:** PB-008

**Description:**
Create a shell script to compile and run the unit tests.

**Acceptance Criteria:**
- File created at `test/run_tests.sh`
- Compiles test files with g++ or clang++
- Runs the test executable
- Reports overall pass/fail status
- Executable permissions set
- Works on Linux/macOS

**Reference:** Design doc Section 10 (File Structure)

---

## Phase 4: Confirmation Dialog

### PB-010: Implement confirmDestructiveAction() Skeleton
**Priority:** LOW
**Category:** feature
**Prerequisites:** PB-003

**Description:**
Create the skeleton implementation for the destructive action confirmation dialog.

**Acceptance Criteria:**
- Function added to `PushButton.cpp`
- Declaration added to `PushButton.h`
- Takes parameters: title, prompt, timeoutMs (default 10000)
- Returns bool (true = confirmed, false = cancelled/timeout)
- Contains placeholder comments for TFT drawing
- Implements timeout countdown logic
- Processes button interrupts during wait loop
- Uses `yield()` for ESP32 background tasks

**Reference:** Design doc Section 9 (Destructive Action Confirmation)

---

## Task Dependency Graph

```
PB-001 (Config)
    |
    v
PB-002 (Header)
    |
    v
PB-003 (Implementation)
    |
    +---> PB-004 (Callbacks) ---> [Phase 1 Complete]
    |
    +---> PB-005 (Example) ---> PB-006 (Integration Guide) ---> [Phase 2 Complete]
    |
    +---> PB-007 (Mocks) ---> PB-008 (Tests) ---> PB-009 (Runner) ---> [Phase 3 Complete]
    |
    +---> PB-010 (Confirmation) ---> [Phase 4 Complete]
```

---

## Summary

| Phase | Tasks | Priority | Description |
|-------|-------|----------|-------------|
| 1 | PB-001 to PB-004 | HIGH | Core library implementation |
| 2 | PB-005 to PB-006 | MEDIUM | Example and documentation |
| 3 | PB-007 to PB-009 | MEDIUM | Testing infrastructure |
| 4 | PB-010 | LOW | Confirmation dialog skeleton |

**Total Tasks:** 10
**Critical Path:** PB-001 -> PB-002 -> PB-003 (must complete sequentially)

---

*Generated from PushButton_Library_Design.md v1.0*
