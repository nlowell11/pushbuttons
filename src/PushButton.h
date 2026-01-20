/**
 * @file PushButton.h
 * @brief Public API header for the PushButton library.
 *
 * This library provides debounced push button handling with three press-type
 * classifications (short, medium, long) for the Adafruit ESP32-S3 Reverse TFT
 * Feather's 3 onboard buttons.
 *
 * Architecture:
 *   - GPIO ISRs capture press/release timestamps with minimal work
 *   - handleButtonInterrupts() processes events in loop() context
 *   - Per-button state machines handle debouncing and classification
 *   - 9 callback functions (3 buttons x 3 press types) dispatch user actions
 *
 * @see docs/PushButton_Library_Design.md for full architecture documentation
 *
 * @author PushButton Library Team
 * @version 1.0.0
 */

#ifndef PUSHBUTTON_H
#define PUSHBUTTON_H

// Include configuration constants and PressType enum
#include "PushButtonConfig.h"

#include <cstdint>

// ============================================================================
// C++ COMPATIBILITY GUARDS
// ============================================================================

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// BUTTON STATE MACHINE ENUMERATION
// ============================================================================

/**
 * @brief State machine states for per-button tracking.
 *
 * Each button independently transitions through these states:
 *   IDLE --> PRESSED --> RELEASED --> (classify & callback) --> IDLE
 *
 * @see Section 4 of PushButton_Library_Design.md for state diagram
 */
typedef enum {
    BUTTON_STATE_IDLE,       ///< Not pressed, awaiting press event
    BUTTON_STATE_PRESSED,    ///< Button currently held down
    BUTTON_STATE_RELEASED,   ///< Button released, awaiting classification
    BUTTON_STATE_DEBOUNCING  ///< Ignoring bounces (optional sub-state)
} ButtonState;

// ============================================================================
// PER-BUTTON CONTEXT STRUCTURE
// ============================================================================

/**
 * @brief Per-button state tracking structure.
 *
 * Each button has its own ButtonContext to enable independent state machines.
 * Fields marked volatile are accessed from both ISR and loop() contexts.
 *
 * Memory layout optimized for cache efficiency on ESP32.
 */
typedef struct {
    volatile ButtonState state;          ///< Current state machine state
    volatile uint32_t pressStartTime;    ///< Timestamp when button was pressed (ms)
    volatile uint32_t releaseTime;       ///< Timestamp when button was released (ms)
    volatile uint8_t eventPending;       ///< Flag: event ready for processing (bool)
    uint32_t lastDebounceTime;           ///< Last debounce check timestamp (ms)
    uint8_t pin;                         ///< GPIO pin number for this button
} ButtonContext;

// ============================================================================
// LIBRARY INITIALIZATION
// ============================================================================

/**
 * @brief Initialize the PushButton library with specified GPIO pins.
 *
 * This function:
 *   - Configures each pin as INPUT_PULLUP
 *   - Attaches interrupt handlers for CHANGE events
 *   - Initializes per-button state machines to IDLE
 *
 * @param pin1 GPIO pin for Button 1
 * @param pin2 GPIO pin for Button 2
 * @param pin3 GPIO pin for Button 3
 *
 * @note Must be called once in setup() before using the library.
 * @note Pins are assumed to be active-LOW (pressed = LOW, released = HIGH).
 *
 * @code
 * void setup() {
 *     PushButton_init(BUTTON1_PIN, BUTTON2_PIN, BUTTON3_PIN);
 * }
 * @endcode
 */
void PushButton_init(uint8_t pin1, uint8_t pin2, uint8_t pin3);

// ============================================================================
// LOOP HANDLER
// ============================================================================

/**
 * @brief Process pending button events and dispatch callbacks.
 *
 * This function must be called frequently from loop() to:
 *   - Check debounce timing on pending events
 *   - Classify press durations (short/medium/long)
 *   - Dispatch appropriate callback functions
 *   - Reset state machines for next press cycle
 *
 * @note This is where the "heavy lifting" happens - ISRs only set flags.
 * @note Call this as often as possible for responsive button handling.
 *       Typical recommendation: at least once per loop() iteration.
 *
 * @code
 * void loop() {
 *     handleButtonInterrupts();  // Process buttons
 *     // ... other loop code ...
 * }
 * @endcode
 */
void handleButtonInterrupts(void);

// ============================================================================
// CALLBACK FUNCTION DECLARATIONS
// ============================================================================

/**
 * @defgroup Button1Callbacks Button 1 Callback Functions
 * @brief User-implementable callbacks for Button 1 press events.
 *
 * These functions are declared with weak linkage, allowing users to
 * override them with their own implementations. Default implementations
 * are empty (no-op).
 *
 * @{
 */

/**
 * @brief Called when Button 1 receives a SHORT press (0-300ms).
 * @note Implement this function to handle Button 1 short presses.
 */
void doButton1ShortPress(void) __attribute__((weak));

/**
 * @brief Called when Button 1 receives a MEDIUM press (301-1000ms).
 * @note Implement this function to handle Button 1 medium presses.
 */
void doButton1MediumPress(void) __attribute__((weak));

/**
 * @brief Called when Button 1 receives a LONG press (>1000ms).
 * @note Implement this function to handle Button 1 long presses.
 */
void doButton1LongPress(void) __attribute__((weak));

/** @} */ // end of Button1Callbacks

/**
 * @defgroup Button2Callbacks Button 2 Callback Functions
 * @brief User-implementable callbacks for Button 2 press events.
 * @{
 */

/**
 * @brief Called when Button 2 receives a SHORT press (0-300ms).
 * @note Implement this function to handle Button 2 short presses.
 */
void doButton2ShortPress(void) __attribute__((weak));

/**
 * @brief Called when Button 2 receives a MEDIUM press (301-1000ms).
 * @note Implement this function to handle Button 2 medium presses.
 */
void doButton2MediumPress(void) __attribute__((weak));

/**
 * @brief Called when Button 2 receives a LONG press (>1000ms).
 * @note Implement this function to handle Button 2 long presses.
 */
void doButton2LongPress(void) __attribute__((weak));

/** @} */ // end of Button2Callbacks

/**
 * @defgroup Button3Callbacks Button 3 Callback Functions
 * @brief User-implementable callbacks for Button 3 press events.
 * @{
 */

/**
 * @brief Called when Button 3 receives a SHORT press (0-300ms).
 * @note Implement this function to handle Button 3 short presses.
 */
void doButton3ShortPress(void) __attribute__((weak));

/**
 * @brief Called when Button 3 receives a MEDIUM press (301-1000ms).
 * @note Implement this function to handle Button 3 medium presses.
 */
void doButton3MediumPress(void) __attribute__((weak));

/**
 * @brief Called when Button 3 receives a LONG press (>1000ms).
 * @note Implement this function to handle Button 3 long presses.
 */
void doButton3LongPress(void) __attribute__((weak));

/** @} */ // end of Button3Callbacks

// ============================================================================
// CALLBACK FUNCTION POINTER TYPE
// ============================================================================

/**
 * @brief Function pointer type for button callbacks.
 *
 * Used internally for the callback dispatch table. All callbacks have
 * the signature: void function(void)
 */
typedef void (*ButtonCallback)(void);

// ============================================================================
// DESTRUCTIVE ACTION CONFIRMATION (OPTIONAL FEATURE)
// ============================================================================

/**
 * @brief Display a confirmation dialog for destructive actions.
 *
 * Shows a TFT dialog prompting the user to confirm or cancel a destructive
 * action (e.g., "Clear WiFi credentials?", "Factory reset?").
 *
 * @param title Short title text for the dialog (e.g., "Clear WiFi?")
 * @param prompt Instruction text (e.g., "BTN1: Confirm, BTN2: Cancel")
 * @param timeoutMs Auto-cancel timeout in milliseconds (default: 10000)
 *
 * @return true if user confirmed (Button 1 short press)
 * @return false if user cancelled (Button 2 any press) or timeout
 *
 * @note This function blocks until user input or timeout.
 * @note TFT drawing functions must be implemented by the user.
 *
 * @code
 * if (confirmDestructiveAction("Factory Reset?",
 *                              "BTN1=Yes, BTN2=No",
 *                              15000)) {
 *     performFactoryReset();
 * }
 * @endcode
 */
uint8_t confirmDestructiveAction(const char* title,
                                  const char* prompt,
                                  uint32_t timeoutMs);

/**
 * @brief Convenience overload with default timeout.
 *
 * Uses CONFIRM_DIALOG_TIMEOUT_MS (10 seconds) as the timeout value.
 *
 * @param title Short title text for the dialog
 * @param prompt Instruction text
 *
 * @return true if confirmed, false if cancelled or timeout
 */
uint8_t confirmDestructiveActionDefault(const char* title, const char* prompt);

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

/**
 * @brief Get read-only access to a button's current state context.
 *
 * Useful for debugging or advanced state inspection.
 *
 * @param buttonIndex Button index (0, 1, or 2)
 * @return Pointer to ButtonContext, or NULL if index out of range
 */
const ButtonContext* PushButton_getContext(uint8_t buttonIndex);

/**
 * @brief Reset a specific button's state machine to IDLE.
 *
 * Can be used to recover from stuck states or cancel pending events.
 *
 * @param buttonIndex Button index (0, 1, or 2)
 */
void PushButton_resetButton(uint8_t buttonIndex);

/**
 * @brief Reset all buttons to IDLE state.
 *
 * Equivalent to calling PushButton_resetButton for each button.
 */
void PushButton_resetAll(void);

// ============================================================================
// VERSION INFORMATION
// ============================================================================

/**
 * @brief Library version major number.
 */
#define PUSHBUTTON_VERSION_MAJOR 1

/**
 * @brief Library version minor number.
 */
#define PUSHBUTTON_VERSION_MINOR 0

/**
 * @brief Library version patch number.
 */
#define PUSHBUTTON_VERSION_PATCH 0

/**
 * @brief Full library version string.
 */
#define PUSHBUTTON_VERSION_STRING "1.0.0"

// ============================================================================
// INTERNAL CONSTANTS (EXPOSED FOR TESTING)
// ============================================================================

/**
 * @brief Number of buttons managed by this library.
 *
 * Exported from PushButtonConfig.h for convenience.
 * Value: 3 (for the Adafruit ESP32-S3 Reverse TFT Feather)
 */
#define PUSHBUTTON_NUM_BUTTONS 3

#ifdef __cplusplus
} // extern "C"
#endif

#endif // PUSHBUTTON_H
