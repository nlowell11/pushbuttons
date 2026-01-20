/**
 * @file PushButton.cpp
 * @brief Implementation of the PushButton library state machine and ISR logic.
 *
 * This file implements the core functionality for debounced push button handling
 * on the Adafruit ESP32-S3 Reverse TFT Feather. Key features:
 *   - Interrupt-driven press/release detection
 *   - Per-button state machines for independent tracking
 *   - Debounce filtering without blocking delays
 *   - Three-tier press classification (short/medium/long)
 *   - Weak-linked callback stubs for user implementation
 *
 * Architecture Notes:
 *   - ISR (buttonISR) does minimal work: timestamps + flag setting only
 *   - Heavy lifting happens in handleButtonInterrupts() called from loop()
 *   - Each button has independent state, enabling simultaneous presses
 *
 * @see docs/PushButton_Library_Design.md for complete design documentation
 *
 * @author PushButton Library Team
 * @version 1.0.0
 */

#include "PushButton.h"

// ============================================================================
// PLATFORM DETECTION AND INCLUDES
// ============================================================================

// Detect if we're compiling for ESP32/Arduino or desktop testing
#ifdef ARDUINO
    #include <Arduino.h>
    // ESP32-specific ISR attribute
    #ifndef IRAM_ATTR
        #define IRAM_ATTR
    #endif
#else
    // Desktop testing stubs - these will be provided by mock_arduino.h in tests
    #include <cstdint>
    #ifndef IRAM_ATTR
        #define IRAM_ATTR
    #endif
    #ifndef LOW
        #define LOW  0
    #endif
    #ifndef HIGH
        #define HIGH 1
    #endif
    #ifndef INPUT_PULLUP
        #define INPUT_PULLUP 2
    #endif
    #ifndef CHANGE
        #define CHANGE 1
    #endif
    // These functions must be provided by the test harness when not on Arduino
    extern "C" {
        uint32_t millis(void);
        int digitalRead(uint8_t pin);
        void pinMode(uint8_t pin, uint8_t mode);
        void attachInterruptArg(uint8_t pin, void (*isr)(void*), void* arg, int mode);
    }
#endif

// Using namespace for configuration constants
using namespace PushButton;

// ============================================================================
// MODULE-LEVEL STATE (STATIC)
// ============================================================================

/**
 * @brief Array of button context structures, one per button.
 *
 * This is the core state storage for the library. Each ButtonContext tracks
 * the independent state machine for one physical button.
 *
 * @note Initialized to safe defaults in PushButton_init()
 */
static ButtonContext buttons[NUM_BUTTONS];

/**
 * @brief Flag indicating whether the library has been initialized.
 *
 * Prevents double-initialization and enables defensive checks in API functions.
 */
static volatile uint8_t libraryInitialized = 0;

// ============================================================================
// DESTRUCTIVE ACTION CONFIRMATION FLAGS
// ============================================================================

/**
 * @brief Flag set when Button 1 short press detected during confirmation dialog.
 *
 * Used by confirmDestructiveAction() to detect user confirmation.
 * Set by confirmation mode callback, cleared after being checked.
 */
static volatile uint8_t button1ConfirmFlag = 0;

/**
 * @brief Flag set when Button 2 any press detected during confirmation dialog.
 *
 * Used by confirmDestructiveAction() to detect user cancellation.
 * Set by confirmation mode callback, cleared after being checked.
 */
static volatile uint8_t button2CancelFlag = 0;

/**
 * @brief Flag indicating confirmation dialog mode is active.
 *
 * When set, button callbacks will set confirm/cancel flags instead of
 * calling user callbacks.
 */
static volatile uint8_t confirmationModeActive = 0;

// ============================================================================
// FORWARD DECLARATIONS (INTERNAL FUNCTIONS)
// ============================================================================

/**
 * @brief Classify a press duration into SHORT, MEDIUM, or LONG.
 * @param durationMs Press duration in milliseconds
 * @return PressType classification
 */
static PressType classifyPress(uint32_t durationMs);

/**
 * @brief Dispatch callback for the given button and press type.
 * @param buttonIndex Index of the button (0, 1, or 2)
 * @param type The classified press type
 */
static void dispatchCallback(uint8_t buttonIndex, PressType type);

/**
 * @brief Generic ISR for all buttons - called on GPIO state change.
 * @param arg Pointer to the ButtonContext for the triggered button
 */
static void IRAM_ATTR buttonISR(void* arg);

// ============================================================================
// WEAK CALLBACK STUB IMPLEMENTATIONS
// ============================================================================
// These provide default empty implementations that users can override.
// The __attribute__((weak)) in the header allows user code to provide
// their own implementations that will be linked instead.

/**
 * @defgroup WeakCallbackStubs Default Callback Implementations
 * @brief Empty stub implementations for all 9 button callbacks.
 *
 * These weak-linked functions serve as safe defaults when the user hasn't
 * implemented their own handlers. They do nothing (no-op), preventing
 * undefined behavior if a callback is invoked before user code is ready.
 *
 * @{
 */

// Button 1 callbacks
void doButton1ShortPress(void) {
    // Default: no action
    // User should override this function to handle Button 1 short presses
}

void doButton1MediumPress(void) {
    // Default: no action
    // User should override this function to handle Button 1 medium presses
}

void doButton1LongPress(void) {
    // Default: no action
    // User should override this function to handle Button 1 long presses
}

// Button 2 callbacks
void doButton2ShortPress(void) {
    // Default: no action
    // User should override this function to handle Button 2 short presses
}

void doButton2MediumPress(void) {
    // Default: no action
    // User should override this function to handle Button 2 medium presses
}

void doButton2LongPress(void) {
    // Default: no action
    // User should override this function to handle Button 2 long presses
}

// Button 3 callbacks
void doButton3ShortPress(void) {
    // Default: no action
    // User should override this function to handle Button 3 short presses
}

void doButton3MediumPress(void) {
    // Default: no action
    // User should override this function to handle Button 3 medium presses
}

void doButton3LongPress(void) {
    // Default: no action
    // User should override this function to handle Button 3 long presses
}

/** @} */ // end of WeakCallbackStubs

// ============================================================================
// CALLBACK DISPATCH TABLE
// ============================================================================

/**
 * @brief Function pointer table for callback dispatch.
 *
 * Organized as [buttonIndex][pressTypeIndex] for O(1) lookup.
 * This table is initialized statically and points to the weak callback stubs.
 * When users provide their own implementations, those will be used instead
 * due to weak linkage resolution.
 *
 * Layout:
 *   callbacks[0][0] = doButton1ShortPress
 *   callbacks[0][1] = doButton1MediumPress
 *   callbacks[0][2] = doButton1LongPress
 *   callbacks[1][0] = doButton2ShortPress
 *   ... and so on for all 9 combinations
 */
static ButtonCallback callbacks[NUM_BUTTONS][NUM_PRESS_TYPES] = {
    // Button 1: Short, Medium, Long
    { doButton1ShortPress, doButton1MediumPress, doButton1LongPress },
    // Button 2: Short, Medium, Long
    { doButton2ShortPress, doButton2MediumPress, doButton2LongPress },
    // Button 3: Short, Medium, Long
    { doButton3ShortPress, doButton3MediumPress, doButton3LongPress }
};

// ============================================================================
// ISR IMPLEMENTATION
// ============================================================================

/**
 * @brief Interrupt Service Routine for button GPIO changes.
 *
 * This ISR is called on any edge (rising or falling) for a configured button.
 * It performs MINIMAL work to remain fast and ISR-safe:
 *   - Reads the current pin state
 *   - Records timestamps on press (falling edge) and release (rising edge)
 *   - Sets the eventPending flag for loop() processing
 *   - Transitions state machine states
 *
 * ISR Safety Rules Followed:
 *   - IRAM_ATTR ensures code stays in RAM (no flash cache misses)
 *   - Only millis() and digitalRead() calls (known ISR-safe on ESP32)
 *   - No Serial, TFT, heap allocation, or blocking operations
 *   - All shared state is marked volatile
 *
 * @param arg Pointer to the ButtonContext for this button
 *
 * @note millis() is ISR-safe on ESP32 as it reads from hardware timer.
 * @note Active-LOW logic: pressed = LOW, released = HIGH
 */
static void IRAM_ATTR buttonISR(void* arg) {
    // Cast the argument to our button context
    ButtonContext* ctx = static_cast<ButtonContext*>(arg);

    // Get current time - millis() is safe to call from ISR on ESP32
    uint32_t now = millis();

    // Read current pin state (active LOW: pressed = LOW, released = HIGH)
    uint8_t pinState = digitalRead(ctx->pin);
    uint8_t pressed = (pinState == LOW);

    // State machine transitions
    if (pressed && ctx->state == BUTTON_STATE_IDLE) {
        // Falling edge: Button just pressed while idle
        // Record the press start time and transition to PRESSED state
        ctx->pressStartTime = now;
        ctx->state = BUTTON_STATE_PRESSED;
    }
    else if (!pressed && ctx->state == BUTTON_STATE_PRESSED) {
        // Rising edge: Button just released while pressed
        // Record the release time, transition to RELEASED, set event pending
        ctx->releaseTime = now;
        ctx->state = BUTTON_STATE_RELEASED;
        ctx->eventPending = 1;  // Signal loop() to process this event
    }
    // Note: Other state combinations are ignored (e.g., bounces, stuck states)
    // This provides implicit noise rejection for spurious edges
}

// ============================================================================
// LIBRARY INITIALIZATION
// ============================================================================

/**
 * @brief Initialize the PushButton library.
 *
 * This function sets up the GPIO pins, attaches interrupt handlers, and
 * initializes the per-button state machines. Must be called once in setup()
 * before using any other library functions.
 *
 * Initialization Steps:
 *   1. Store pin numbers in button contexts
 *   2. Initialize all state machine fields to safe defaults
 *   3. Configure GPIO pins as INPUT_PULLUP
 *   4. Attach ISR handlers with CHANGE trigger mode
 *   5. Set the initialized flag
 *
 * @param pin1 GPIO pin number for Button 1
 * @param pin2 GPIO pin number for Button 2
 * @param pin3 GPIO pin number for Button 3
 *
 * @note Assumes buttons are wired active-LOW (pressed connects to GND).
 * @note INPUT_PULLUP enables the internal pull-up resistor on ESP32.
 */
void PushButton_init(uint8_t pin1, uint8_t pin2, uint8_t pin3) {
    // Store pin assignments in a temporary array for loop initialization
    uint8_t pins[NUM_BUTTONS] = { pin1, pin2, pin3 };

    // Initialize each button context
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        ButtonContext* ctx = &buttons[i];

        // Store the GPIO pin number
        ctx->pin = pins[i];

        // Initialize state machine to idle
        ctx->state = BUTTON_STATE_IDLE;

        // Clear timing fields
        ctx->pressStartTime = 0;
        ctx->releaseTime = 0;
        ctx->lastDebounceTime = 0;

        // No pending events at startup
        ctx->eventPending = 0;

        // Configure GPIO as input with internal pull-up resistor
        // This means the pin reads HIGH when not pressed (floating)
        // and LOW when the button connects it to ground
        pinMode(ctx->pin, INPUT_PULLUP);

        // Attach interrupt handler for both rising and falling edges
        // CHANGE mode triggers on any state transition
        // Pass the button context as the ISR argument for identification
        attachInterruptArg(ctx->pin, buttonISR, ctx, CHANGE);
    }

    // Mark library as initialized
    libraryInitialized = 1;
}

// ============================================================================
// LOOP HANDLER - MAIN EVENT PROCESSING
// ============================================================================

/**
 * @brief Process pending button events and dispatch callbacks.
 *
 * This function is the "heavy lifter" of the library, called from the main
 * loop() to handle events that the ISR flagged. It performs:
 *   - Debounce timing verification
 *   - Press duration calculation
 *   - Duration-to-type classification
 *   - Callback dispatch
 *   - State machine reset
 *
 * Algorithm:
 *   1. Get current time
 *   2. For each button with eventPending set:
 *      a. Check if debounce period has elapsed since release
 *      b. If not, skip (will be processed on next call)
 *      c. If yes, calculate press duration
 *      d. Classify duration as SHORT/MEDIUM/LONG
 *      e. Call the appropriate callback function
 *      f. Clear eventPending and reset state to IDLE
 *
 * @note Call this as frequently as possible for responsive button handling.
 * @note Non-blocking: returns immediately if no events are ready.
 * @note Safe to call even if library not initialized (becomes a no-op).
 */
void handleButtonInterrupts(void) {
    // Safety check: bail out if not initialized
    if (!libraryInitialized) {
        return;
    }

    // Get current time for debounce checking
    uint32_t now = millis();

    // Process each button
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        ButtonContext* ctx = &buttons[i];

        // Skip buttons without pending events
        if (!ctx->eventPending) {
            continue;
        }

        // Debounce check: ensure enough time has passed since release
        // This filters out any mechanical bounce that occurred near the release
        uint32_t timeSinceRelease = now - ctx->releaseTime;
        if (timeSinceRelease < DEBOUNCE_MS) {
            // Not enough time has passed - check again on next loop iteration
            continue;
        }

        // Calculate press duration
        // Duration = time from press start to release
        uint32_t duration = ctx->releaseTime - ctx->pressStartTime;

        // Classify the press type based on duration
        PressType pressType = classifyPress(duration);

        // Dispatch to the appropriate callback
        dispatchCallback(i, pressType);

        // Reset state machine for next press cycle
        ctx->eventPending = 0;
        ctx->state = BUTTON_STATE_IDLE;
        ctx->lastDebounceTime = now;  // Record when we processed this event
    }
}

// ============================================================================
// PRESS CLASSIFICATION
// ============================================================================

/**
 * @brief Classify press duration into SHORT, MEDIUM, or LONG.
 *
 * Uses the timing thresholds from PushButtonConfig.h to classify the press
 * duration into one of three categories:
 *   - SHORT:  0ms to SHORT_PRESS_MAX_MS (inclusive)
 *   - MEDIUM: (SHORT_PRESS_MAX_MS+1)ms to MEDIUM_PRESS_MAX_MS (inclusive)
 *   - LONG:   > MEDIUM_PRESS_MAX_MS
 *
 * This creates clean, non-overlapping ranges with no gaps.
 *
 * @param durationMs Press duration in milliseconds
 * @return PressType enumeration value (SHORT, MEDIUM, or LONG)
 */
static PressType classifyPress(uint32_t durationMs) {
    if (durationMs <= SHORT_PRESS_MAX_MS) {
        // 0ms to 300ms (with default config)
        return PressType::SHORT;
    }
    else if (durationMs <= MEDIUM_PRESS_MAX_MS) {
        // 301ms to 1000ms (with default config)
        return PressType::MEDIUM;
    }
    else {
        // > 1000ms (with default config)
        return PressType::LONG;
    }
}

// ============================================================================
// CALLBACK DISPATCH
// ============================================================================

/**
 * @brief Dispatch the appropriate callback for a button press event.
 *
 * Uses the callback dispatch table for O(1) lookup and invocation.
 * Includes bounds checking to prevent array overflows from corrupted state.
 *
 * Special behavior when confirmationModeActive:
 *   - Button 1 short press sets button1ConfirmFlag
 *   - Button 2 any press sets button2CancelFlag
 *   - User callbacks are NOT invoked during confirmation mode
 *
 * @param buttonIndex Index of the button (0, 1, or 2)
 * @param type The classified press type (SHORT, MEDIUM, or LONG)
 *
 * @note If bounds check fails, function returns silently (defensive coding).
 * @note The actual callback may be the weak stub or user's implementation.
 */
static void dispatchCallback(uint8_t buttonIndex, PressType type) {
    // Bounds checking for safety
    if (buttonIndex >= NUM_BUTTONS) {
        return;  // Invalid button index - ignore silently
    }

    uint8_t typeIndex = static_cast<uint8_t>(type);
    if (typeIndex >= NUM_PRESS_TYPES) {
        return;  // Invalid press type - ignore silently
    }

    // Handle confirmation mode - set flags instead of calling user callbacks
    if (confirmationModeActive) {
        // Button 1 short press = confirm
        if (buttonIndex == 0 && type == PressType::SHORT) {
            button1ConfirmFlag = 1;
        }
        // Button 2 any press = cancel
        else if (buttonIndex == 1) {
            button2CancelFlag = 1;
        }
        // Note: Button 3 and other presses are ignored during confirmation
        return;  // Don't call user callbacks during confirmation mode
    }

    // Normal mode: Look up and call the callback function
    ButtonCallback callback = callbacks[buttonIndex][typeIndex];
    if (callback != nullptr) {
        callback();
    }
}

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

/**
 * @brief Get read-only access to a button's context for debugging/inspection.
 *
 * @param buttonIndex Index of the button (0, 1, or 2)
 * @return Pointer to the ButtonContext, or nullptr if index out of range
 */
const ButtonContext* PushButton_getContext(uint8_t buttonIndex) {
    if (buttonIndex >= NUM_BUTTONS) {
        return nullptr;
    }
    return &buttons[buttonIndex];
}

/**
 * @brief Reset a specific button's state machine to IDLE.
 *
 * Useful for recovering from stuck states or cancelling pending events.
 * Clears all timing data and the event pending flag.
 *
 * @param buttonIndex Index of the button (0, 1, or 2)
 */
void PushButton_resetButton(uint8_t buttonIndex) {
    if (buttonIndex >= NUM_BUTTONS) {
        return;
    }

    ButtonContext* ctx = &buttons[buttonIndex];

    // Reset state machine
    ctx->state = BUTTON_STATE_IDLE;
    ctx->pressStartTime = 0;
    ctx->releaseTime = 0;
    ctx->eventPending = 0;
    ctx->lastDebounceTime = 0;
}

/**
 * @brief Reset all buttons to IDLE state.
 *
 * Convenience function that calls PushButton_resetButton for each button.
 * Useful for clearing all button state at once (e.g., after a mode change).
 */
void PushButton_resetAll(void) {
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        PushButton_resetButton(i);
    }
}

// ============================================================================
// DESTRUCTIVE ACTION CONFIRMATION (SKELETON)
// ============================================================================

/**
 * @brief Display confirmation dialog for destructive actions.
 *
 * This is a blocking function that displays a confirmation prompt and waits
 * for user input or timeout. Currently a skeleton that requires TFT
 * integration by the user.
 *
 * UX Flow (from design document Section 9):
 *   +---------------------------+
 *   |     [title]               |
 *   |                           |
 *   |   [prompt text]           |
 *   |                           |
 *   |   BTN1: Confirm           |
 *   |   BTN2: Cancel            |
 *   |                           |
 *   |   Timeout in: Xs          |
 *   +---------------------------+
 *
 * @param title Dialog title text (e.g., "Clear WiFi?")
 * @param prompt Instruction text for the user (e.g., "Press BTN1 to confirm, BTN2 to cancel")
 * @param timeoutMs Maximum wait time before auto-cancel (default: 10000ms)
 * @return 1 if confirmed (Button 1 short press), 0 if cancelled or timeout
 *
 * @todo Integrate with TFT display for visual feedback:
 *       - drawConfirmationScreen(title, prompt)
 *       - updateCountdownDisplay(secondsRemaining)
 *       - clearScreen()
 */
uint8_t confirmDestructiveAction(const char* title,
                                  const char* prompt,
                                  uint32_t timeoutMs) {
    // Clamp timeout to valid range
    if (timeoutMs < CONFIRM_DIALOG_MIN_TIMEOUT_MS) {
        timeoutMs = CONFIRM_DIALOG_MIN_TIMEOUT_MS;
    }
    if (timeoutMs > CONFIRM_DIALOG_MAX_TIMEOUT_MS) {
        timeoutMs = CONFIRM_DIALOG_MAX_TIMEOUT_MS;
    }

    uint32_t startTime = millis();
    uint32_t lastCountdownUpdate = 0;  // Track last countdown display update

    // Reset all button states before entering dialog
    PushButton_resetAll();

    // Reset confirmation flags
    button1ConfirmFlag = 0;
    button2CancelFlag = 0;

    // Enter confirmation mode - button events will set flags
    confirmationModeActive = 1;

    // TODO: Draw confirmation screen to TFT
    // drawConfirmationScreen(title, prompt);

    // Suppress unused parameter warnings until TFT integration
    (void)title;
    (void)prompt;

    // Blocking confirmation loop - poll for button events until timeout
    while (millis() - startTime < timeoutMs) {
        // Keep processing button events
        handleButtonInterrupts();

        // Check for confirmation (Button 1 short press sets this flag)
        if (button1ConfirmFlag) {
            // Reset flag after handling
            button1ConfirmFlag = 0;
            confirmationModeActive = 0;

            // TODO: Clear TFT display
            // clearScreen();

            return 1;  // Confirmed
        }

        // Check for cancel (Button 2 any press sets this flag)
        if (button2CancelFlag) {
            // Reset flag after handling
            button2CancelFlag = 0;
            confirmationModeActive = 0;

            // TODO: Clear TFT display
            // clearScreen();

            return 0;  // Cancelled
        }

        // Calculate remaining time for countdown display
        uint32_t elapsed = millis() - startTime;
        uint32_t remainingMs = timeoutMs - elapsed;
        uint32_t secondsRemaining = (remainingMs + 999) / 1000;  // Round up

        // TODO: Update countdown display (once per second)
        // Only update if seconds changed since last update
        if (secondsRemaining != lastCountdownUpdate) {
            lastCountdownUpdate = secondsRemaining;
            // updateCountdownDisplay(secondsRemaining);
        }

        // Yield to ESP32 background tasks (WiFi, etc.)
        #ifdef ARDUINO
        yield();
        #endif
    }

    // Timeout reached - auto-cancel
    // Reset flags and exit confirmation mode
    button1ConfirmFlag = 0;
    button2CancelFlag = 0;
    confirmationModeActive = 0;

    // TODO: Clear TFT display
    // clearScreen();

    return 0;  // Timeout = cancel
}

/**
 * @brief Convenience overload with default timeout.
 *
 * @param title Dialog title text
 * @param prompt Instruction text
 * @return 1 if confirmed, 0 if cancelled or timeout
 */
uint8_t confirmDestructiveActionDefault(const char* title, const char* prompt) {
    return confirmDestructiveAction(title, prompt, CONFIRM_DIALOG_TIMEOUT_MS);
}

// ============================================================================
// END OF FILE
// ============================================================================
