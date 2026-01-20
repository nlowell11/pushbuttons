/**
 * @file mock_arduino.h
 * @brief Arduino function mocks for desktop unit testing
 *
 * This header provides mock implementations of Arduino functions to enable
 * unit testing of the PushButton library on desktop systems (g++/clang)
 * without actual Arduino hardware.
 *
 * Based on Section 12 (Testing Strategy) of PushButton_Library_Design.md
 *
 * Usage:
 *   #include "mock_arduino.h"
 *
 *   // In your test:
 *   mock_reset();                    // Reset all state
 *   mock_press(0);                   // Simulate button press on pin 0
 *   advance_millis(500);             // Advance time by 500ms
 *   mock_release(0);                 // Simulate button release
 */

#ifndef MOCK_ARDUINO_H
#define MOCK_ARDUINO_H

#include <cstdint>
#include <vector>
#include <string>
#include <sstream>
#include <functional>

// ============================================================================
// Arduino Constants
// ============================================================================

#ifndef HIGH
#define HIGH 1
#endif

#ifndef LOW
#define LOW 0
#endif

#ifndef INPUT
#define INPUT 0x0
#endif

#ifndef OUTPUT
#define OUTPUT 0x1
#endif

#ifndef INPUT_PULLUP
#define INPUT_PULLUP 0x2
#endif

#ifndef CHANGE
#define CHANGE 1
#endif

#ifndef RISING
#define RISING 2
#endif

#ifndef FALLING
#define FALLING 3
#endif

// ESP32-specific: IRAM_ATTR marks functions to be placed in RAM
// On desktop builds, this is a no-op
#ifndef IRAM_ATTR
#define IRAM_ATTR
#endif

// ============================================================================
// millis() Mock
// ============================================================================

namespace mock_arduino_internal {
    static uint32_t mock_millis_value = 0;
}

/**
 * @brief Get the current simulated time in milliseconds
 * @return Current mock millis value
 */
inline uint32_t millis() {
    return mock_arduino_internal::mock_millis_value;
}

/**
 * @brief Advance the simulated time by the specified amount
 * @param ms Milliseconds to advance
 */
inline void advance_millis(uint32_t ms) {
    mock_arduino_internal::mock_millis_value += ms;
}

/**
 * @brief Set the simulated time to a specific value
 * @param ms The value to set millis() to
 */
inline void set_millis(uint32_t ms) {
    mock_arduino_internal::mock_millis_value = ms;
}

/**
 * @brief Reset simulated time to 0
 */
inline void reset_millis() {
    mock_arduino_internal::mock_millis_value = 0;
}

// ============================================================================
// digitalRead() / digitalWrite() Mock
// ============================================================================

namespace mock_arduino_internal {
    // Support up to 40 pins (typical for ESP32)
    static constexpr int MAX_PINS = 40;
    static int mock_pin_states[MAX_PINS];
    static int mock_pin_modes[MAX_PINS];

    // Initialize all pins to HIGH (unpressed state for INPUT_PULLUP)
    inline void init_pin_states() {
        for (int i = 0; i < MAX_PINS; i++) {
            mock_pin_states[i] = HIGH;
            mock_pin_modes[i] = INPUT;
        }
    }

    // Static initializer to set default states
    static struct PinStateInitializer {
        PinStateInitializer() { init_pin_states(); }
    } pin_state_initializer;
}

/**
 * @brief Read the state of a digital pin
 * @param pin The pin number to read
 * @return HIGH or LOW
 */
inline int digitalRead(int pin) {
    if (pin >= 0 && pin < mock_arduino_internal::MAX_PINS) {
        return mock_arduino_internal::mock_pin_states[pin];
    }
    return HIGH;  // Default to HIGH for out-of-range pins
}

/**
 * @brief Write to a digital pin (no-op in most button testing scenarios)
 * @param pin The pin number
 * @param value HIGH or LOW
 */
inline void digitalWrite(int pin, int value) {
    if (pin >= 0 && pin < mock_arduino_internal::MAX_PINS) {
        mock_arduino_internal::mock_pin_states[pin] = value;
    }
}

/**
 * @brief Simulate a button press (set pin to LOW - active low buttons)
 * @param pin The pin number to press
 */
inline void mock_press(int pin) {
    if (pin >= 0 && pin < mock_arduino_internal::MAX_PINS) {
        mock_arduino_internal::mock_pin_states[pin] = LOW;
    }
}

/**
 * @brief Simulate a button release (set pin to HIGH)
 * @param pin The pin number to release
 */
inline void mock_release(int pin) {
    if (pin >= 0 && pin < mock_arduino_internal::MAX_PINS) {
        mock_arduino_internal::mock_pin_states[pin] = HIGH;
    }
}

/**
 * @brief Set pin state directly
 * @param pin The pin number
 * @param state HIGH or LOW
 */
inline void mock_set_pin(int pin, int state) {
    if (pin >= 0 && pin < mock_arduino_internal::MAX_PINS) {
        mock_arduino_internal::mock_pin_states[pin] = state;
    }
}

/**
 * @brief Reset all pin states to HIGH (released)
 */
inline void reset_pin_states() {
    mock_arduino_internal::init_pin_states();
}

// ============================================================================
// pinMode() Mock
// ============================================================================

/**
 * @brief Configure pin mode (tracked but otherwise no-op)
 * @param pin The pin number
 * @param mode INPUT, OUTPUT, or INPUT_PULLUP
 */
inline void pinMode(int pin, int mode) {
    if (pin >= 0 && pin < mock_arduino_internal::MAX_PINS) {
        mock_arduino_internal::mock_pin_modes[pin] = mode;
    }
}

/**
 * @brief Get the mode of a pin (for test verification)
 * @param pin The pin number
 * @return The mode (INPUT, OUTPUT, INPUT_PULLUP)
 */
inline int mock_get_pin_mode(int pin) {
    if (pin >= 0 && pin < mock_arduino_internal::MAX_PINS) {
        return mock_arduino_internal::mock_pin_modes[pin];
    }
    return INPUT;
}

// ============================================================================
// Interrupt Mock (attachInterrupt)
// ============================================================================

namespace mock_arduino_internal {
    // Store registered ISRs for testing
    struct IsrEntry {
        int pin;
        void (*isr)(void);
        void (*isr_with_arg)(void*);
        void* arg;
        int mode;
        bool has_arg;
        bool registered;
    };

    static IsrEntry registered_isrs[MAX_PINS];

    inline void init_isrs() {
        for (int i = 0; i < MAX_PINS; i++) {
            registered_isrs[i] = {0, nullptr, nullptr, nullptr, 0, false, false};
        }
    }

    static struct IsrInitializer {
        IsrInitializer() { init_isrs(); }
    } isr_initializer;
}

/**
 * @brief Attach an interrupt handler to a pin
 * @param interruptNum The interrupt number (often same as pin on ESP32)
 * @param isr The interrupt service routine
 * @param mode CHANGE, RISING, or FALLING
 */
inline void attachInterrupt(int interruptNum, void (*isr)(void), int mode) {
    if (interruptNum >= 0 && interruptNum < mock_arduino_internal::MAX_PINS) {
        mock_arduino_internal::registered_isrs[interruptNum].pin = interruptNum;
        mock_arduino_internal::registered_isrs[interruptNum].isr = isr;
        mock_arduino_internal::registered_isrs[interruptNum].mode = mode;
        mock_arduino_internal::registered_isrs[interruptNum].has_arg = false;
        mock_arduino_internal::registered_isrs[interruptNum].registered = true;
    }
}

/**
 * @brief Attach an interrupt handler with argument (ESP32 style)
 * @param pin The pin number
 * @param isr The interrupt service routine
 * @param arg Argument to pass to ISR
 * @param mode CHANGE, RISING, or FALLING
 */
inline void attachInterruptArg(int pin, void (*isr)(void*), void* arg, int mode) {
    if (pin >= 0 && pin < mock_arduino_internal::MAX_PINS) {
        mock_arduino_internal::registered_isrs[pin].pin = pin;
        mock_arduino_internal::registered_isrs[pin].isr_with_arg = isr;
        mock_arduino_internal::registered_isrs[pin].arg = arg;
        mock_arduino_internal::registered_isrs[pin].mode = mode;
        mock_arduino_internal::registered_isrs[pin].has_arg = true;
        mock_arduino_internal::registered_isrs[pin].registered = true;
    }
}

/**
 * @brief Detach interrupt from a pin
 * @param interruptNum The interrupt number
 */
inline void detachInterrupt(int interruptNum) {
    if (interruptNum >= 0 && interruptNum < mock_arduino_internal::MAX_PINS) {
        mock_arduino_internal::registered_isrs[interruptNum].registered = false;
    }
}

/**
 * @brief Convert pin to interrupt number (identity on ESP32)
 * @param pin The pin number
 * @return The interrupt number
 */
inline int digitalPinToInterrupt(int pin) {
    return pin;
}

/**
 * @brief Trigger the registered ISR for a pin (for testing)
 * @param pin The pin number
 * @return true if ISR was triggered, false if none registered
 */
inline bool mock_trigger_isr(int pin) {
    if (pin >= 0 && pin < mock_arduino_internal::MAX_PINS) {
        auto& entry = mock_arduino_internal::registered_isrs[pin];
        if (entry.registered) {
            if (entry.has_arg && entry.isr_with_arg) {
                entry.isr_with_arg(entry.arg);
                return true;
            } else if (entry.isr) {
                entry.isr();
                return true;
            }
        }
    }
    return false;
}

/**
 * @brief Check if an ISR is registered for a pin
 * @param pin The pin number
 * @return true if ISR registered
 */
inline bool mock_isr_registered(int pin) {
    if (pin >= 0 && pin < mock_arduino_internal::MAX_PINS) {
        return mock_arduino_internal::registered_isrs[pin].registered;
    }
    return false;
}

/**
 * @brief Reset all registered ISRs
 */
inline void reset_isrs() {
    mock_arduino_internal::init_isrs();
}

// ============================================================================
// Serial Mock
// ============================================================================

namespace mock_arduino_internal {
    static std::ostringstream serial_output;
    static bool serial_initialized = false;
    static unsigned long serial_baud = 0;
}

class MockSerial {
public:
    void begin(unsigned long baud) {
        mock_arduino_internal::serial_baud = baud;
        mock_arduino_internal::serial_initialized = true;
        mock_arduino_internal::serial_output.str("");
        mock_arduino_internal::serial_output.clear();
    }

    void end() {
        mock_arduino_internal::serial_initialized = false;
    }

    // Print functions
    template<typename T>
    void print(const T& value) {
        mock_arduino_internal::serial_output << value;
    }

    void print(const char* str) {
        mock_arduino_internal::serial_output << str;
    }

    template<typename T>
    void println(const T& value) {
        mock_arduino_internal::serial_output << value << '\n';
    }

    void println(const char* str) {
        mock_arduino_internal::serial_output << str << '\n';
    }

    void println() {
        mock_arduino_internal::serial_output << '\n';
    }

    // Operator << for chaining
    template<typename T>
    MockSerial& operator<<(const T& value) {
        mock_arduino_internal::serial_output << value;
        return *this;
    }

    // Available for read (always 0 in mock)
    int available() {
        return 0;
    }

    // Read (always -1 / no data in mock)
    int read() {
        return -1;
    }

    // Flush (no-op)
    void flush() {}

    // Check if initialized
    explicit operator bool() const {
        return mock_arduino_internal::serial_initialized;
    }
};

// Global Serial object
static MockSerial Serial;

/**
 * @brief Get captured Serial output
 * @return String containing all Serial output since last reset
 */
inline std::string mock_get_serial_output() {
    return mock_arduino_internal::serial_output.str();
}

/**
 * @brief Clear captured Serial output
 */
inline void mock_clear_serial() {
    mock_arduino_internal::serial_output.str("");
    mock_arduino_internal::serial_output.clear();
}

/**
 * @brief Check if Serial.begin() was called
 * @return true if initialized
 */
inline bool mock_serial_initialized() {
    return mock_arduino_internal::serial_initialized;
}

/**
 * @brief Get the baud rate passed to Serial.begin()
 * @return The baud rate
 */
inline unsigned long mock_serial_baud() {
    return mock_arduino_internal::serial_baud;
}

/**
 * @brief Reset Serial state
 */
inline void reset_serial() {
    mock_arduino_internal::serial_output.str("");
    mock_arduino_internal::serial_output.clear();
    mock_arduino_internal::serial_initialized = false;
    mock_arduino_internal::serial_baud = 0;
}

// ============================================================================
// yield() Mock (ESP32 background task yield)
// ============================================================================

/**
 * @brief Yield to other tasks (no-op on desktop)
 */
inline void yield() {
    // No-op on desktop
}

// ============================================================================
// delay() / delayMicroseconds() Mock
// ============================================================================

/**
 * @brief Delay for specified milliseconds (advances mock time)
 * @param ms Milliseconds to delay
 */
inline void delay(unsigned long ms) {
    advance_millis(ms);
}

/**
 * @brief Delay for specified microseconds (advances mock time)
 * @param us Microseconds to delay
 */
inline void delayMicroseconds(unsigned int us) {
    // Convert to ms and advance (rounds up)
    advance_millis((us + 999) / 1000);
}

// ============================================================================
// Master Reset
// ============================================================================

/**
 * @brief Reset all mock state to initial values
 *
 * Call this at the start of each test to ensure clean state:
 *   - millis() reset to 0
 *   - All pins set to HIGH (released)
 *   - All pin modes set to INPUT
 *   - All ISRs detached
 *   - Serial output cleared
 */
inline void mock_reset() {
    reset_millis();
    reset_pin_states();
    reset_isrs();
    reset_serial();
}

// ============================================================================
// Test Helper: Simulate Button Press Sequence
// ============================================================================

/**
 * @brief Simulate a complete button press and release sequence
 * @param pin The pin to simulate
 * @param press_duration_ms How long the button is held
 *
 * This helper:
 * 1. Presses the button (sets pin LOW)
 * 2. Triggers the ISR if registered
 * 3. Advances time by press_duration_ms
 * 4. Releases the button (sets pin HIGH)
 * 5. Triggers the ISR again
 */
inline void mock_button_press_sequence(int pin, uint32_t press_duration_ms) {
    mock_press(pin);
    mock_trigger_isr(pin);
    advance_millis(press_duration_ms);
    mock_release(pin);
    mock_trigger_isr(pin);
}

#endif // MOCK_ARDUINO_H
