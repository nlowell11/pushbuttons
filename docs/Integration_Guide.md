# PushButton Library Integration Guide

A practical guide to integrating the PushButton library into your ESP32-S3 projects.

**Library Version:** 1.0.0
**Target Hardware:** Adafruit ESP32-S3 Reverse TFT Feather
**Source Design:** [PushButton_Library_Design.md](./PushButton_Library_Design.md)

---

## Table of Contents

1. [Quick Start](#1-quick-start)
2. [Installation](#2-installation)
3. [Pin Configuration](#3-pin-configuration)
4. [API Reference](#4-api-reference)
5. [Timing Configuration](#5-timing-configuration)
6. [Code Examples](#6-code-examples)
7. [Troubleshooting](#7-troubleshooting)
8. [Hardware Notes](#8-hardware-notes)

---

## 1. Quick Start

Get up and running in 3 steps:

### Step 1: Copy Library Files

Copy these files to your project's `src/` folder:
- `PushButton.h`
- `PushButton.cpp`
- `PushButtonConfig.h`

### Step 2: Minimal Sketch

```cpp
#include "PushButton.h"

// Define your button GPIO pins (see Section 3 for finding these)
#define BTN1_PIN  0
#define BTN2_PIN  1
#define BTN3_PIN  2

void setup() {
    Serial.begin(115200);
    PushButton_init(BTN1_PIN, BTN2_PIN, BTN3_PIN);
}

void loop() {
    handleButtonInterrupts();  // MUST call frequently!
}

// Implement callbacks for the button actions you need
void doButton1ShortPress() {
    Serial.println("Button 1 short press!");
}
```

### Step 3: Upload and Test

1. Upload to your ESP32-S3
2. Open Serial Monitor at 115200 baud
3. Press buttons to see output

That's it! The library handles debouncing, timing classification, and callback dispatch automatically.

---

## 2. Installation

### Arduino IDE

1. **Manual Installation:**
   - Download or copy the library files:
     - `src/PushButton.h`
     - `src/PushButton.cpp`
     - `src/PushButtonConfig.h`
   - Place them in your sketch folder alongside your `.ino` file
   - Or place them in a subfolder and adjust include paths

2. **As Arduino Library:**
   - Create folder: `Documents/Arduino/libraries/PushButton/`
   - Copy `src/` contents into it
   - Restart Arduino IDE
   - Include with: `#include <PushButton.h>`

### PlatformIO

1. **Local Library:**
   Add to `platformio.ini`:
   ```ini
   lib_deps =
       file://lib/PushButton
   ```
   Then copy files to `lib/PushButton/src/`

2. **Direct Include:**
   Simply copy files to your `src/` folder alongside `main.cpp`

### File Structure

After installation, your project should look like:
```
your_project/
  |- src/
  |    |- main.cpp          (or YourSketch.ino)
  |    |- PushButton.h
  |    |- PushButton.cpp
  |    |- PushButtonConfig.h
  |- platformio.ini         (PlatformIO only)
```

---

## 3. Pin Configuration

### Understanding Pin Placeholders

The example code uses placeholder pin numbers that **must be replaced** with actual GPIO numbers for your specific board:

```cpp
// PLACEHOLDERS - Replace with actual pins!
#define BUTTON1_PIN  0
#define BUTTON2_PIN  1
#define BUTTON3_PIN  2
```

### Finding Your Pin Numbers

**For Adafruit ESP32-S3 Reverse TFT Feather:**

1. **Check the official documentation:**
   - Visit: https://learn.adafruit.com/adafruit-esp32-s3-reverse-tft-feather
   - Look for the pinout diagram
   - Find the button labels (often "D0", "D1", "D2" or "BTN0", "BTN1", "BTN2")

2. **Check the schematic:**
   - Download from Adafruit's product page
   - Search for "button" or "switch" components
   - Note the GPIO numbers they connect to

3. **Common ESP32-S3 button pins:**
   - GPIO0: Often the BOOT button
   - The Reverse TFT Feather has buttons near the TFT display
   - Exact pins vary by board revision

### Pin Configuration Example

Once you've identified your pins:

```cpp
// Example: Adafruit ESP32-S3 Reverse TFT Feather
// These are EXAMPLES - verify with YOUR board's schematic!
#define BUTTON1_PIN  0   // Boot button
#define BUTTON2_PIN  6   // User button A (verify!)
#define BUTTON3_PIN  5   // User button B (verify!)
```

### Wiring Assumptions

The library assumes:
- **Active-LOW configuration**: Button pressed = GPIO reads LOW
- **Internal pull-ups**: Library enables INPUT_PULLUP mode
- **No external resistors needed**: Built-in pull-ups are sufficient for most buttons

If your buttons are wired differently (active-HIGH), you'll need to modify the ISR logic in `PushButton.cpp`.

---

## 4. API Reference

### PushButton_init()

```cpp
void PushButton_init(uint8_t pin1, uint8_t pin2, uint8_t pin3);
```

**Purpose:** Initialize the library with your button GPIO pins.

**Parameters:**
| Parameter | Type | Description |
|-----------|------|-------------|
| `pin1` | uint8_t | GPIO pin number for Button 1 |
| `pin2` | uint8_t | GPIO pin number for Button 2 |
| `pin3` | uint8_t | GPIO pin number for Button 3 |

**Behavior:**
- Configures each pin as INPUT_PULLUP
- Attaches interrupt handlers for CHANGE events (both press and release)
- Initializes internal state machines to IDLE

**Must be called:** Once in `setup()` before using any other library functions.

**Example:**
```cpp
void setup() {
    Serial.begin(115200);
    PushButton_init(0, 6, 5);  // Initialize with GPIO 0, 6, 5
    Serial.println("Buttons ready!");
}
```

---

### handleButtonInterrupts()

```cpp
void handleButtonInterrupts(void);
```

**Purpose:** Process pending button events and dispatch callbacks.

**Parameters:** None

**Behavior:**
- Checks each button for pending events (set by ISR)
- Applies debounce timing (waits for stable release)
- Calculates press duration
- Classifies as SHORT, MEDIUM, or LONG
- Calls the appropriate callback function
- Resets state machine for next press

**Must be called:** Frequently in `loop()` - as often as possible!

**Example:**
```cpp
void loop() {
    handleButtonInterrupts();  // Process buttons

    // Your other code here - keep it non-blocking!
}
```

**Important:** Avoid long `delay()` calls in your loop, as they prevent button processing.

---

### Callback Functions

The library uses 9 callback functions - 3 buttons x 3 press types:

| Button | Short Press | Medium Press | Long Press |
|--------|-------------|--------------|------------|
| 1 | `doButton1ShortPress()` | `doButton1MediumPress()` | `doButton1LongPress()` |
| 2 | `doButton2ShortPress()` | `doButton2MediumPress()` | `doButton2LongPress()` |
| 3 | `doButton3ShortPress()` | `doButton3MediumPress()` | `doButton3LongPress()` |

**Naming Convention:**
```
do + Button + [1|2|3] + [Short|Medium|Long] + Press
```

**Function Signature:**
```cpp
void doButtonXYPress(void);
```
- No parameters
- No return value
- Implement the ones you need

**Weak Linkage:**
All callbacks have default empty implementations using `__attribute__((weak))`. You only need to implement the callbacks you actually use - the others silently do nothing.

**Implementation Example:**
```cpp
// Just implement what you need - others are automatically empty
void doButton1ShortPress() {
    Serial.println("Quick tap!");
}

void doButton1LongPress() {
    Serial.println("Long hold detected - showing menu");
    // Your code here
}
```

---

### Utility Functions

**Get Button Context (for debugging):**
```cpp
const ButtonContext* PushButton_getContext(uint8_t buttonIndex);
```
Returns a pointer to the internal state for button 0, 1, or 2. Useful for debugging.

**Reset Single Button:**
```cpp
void PushButton_resetButton(uint8_t buttonIndex);
```
Resets a stuck button's state machine to IDLE.

**Reset All Buttons:**
```cpp
void PushButton_resetAll(void);
```
Resets all three buttons to IDLE state.

---

### Destructive Action Confirmation

```cpp
uint8_t confirmDestructiveAction(const char* title,
                                  const char* prompt,
                                  uint32_t timeoutMs);

uint8_t confirmDestructiveActionDefault(const char* title,
                                         const char* prompt);
```

**Purpose:** Display a confirmation dialog for dangerous operations (factory reset, clear data, etc.)

**Parameters:**
| Parameter | Type | Description |
|-----------|------|-------------|
| `title` | const char* | Dialog title (e.g., "Clear WiFi?") |
| `prompt` | const char* | Instructions (e.g., "BTN1=Yes, BTN2=No") |
| `timeoutMs` | uint32_t | Auto-cancel timeout (2000-60000ms) |

**Returns:**
- `1` if confirmed (Button 1 short press)
- `0` if cancelled (Button 2 any press) or timeout

**Note:** This is a skeleton implementation. TFT display integration must be added by the user.

**Example:**
```cpp
void doButton1LongPress() {
    if (confirmDestructiveAction("Factory Reset?",
                                  "BTN1=Confirm, BTN2=Cancel",
                                  15000)) {
        // User confirmed - perform reset
        performFactoryReset();
    }
}
```

---

## 5. Timing Configuration

### Default Timing Values

Located in `PushButtonConfig.h`:

```cpp
// Debounce window
constexpr uint32_t DEBOUNCE_MS = 50;           // 50ms debounce

// Press classification thresholds
constexpr uint32_t SHORT_PRESS_MAX_MS = 300;   // 0-300ms = SHORT
constexpr uint32_t MEDIUM_PRESS_MAX_MS = 1000; // 301-1000ms = MEDIUM
constexpr uint32_t LONG_PRESS_MIN_MS = 1001;   // >1000ms = LONG
```

### Classification Ranges

| Press Type | Duration Range | Typical Use |
|------------|----------------|-------------|
| SHORT | 0ms - 300ms | Quick taps, toggles, navigation |
| MEDIUM | 301ms - 1000ms | Secondary actions, edit modes |
| LONG | >1000ms | Destructive actions, special modes |

### Modifying Thresholds

Edit `PushButtonConfig.h` to customize timing:

```cpp
// Example: More responsive short press, longer threshold for long press
constexpr uint32_t SHORT_PRESS_MAX_MS = 200;   // Faster short press
constexpr uint32_t MEDIUM_PRESS_MAX_MS = 1500; // Extended medium range
```

### Tuning Guidelines

**Debounce (DEBOUNCE_MS):**
- Increase (60-100ms) if you see phantom double-presses
- Decrease (20-30ms) if buttons feel sluggish
- Most quality switches: 20-50ms is fine

**Short Press Threshold:**
- Lower (200-250ms): More responsive, but may misclassify deliberate presses
- Higher (350-400ms): More forgiving for quick taps

**Medium Press Threshold:**
- 800-1000ms feels natural for most users
- Below 700ms may feel rushed
- Above 1200ms may feel sluggish

**Hardware Testing Required:**
The default values are educated guesses. Real hardware testing is essential for tuning the "feel" to your specific buttons and user expectations.

---

## 6. Code Examples

### Basic Menu Navigation

```cpp
#include "PushButton.h"

int menuIndex = 0;
const int MENU_ITEMS = 5;

void setup() {
    Serial.begin(115200);
    PushButton_init(0, 6, 5);
}

void loop() {
    handleButtonInterrupts();
}

// Short press = next item
void doButton2ShortPress() {
    menuIndex = (menuIndex + 1) % MENU_ITEMS;
    Serial.print("Menu: ");
    Serial.println(menuIndex);
}

// Short press = previous item
void doButton3ShortPress() {
    menuIndex = (menuIndex - 1 + MENU_ITEMS) % MENU_ITEMS;
    Serial.print("Menu: ");
    Serial.println(menuIndex);
}

// Short press = select
void doButton1ShortPress() {
    Serial.print("Selected item: ");
    Serial.println(menuIndex);
}
```

### Toggle with Confirmation

```cpp
#include "PushButton.h"

bool featureEnabled = false;

void setup() {
    Serial.begin(115200);
    PushButton_init(0, 6, 5);
}

void loop() {
    handleButtonInterrupts();
}

// Short press = quick toggle
void doButton1ShortPress() {
    featureEnabled = !featureEnabled;
    Serial.print("Feature: ");
    Serial.println(featureEnabled ? "ON" : "OFF");
}

// Long press = reset with confirmation
void doButton1LongPress() {
    Serial.println("Requesting reset confirmation...");
    if (confirmDestructiveAction("Reset All?", "BTN1=Yes, BTN2=No", 10000)) {
        Serial.println("RESET CONFIRMED!");
        featureEnabled = false;
        // Additional reset logic here
    } else {
        Serial.println("Reset cancelled");
    }
}
```

### Multi-Speed Value Adjustment

```cpp
#include "PushButton.h"

int value = 50;
const int VALUE_MIN = 0;
const int VALUE_MAX = 100;

void setup() {
    Serial.begin(115200);
    PushButton_init(0, 6, 5);
}

void loop() {
    handleButtonInterrupts();
}

// Button 2: Increase value
void doButton2ShortPress() {
    value = min(value + 1, VALUE_MAX);   // +1
    printValue();
}

void doButton2MediumPress() {
    value = min(value + 10, VALUE_MAX);  // +10
    printValue();
}

void doButton2LongPress() {
    value = VALUE_MAX;                    // Max
    printValue();
}

// Button 3: Decrease value
void doButton3ShortPress() {
    value = max(value - 1, VALUE_MIN);   // -1
    printValue();
}

void doButton3MediumPress() {
    value = max(value - 10, VALUE_MIN);  // -10
    printValue();
}

void doButton3LongPress() {
    value = VALUE_MIN;                    // Min
    printValue();
}

void printValue() {
    Serial.print("Value: ");
    Serial.println(value);
}
```

### Non-Blocking Application Loop

```cpp
#include "PushButton.h"

uint32_t lastDisplayUpdate = 0;
const uint32_t DISPLAY_INTERVAL = 1000;

void setup() {
    Serial.begin(115200);
    PushButton_init(0, 6, 5);
}

void loop() {
    // Always call button handler first
    handleButtonInterrupts();

    // Non-blocking periodic update
    uint32_t now = millis();
    if (now - lastDisplayUpdate >= DISPLAY_INTERVAL) {
        lastDisplayUpdate = now;
        updateDisplay();  // Your periodic task
    }

    // Other non-blocking tasks...
}

void updateDisplay() {
    // Update your TFT, sensor readings, etc.
    Serial.println("Periodic update");
}

void doButton1ShortPress() {
    Serial.println("Button works even during periodic updates!");
}
```

---

## 7. Troubleshooting

### Button Presses Not Detected

**Symptom:** No callback functions are being called.

**Solutions:**
1. **Verify handleButtonInterrupts() is called:**
   ```cpp
   void loop() {
       handleButtonInterrupts();  // Is this present?
   }
   ```

2. **Check pin numbers:** Ensure GPIO pins match your actual hardware.

3. **Verify initialization:**
   ```cpp
   void setup() {
       PushButton_init(pin1, pin2, pin3);  // Is this called?
   }
   ```

4. **Test with Serial output:**
   ```cpp
   void loop() {
       handleButtonInterrupts();
       Serial.println(digitalRead(BUTTON1_PIN));  // Debug: watch for LOW on press
       delay(100);
   }
   ```

---

### Phantom Double-Presses

**Symptom:** Single press triggers callback twice, or random presses occur.

**Solutions:**
1. **Increase debounce time:**
   In `PushButtonConfig.h`:
   ```cpp
   constexpr uint32_t DEBOUNCE_MS = 100;  // Try 100ms instead of 50ms
   ```

2. **Check for electrical noise:**
   - Add 0.1uF capacitor between button pin and GND
   - Ensure proper grounding

3. **Verify pull-up resistor:**
   - Library uses internal pull-ups, but weak buttons may need external 10K pull-up

---

### Wrong Press Type Detected

**Symptom:** Short presses register as medium, or medium as long.

**Solutions:**
1. **Adjust timing thresholds:**
   In `PushButtonConfig.h`:
   ```cpp
   // If short presses are too sensitive:
   constexpr uint32_t SHORT_PRESS_MAX_MS = 400;  // Increase from 300

   // If long press takes too long:
   constexpr uint32_t MEDIUM_PRESS_MAX_MS = 800; // Decrease from 1000
   ```

2. **Add debug output:**
   ```cpp
   void doButton1ShortPress() {
       Serial.println("SHORT");
   }
   void doButton1MediumPress() {
       Serial.println("MEDIUM - was this intentional?");
   }
   ```

---

### Callbacks Not Overriding Defaults

**Symptom:** Your callback implementations are ignored.

**Solutions:**
1. **Check function signature exactly matches:**
   ```cpp
   // CORRECT:
   void doButton1ShortPress() { }

   // WRONG (extra parameter):
   void doButton1ShortPress(int x) { }

   // WRONG (typo):
   void doButton1Shortpress() { }  // lowercase 'p'
   ```

2. **Ensure function is at global scope:**
   ```cpp
   // CORRECT: Global scope
   void doButton1ShortPress() { ... }

   // WRONG: Inside a class or namespace
   class MyClass {
       void doButton1ShortPress() { ... }  // Won't link!
   };
   ```

---

### Button Stuck in Pressed State

**Symptom:** Button appears held even when released.

**Solutions:**
1. **Reset the button state:**
   ```cpp
   PushButton_resetButton(0);  // Reset button 1 (index 0)
   // Or:
   PushButton_resetAll();      // Reset all buttons
   ```

2. **Check for ISR issues:** Noisy signals can cause state machine confusion.

---

### Compilation Errors

**"PushButton.h: No such file or directory"**
- Ensure files are in the correct location (same folder as sketch or in Arduino/libraries/)

**"undefined reference to doButtonXYPress"**
- The weak linkage should prevent this. Ensure you're using a recent compiler.

**"IRAM_ATTR not defined"**
- Add at top of PushButton.cpp:
  ```cpp
  #ifndef IRAM_ATTR
  #define IRAM_ATTR
  #endif
  ```

---

## 8. Hardware Notes

### ESP32-S3 Specific Considerations

**ISR Safety:**
- The library uses `IRAM_ATTR` to keep ISR code in RAM
- `millis()` is ISR-safe on ESP32-S3
- `digitalRead()` is ISR-safe for basic GPIO

**Internal Pull-ups:**
- ESP32-S3 has configurable internal pull-up resistors
- The library enables these via `INPUT_PULLUP`
- Typical pull-up value: ~45K ohms
- Sufficient for most tactile switches

**GPIO Interrupt Capability:**
- All ESP32-S3 GPIO pins support interrupts
- The library uses CHANGE mode (triggers on both edges)

---

### Button Hardware Characteristics

**Recommended Button Types:**
- Tactile momentary switches (e.g., 6mm x 6mm)
- Through-hole or SMD variants
- Normally-open (NO) configuration

**Typical Switch Bounce:**
- Quality tactile switches: 5-20ms
- Standard switches: 10-30ms
- Worn switches: up to 50ms

**Wiring Configuration:**
```
ESP32 GPIO ----+---- Button ---- GND
               |
              [Pull-up]
               |
              VCC (3.3V)

With INPUT_PULLUP mode, the internal pull-up connects the pin to VCC.
Pressing the button connects the pin to GND (active-LOW).
```

---

### Power Considerations

**Sleep Mode Compatibility:**
- Button interrupts can wake ESP32-S3 from light sleep
- Deep sleep wake requires specific GPIO (consult ESP32-S3 datasheet)

**Current Consumption:**
- Negligible when buttons not pressed (pull-up only)
- Momentary current during press/release transitions

---

### Testing Without Hardware

The library supports desktop unit testing via mock functions:

1. Compile with desktop compiler (g++, clang++)
2. Provide mock implementations of Arduino functions
3. See `test/mock_arduino.h` for mock framework
4. See `test/test_state_machine.cpp` for test examples

This allows logic verification without physical hardware.

---

## Further Reading

- [PushButton_Library_Design.md](./PushButton_Library_Design.md) - Complete architecture documentation
- [BasicUsage.ino](../examples/BasicUsage/BasicUsage.ino) - Full example sketch
- [Adafruit ESP32-S3 Reverse TFT Feather Guide](https://learn.adafruit.com/adafruit-esp32-s3-reverse-tft-feather)

---

*Integration Guide v1.0.0 - PushButton Library*
