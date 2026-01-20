# PushButton Library Design Document

## Overview

A reusable Arduino/ESP32 push button library for the **Adafruit ESP32-S3 Reverse TFT Feather** that detects three press types (short, medium, long) for each of the 3 onboard buttons, with clean callback architecture and optional destructive action confirmation.

---

## 1. Feasibility Assessment

### Can We Build This Without Hardware?

**YES** - Here's our verification strategy:

| Aspect | Without Hardware | With Hardware |
|--------|-----------------|---------------|
| Compilation | Arduino CLI / PlatformIO | Arduino IDE |
| Logic Testing | Mock `millis()` unit tests | Real button presses |
| State Machine | Desktop simulation | Live validation |
| Timing Accuracy | Simulated timestamps | Oscilloscope verification |

### What We Can Deliver
- Fully compilable `.h` / `.cpp` library pair
- Example sketch with pin placeholders
- Desktop unit tests with mocked timing
- Clear documentation for hardware integration

### What Requires Hardware Testing
- Actual debounce timing calibration
- ISR behavior under real interrupt load
- TFT confirmation dialog appearance
- Button "feel" tuning

---

## 2. Architecture Overview

```
                    +------------------+
                    |   GPIO ISRs      |
                    |  (minimal work)  |
                    +--------+---------+
                             |
                    Sets flags & timestamps
                             |
                             v
+----------------+  +------------------+  +------------------+
|   loop()       |->| handleButton-    |->| State Machine    |
|                |  | Interrupts()     |  | (per button)     |
+----------------+  +------------------+  +--------+---------+
                                                   |
                                    On release, classifies duration
                                                   |
                                                   v
                                         +------------------+
                                         | Callback Router  |
                                         | (9 functions)    |
                                         +------------------+
                                                   |
                    +------------+------------+----+----+
                    v            v            v         v
              doButton1     doButton1    doButton1   ... (9 total)
              ShortPress()  MediumPress() LongPress()
```

---

## 3. Timing Classification

### Configuration Constants

```cpp
// Timing thresholds (all in milliseconds)
constexpr uint32_t DEBOUNCE_MS          = 50;    // Debounce window
constexpr uint32_t SHORT_PRESS_MAX_MS   = 300;   // 0-300ms = short
constexpr uint32_t MEDIUM_PRESS_MAX_MS  = 1000;  // 301-1000ms = medium
constexpr uint32_t LONG_PRESS_MIN_MS    = 1001;  // >1000ms = long
```

### Classification Logic (No Gaps/Overlaps)

```
Duration d:
  if (d <= SHORT_PRESS_MAX_MS)           -> SHORT
  else if (d <= MEDIUM_PRESS_MAX_MS)     -> MEDIUM
  else                                    -> LONG
```

This creates clean, non-overlapping ranges:
- **Short**: 0ms to 300ms
- **Medium**: 301ms to 1000ms
- **Long**: 1001ms+

---

## 4. Per-Button State Machine

Each button runs an independent finite state machine:

```
                     +--------+
          ISR: RISE  |  IDLE  |
         +---------->|        |<-----------+
         |           +---+----+            |
         |               |                 |
         |    ISR: FALL  | (record         |
         |               |  pressStartTime)|
         |               v                 |
         |           +--------+            |
         |           | PRESSED|            |
         |           +---+----+            |
         |               |                 |
         |    ISR: RISE  | (record         |
         |               |  releaseTime)   |
         |               v                 |
         |           +--------+            |
         |           |RELEASED|            |
         |           +---+----+            |
         |               |                 |
         |  In loop():   | (after          |
         |               |  DEBOUNCE_MS)   |
         |               v                 |
         |           +--------+            |
         +-----------+CLASSIFY|------------+
                     | & CALL |
                     +--------+
```

### State Definitions

```cpp
enum class ButtonState : uint8_t {
    IDLE,       // Not pressed, waiting for press
    PRESSED,    // Button currently held down
    RELEASED,   // Button released, awaiting classification
    DEBOUNCING  // Ignoring bounces (optional sub-state)
};
```

### Per-Button Data Structure

```cpp
struct ButtonContext {
    volatile ButtonState state;
    volatile uint32_t pressStartTime;
    volatile uint32_t releaseTime;
    volatile bool eventPending;    // Flag for loop() to process
    uint32_t lastDebounceTime;
    uint8_t pin;
};
```

---

## 5. ISR Design (Minimal Work)

ISRs must be **fast** and **safe** - no TFT, no Serial, no heap allocation.

```cpp
void IRAM_ATTR buttonISR(void* arg) {
    ButtonContext* ctx = static_cast<ButtonContext*>(arg);
    uint32_t now = millis();  // Safe in ESP32 ISR

    bool pressed = (digitalRead(ctx->pin) == LOW);  // Active low

    if (pressed && ctx->state == ButtonState::IDLE) {
        ctx->pressStartTime = now;
        ctx->state = ButtonState::PRESSED;
    }
    else if (!pressed && ctx->state == ButtonState::PRESSED) {
        ctx->releaseTime = now;
        ctx->state = ButtonState::RELEASED;
        ctx->eventPending = true;
    }
}
```

**Key ISR Safety Rules:**
- Use `IRAM_ATTR` for ESP32 (keeps ISR in RAM)
- Only set flags and timestamps
- No function calls except `millis()` and `digitalRead()`
- Mark shared variables as `volatile`

---

## 6. Loop Handler: `handleButtonInterrupts()`

Called frequently from `loop()`, handles debounce and classification:

```cpp
void handleButtonInterrupts() {
    uint32_t now = millis();

    for (int i = 0; i < NUM_BUTTONS; i++) {
        ButtonContext& ctx = buttons[i];

        if (!ctx.eventPending) continue;

        // Debounce check
        if (now - ctx.releaseTime < DEBOUNCE_MS) continue;

        // Calculate press duration
        uint32_t duration = ctx.releaseTime - ctx.pressStartTime;

        // Classify and dispatch
        PressType type = classifyPress(duration);
        dispatchCallback(i, type);

        // Reset state
        ctx.eventPending = false;
        ctx.state = ButtonState::IDLE;
    }
}
```

---

## 7. Callback Architecture

### The 9 Callback Stubs

```cpp
// Button 1
void doButton1ShortPress()  { /* User implements */ }
void doButton1MediumPress() { /* User implements */ }
void doButton1LongPress()   { /* User implements */ }

// Button 2
void doButton2ShortPress()  { /* User implements */ }
void doButton2MediumPress() { /* User implements */ }
void doButton2LongPress()   { /* User implements */ }

// Button 3
void doButton3ShortPress()  { /* User implements */ }
void doButton3MediumPress() { /* User implements */ }
void doButton3LongPress()   { /* User implements */ }
```

### Callback Dispatch Table

```cpp
typedef void (*ButtonCallback)();

ButtonCallback callbacks[NUM_BUTTONS][3] = {
    {doButton1ShortPress, doButton1MediumPress, doButton1LongPress},
    {doButton2ShortPress, doButton2MediumPress, doButton2LongPress},
    {doButton3ShortPress, doButton3MediumPress, doButton3LongPress}
};

void dispatchCallback(uint8_t buttonIndex, PressType type) {
    if (buttonIndex < NUM_BUTTONS && type < 3) {
        callbacks[buttonIndex][static_cast<uint8_t>(type)]();
    }
}
```

---

## 8. Multi-Button Policy

**Policy: Independent Processing**

Each button is tracked independently. If two buttons are pressed simultaneously:
- Each gets its own state machine instance
- Each will fire its own callback when released
- No "first down wins" needed since they don't interfere

This is the simplest and most predictable behavior. Chord detection can be added later if needed.

---

## 9. Destructive Action Confirmation

### API

```cpp
bool confirmDestructiveAction(
    const char* title,      // e.g., "Clear WiFi?"
    const char* prompt,     // e.g., "Press BTN1 to confirm, BTN2 to cancel"
    uint32_t timeoutMs      // Default: 10000 (10 seconds)
);
```

### UX Flow

```
+---------------------------+
|     [title]               |
|                           |
|   [prompt text]           |
|                           |
|   BTN1: Confirm           |
|   BTN2: Cancel            |
|                           |
|   Timeout in: 8s          |
+---------------------------+
```

### Implementation Sketch

```cpp
bool confirmDestructiveAction(const char* title, const char* prompt,
                               uint32_t timeoutMs = 10000) {
    uint32_t startTime = millis();

    // TODO: Draw confirmation screen to TFT
    // drawConfirmationScreen(title, prompt);

    while (millis() - startTime < timeoutMs) {
        handleButtonInterrupts();  // Keep processing

        // Check for confirmation (Button 1 short press)
        if (button1ConfirmFlag) {
            button1ConfirmFlag = false;
            // TODO: Clear TFT
            return true;  // Confirmed
        }

        // Check for cancel (Button 2 any press)
        if (button2CancelFlag) {
            button2CancelFlag = false;
            // TODO: Clear TFT
            return false;  // Cancelled
        }

        // TODO: Update countdown display
        yield();  // Let ESP32 background tasks run
    }

    // TODO: Clear TFT
    return false;  // Timeout = cancel
}
```

---

## 10. File Structure

```
pushbuttons/
├── src/
│   ├── PushButton.h          # Public API, constants, types
│   ├── PushButton.cpp        # Implementation
│   └── PushButtonConfig.h    # User-tunable timing constants
├── examples/
│   └── BasicUsage/
│       └── BasicUsage.ino    # Drop-in example sketch
├── test/
│   ├── test_state_machine.cpp    # Desktop unit tests
│   ├── mock_arduino.h            # Mock millis(), digitalRead()
│   └── run_tests.sh              # Test runner script
└── docs/
    ├── PushButton_Library_Design.md  # This document
    └── Integration_Guide.md          # How to add to your sketch
```

---

## 11. Example Sketch (Drop-in Template)

```cpp
#include "PushButton.h"

// Pin definitions for Adafruit ESP32-S3 Reverse TFT Feather
// (Replace with actual pin numbers from board documentation)
#define BUTTON1_PIN  0   // Placeholder - check schematic
#define BUTTON2_PIN  1   // Placeholder - check schematic
#define BUTTON3_PIN  2   // Placeholder - check schematic

void setup() {
    Serial.begin(115200);

    // Initialize button library
    PushButton_init(BUTTON1_PIN, BUTTON2_PIN, BUTTON3_PIN);

    Serial.println("Button library initialized!");
}

void loop() {
    // MUST call frequently - handles debounce and callbacks
    handleButtonInterrupts();

    // Your other code here...
}

// ============ Implement Your Callbacks ============

void doButton1ShortPress() {
    Serial.println("Button 1: SHORT");
}

void doButton1MediumPress() {
    Serial.println("Button 1: MEDIUM");
}

void doButton1LongPress() {
    Serial.println("Button 1: LONG");
}

void doButton2ShortPress() {
    Serial.println("Button 2: SHORT");
}

void doButton2MediumPress() {
    Serial.println("Button 2: MEDIUM");
}

void doButton2LongPress() {
    Serial.println("Button 2: LONG");
}

void doButton3ShortPress() {
    Serial.println("Button 3: SHORT");
}

void doButton3MediumPress() {
    Serial.println("Button 3: MEDIUM");
}

void doButton3LongPress() {
    Serial.println("Button 3: LONG");
}
```

---

## 12. Testing Strategy (Without Hardware)

### Desktop Unit Tests

We can test the pure logic by mocking Arduino functions:

```cpp
// mock_arduino.h
static uint32_t mock_millis_value = 0;
uint32_t millis() { return mock_millis_value; }
void advance_millis(uint32_t ms) { mock_millis_value += ms; }

static int mock_pin_states[3] = {HIGH, HIGH, HIGH};
int digitalRead(int pin) { return mock_pin_states[pin]; }
void mock_press(int pin) { mock_pin_states[pin] = LOW; }
void mock_release(int pin) { mock_pin_states[pin] = HIGH; }
```

### Test Cases

| Test | Setup | Expected |
|------|-------|----------|
| Short press | Press 100ms, release | `doButton1ShortPress()` called |
| Medium press | Press 500ms, release | `doButton1MediumPress()` called |
| Long press | Press 2000ms, release | `doButton1LongPress()` called |
| Debounce | Rapid press/release <50ms | No callback |
| Boundary (300ms) | Press exactly 300ms | Short press |
| Boundary (301ms) | Press exactly 301ms | Medium press |
| Boundary (1000ms) | Press exactly 1000ms | Medium press |
| Boundary (1001ms) | Press exactly 1001ms | Long press |
| Independent buttons | Press BTN1 & BTN2 simultaneously | Both callbacks fire |

---

## 13. Implementation Phases

### Phase 1: Core Library (Priority)
- [ ] `PushButtonConfig.h` - Timing constants
- [ ] `PushButton.h` - API header
- [ ] `PushButton.cpp` - State machine implementation
- [ ] 9 callback stubs

### Phase 2: Example & Docs
- [ ] `BasicUsage.ino` - Working example sketch
- [ ] `Integration_Guide.md` - How to wire into existing projects

### Phase 3: Testing
- [ ] `mock_arduino.h` - Arduino function mocks
- [ ] `test_state_machine.cpp` - Unit tests
- [ ] CI compilation check (optional)

### Phase 4: Confirmation Dialog
- [ ] `confirmDestructiveAction()` skeleton
- [ ] TFT placeholders (user fills in)

---

## 14. Open Questions for Hardware Testing

1. **Actual pin numbers** for the 3 buttons on ESP32-S3 Reverse TFT Feather?
2. **Active LOW or HIGH?** (assuming LOW based on typical designs)
3. **Internal pull-ups sufficient?** Or external resistors needed?
4. **Debounce tuning**: Is 50ms too aggressive or too loose?
5. **Timing feel**: Do 300ms/1000ms thresholds feel natural?

---

## 15. Summary

| Requirement | Design Approach |
|-------------|-----------------|
| 3 press types | Duration classification with clean boundaries |
| Configurable timing | `constexpr` constants in separate header |
| ISR + loop architecture | Minimal ISR work, heavy lifting in `handleButtonInterrupts()` |
| Debounce | Per-button state machine, no `delay()` |
| 9 callbacks | Function pointer table for clean dispatch |
| No multi-button combos | Independent state machines per button |
| Confirmation helper | Blocking function with TFT placeholders |
| Reusable package | Clean `.h/.cpp` pair, drop-in example |

**Verdict: Fully implementable without hardware. Ready to proceed with Phase 1.**

---

*Design document v1.0 - Ready for implementation*
