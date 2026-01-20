/**
 * @file BasicUsage.ino
 * @brief Example sketch demonstrating the PushButton library usage.
 *
 * This example shows how to use the PushButton library to handle three
 * different press types (short, medium, long) for each of the 3 buttons
 * on the Adafruit ESP32-S3 Reverse TFT Feather.
 *
 * Wiring/Setup:
 *   - No external wiring required - uses onboard buttons
 *   - Connect via USB for Serial Monitor output
 *   - Set Serial Monitor baud rate to 115200
 *
 * Press Types:
 *   - SHORT:  0-300ms press
 *   - MEDIUM: 301-1000ms press
 *   - LONG:   >1000ms press
 *
 * @see docs/PushButton_Library_Design.md for full documentation
 *
 * @author PushButton Library Team
 * @version 1.0.0
 */

// ============================================================================
// INCLUDES
// ============================================================================

#include "PushButton.h"

// ============================================================================
// PIN DEFINITIONS
// ============================================================================

/**
 * Pin definitions for Adafruit ESP32-S3 Reverse TFT Feather buttons.
 *
 * IMPORTANT: These are PLACEHOLDER values! You must replace them with the
 * actual GPIO pin numbers from your board's schematic.
 *
 * To find the correct pins:
 *   1. Check the Adafruit ESP32-S3 Reverse TFT Feather schematic:
 *      https://learn.adafruit.com/adafruit-esp32-s3-reverse-tft-feather
 *   2. Look for the button GPIO connections (often labeled D0, D1, D2 or BTN)
 *   3. Update these defines with the correct GPIO numbers
 *
 * Common pin assignments for ESP32-S3 Reverse TFT Feather:
 *   - Button 0 (Boot): Often GPIO0
 *   - Button 1:        Check schematic
 *   - Button 2:        Check schematic
 *
 * Note: The library assumes buttons are wired as active-LOW
 *       (pressed = LOW, released = HIGH with internal pull-ups).
 */
#define BUTTON1_PIN  0   // Placeholder - check schematic for actual pin
#define BUTTON2_PIN  1   // Placeholder - check schematic for actual pin
#define BUTTON3_PIN  2   // Placeholder - check schematic for actual pin

// ============================================================================
// SETUP
// ============================================================================

/**
 * @brief Arduino setup function - runs once at startup.
 *
 * Initializes Serial communication and the PushButton library.
 * The library configures GPIO pins as INPUT_PULLUP and attaches
 * interrupt handlers automatically.
 */
void setup() {
    // Initialize Serial communication for debug output
    Serial.begin(115200);

    // Wait for Serial port to connect (needed for native USB boards)
    // Timeout after 3 seconds to allow standalone operation
    uint32_t serialWaitStart = millis();
    while (!Serial && (millis() - serialWaitStart < 3000)) {
        delay(10);
    }

    // Print startup banner
    Serial.println();
    Serial.println("========================================");
    Serial.println("  PushButton Library - Basic Usage Demo");
    Serial.println("========================================");
    Serial.println();

    // Initialize the PushButton library with our pin assignments
    // This configures the pins and attaches interrupt handlers
    PushButton_init(BUTTON1_PIN, BUTTON2_PIN, BUTTON3_PIN);

    // Print initialization confirmation
    Serial.println("Button library initialized!");
    Serial.println();
    Serial.println("Pin assignments (PLACEHOLDERS - verify with schematic):");
    Serial.print("  Button 1: GPIO ");
    Serial.println(BUTTON1_PIN);
    Serial.print("  Button 2: GPIO ");
    Serial.println(BUTTON2_PIN);
    Serial.print("  Button 3: GPIO ");
    Serial.println(BUTTON3_PIN);
    Serial.println();
    Serial.println("Press Types:");
    Serial.println("  SHORT:  0-300ms");
    Serial.println("  MEDIUM: 301-1000ms");
    Serial.println("  LONG:   >1000ms");
    Serial.println();
    Serial.println("Ready! Press any button to test...");
    Serial.println("----------------------------------------");
    Serial.println();
}

// ============================================================================
// MAIN LOOP
// ============================================================================

/**
 * @brief Arduino loop function - runs repeatedly.
 *
 * The main loop MUST call handleButtonInterrupts() frequently to:
 *   - Process pending button events from ISRs
 *   - Apply debounce timing
 *   - Classify press durations
 *   - Dispatch appropriate callback functions
 *
 * Call handleButtonInterrupts() as often as possible for responsive
 * button handling. Avoid long blocking delays in your loop code.
 */
void loop() {
    // REQUIRED: Call this frequently to process button events
    // The library handles all debouncing and callback dispatch internally
    handleButtonInterrupts();

    // ========================================================================
    // YOUR APPLICATION CODE GOES HERE
    // ========================================================================
    //
    // Add your main application logic below. The button callbacks will be
    // invoked automatically when presses are detected and classified.
    //
    // Tips:
    //   - Avoid long delay() calls - they block button processing
    //   - Use non-blocking patterns (millis()-based timing) for delays
    //   - Keep loop iterations fast for responsive button handling
    //
    // Example non-blocking delay pattern:
    //   static uint32_t lastUpdate = 0;
    //   if (millis() - lastUpdate >= 1000) {
    //       lastUpdate = millis();
    //       // Do periodic work here
    //   }
    //
    // ========================================================================
}

// ============================================================================
// BUTTON 1 CALLBACKS
// ============================================================================

/**
 * @brief Callback for Button 1 SHORT press (0-300ms).
 *
 * Implement your Button 1 short press action here.
 * Common uses: toggle states, quick selection, dismiss dialogs
 */
void doButton1ShortPress() {
    Serial.println("[Button 1] SHORT press detected");

    // TODO: Add your Button 1 short press action here
    // Example: Toggle LED, change menu selection, etc.
}

/**
 * @brief Callback for Button 1 MEDIUM press (301-1000ms).
 *
 * Implement your Button 1 medium press action here.
 * Common uses: secondary actions, enter edit mode, show details
 */
void doButton1MediumPress() {
    Serial.println("[Button 1] MEDIUM press detected");

    // TODO: Add your Button 1 medium press action here
    // Example: Enter edit mode, show context menu, etc.
}

/**
 * @brief Callback for Button 1 LONG press (>1000ms).
 *
 * Implement your Button 1 long press action here.
 * Common uses: destructive actions, deep menus, power-related functions
 */
void doButton1LongPress() {
    Serial.println("[Button 1] LONG press detected");

    // TODO: Add your Button 1 long press action here
    // Example: Show confirmation dialog, trigger factory reset, etc.
}

// ============================================================================
// BUTTON 2 CALLBACKS
// ============================================================================

/**
 * @brief Callback for Button 2 SHORT press (0-300ms).
 *
 * Implement your Button 2 short press action here.
 * Common uses: navigate forward, increment value, confirm selection
 */
void doButton2ShortPress() {
    Serial.println("[Button 2] SHORT press detected");

    // TODO: Add your Button 2 short press action here
    // Example: Move to next item, increment counter, etc.
}

/**
 * @brief Callback for Button 2 MEDIUM press (301-1000ms).
 *
 * Implement your Button 2 medium press action here.
 * Common uses: fast forward, page down, batch operations
 */
void doButton2MediumPress() {
    Serial.println("[Button 2] MEDIUM press detected");

    // TODO: Add your Button 2 medium press action here
    // Example: Jump 10 items forward, page down, etc.
}

/**
 * @brief Callback for Button 2 LONG press (>1000ms).
 *
 * Implement your Button 2 long press action here.
 * Common uses: go to end, maximum value, special modes
 */
void doButton2LongPress() {
    Serial.println("[Button 2] LONG press detected");

    // TODO: Add your Button 2 long press action here
    // Example: Jump to end of list, set to maximum, etc.
}

// ============================================================================
// BUTTON 3 CALLBACKS
// ============================================================================

/**
 * @brief Callback for Button 3 SHORT press (0-300ms).
 *
 * Implement your Button 3 short press action here.
 * Common uses: navigate backward, decrement value, cancel/back
 */
void doButton3ShortPress() {
    Serial.println("[Button 3] SHORT press detected");

    // TODO: Add your Button 3 short press action here
    // Example: Move to previous item, decrement counter, go back, etc.
}

/**
 * @brief Callback for Button 3 MEDIUM press (301-1000ms).
 *
 * Implement your Button 3 medium press action here.
 * Common uses: fast backward, page up, undo batch
 */
void doButton3MediumPress() {
    Serial.println("[Button 3] MEDIUM press detected");

    // TODO: Add your Button 3 medium press action here
    // Example: Jump 10 items backward, page up, etc.
}

/**
 * @brief Callback for Button 3 LONG press (>1000ms).
 *
 * Implement your Button 3 long press action here.
 * Common uses: go to beginning, reset to default, exit mode
 */
void doButton3LongPress() {
    Serial.println("[Button 3] LONG press detected");

    // TODO: Add your Button 3 long press action here
    // Example: Jump to start of list, reset settings, etc.
}

// ============================================================================
// END OF FILE
// ============================================================================
