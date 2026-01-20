/**
 * @file PushButtonConfig.h
 * @brief User-tunable timing configuration for the PushButton library.
 *
 * This header contains all timing constants used by the PushButton library
 * for debouncing and press-duration classification. Modify these values
 * to tune the "feel" of button interactions for your specific hardware
 * and user experience requirements.
 *
 * @note These values are designed for the Adafruit ESP32-S3 Reverse TFT Feather
 *       but should work well with most momentary push buttons.
 *
 * @see docs/PushButton_Library_Design.md Section 3 for timing classification logic
 *
 * @author PushButton Library Team
 * @version 1.0.0
 */

#ifndef PUSHBUTTON_CONFIG_H
#define PUSHBUTTON_CONFIG_H

#include <cstdint>

namespace PushButton {

// ============================================================================
// DEBOUNCE CONFIGURATION
// ============================================================================

/**
 * @brief Debounce window in milliseconds.
 *
 * After a button release is detected, the library waits this duration before
 * processing the event to filter out mechanical contact bounce. Most quality
 * tactile switches settle within 10-30ms; 50ms provides a comfortable margin.
 *
 * @note Increase this value if you experience phantom double-presses.
 *       Decrease if button response feels sluggish.
 *
 * Typical values:
 * - High-quality switches: 20-30ms
 * - Standard tactile switches: 40-50ms
 * - Worn or low-quality switches: 60-100ms
 */
constexpr uint32_t DEBOUNCE_MS = 50;

// ============================================================================
// PRESS DURATION CLASSIFICATION
// ============================================================================

/**
 * @brief Maximum duration (inclusive) for a SHORT press, in milliseconds.
 *
 * Presses from 0ms to SHORT_PRESS_MAX_MS are classified as SHORT.
 * Short presses are typically used for quick selections, toggles,
 * or single-item navigation.
 *
 * Classification: duration <= SHORT_PRESS_MAX_MS  -->  SHORT
 *
 * Tuning guidance:
 * - Lower values (200-250ms): More responsive, but may misclassify
 *   deliberate presses as medium.
 * - Higher values (350-400ms): More forgiving for quick taps, but
 *   delays medium press recognition.
 */
constexpr uint32_t SHORT_PRESS_MAX_MS = 300;

/**
 * @brief Maximum duration (inclusive) for a MEDIUM press, in milliseconds.
 *
 * Presses from (SHORT_PRESS_MAX_MS + 1)ms to MEDIUM_PRESS_MAX_MS are
 * classified as MEDIUM. Medium presses are typically used for secondary
 * actions, entering edit modes, or context menus.
 *
 * Classification: SHORT_PRESS_MAX_MS < duration <= MEDIUM_PRESS_MAX_MS  -->  MEDIUM
 *
 * Tuning guidance:
 * - 800-1000ms feels natural for most users
 * - Values below 700ms may feel rushed for deliberate actions
 * - Values above 1200ms may feel sluggish
 */
constexpr uint32_t MEDIUM_PRESS_MAX_MS = 1000;

/**
 * @brief Minimum duration for a LONG press, in milliseconds.
 *
 * Presses longer than MEDIUM_PRESS_MAX_MS are classified as LONG.
 * Long presses are typically used for destructive actions, reset operations,
 * or entering special modes (e.g., pairing, calibration).
 *
 * Classification: duration > MEDIUM_PRESS_MAX_MS  -->  LONG
 *
 * @note This constant is provided for documentation clarity and potential
 *       future use. The actual classification uses (duration > MEDIUM_PRESS_MAX_MS).
 */
constexpr uint32_t LONG_PRESS_MIN_MS = 1001;

// ============================================================================
// DERIVED CONSTANTS (DO NOT MODIFY)
// ============================================================================

/**
 * @brief Number of press types supported by the library.
 *
 * Used for array sizing and validation. Do not modify unless adding
 * new press type classifications.
 */
constexpr uint8_t NUM_PRESS_TYPES = 3;

/**
 * @brief Number of buttons supported by the library.
 *
 * The Adafruit ESP32-S3 Reverse TFT Feather has 3 onboard buttons.
 * Modify this if adapting to hardware with a different button count.
 */
constexpr uint8_t NUM_BUTTONS = 3;

// ============================================================================
// TIMING CLASSIFICATION SUMMARY
// ============================================================================
//
//  Press Duration Ranges (non-overlapping, exhaustive):
//
//    SHORT:   0ms  to  300ms   (inclusive)
//    MEDIUM:  301ms to 1000ms  (inclusive)
//    LONG:    1001ms and above
//
//  Classification Logic (from design doc):
//
//    if (duration <= SHORT_PRESS_MAX_MS)           -> SHORT
//    else if (duration <= MEDIUM_PRESS_MAX_MS)     -> MEDIUM
//    else                                          -> LONG
//
// ============================================================================

/**
 * @brief Press type enumeration for callback dispatch.
 *
 * Maps to indices in the callback dispatch table.
 */
enum class PressType : uint8_t {
    SHORT  = 0,  ///< Quick tap (0-300ms)
    MEDIUM = 1,  ///< Deliberate press (301-1000ms)
    LONG   = 2   ///< Extended hold (>1000ms)
};

// ============================================================================
// CONFIRMATION DIALOG DEFAULTS
// ============================================================================

/**
 * @brief Default timeout for destructive action confirmation dialogs.
 *
 * When confirmDestructiveAction() is called without a timeout parameter,
 * this value is used. After this duration, the dialog auto-cancels.
 *
 * @note 10 seconds gives users ample time to read and respond while
 *       preventing indefinite blocking if the device is unattended.
 */
constexpr uint32_t CONFIRM_DIALOG_TIMEOUT_MS = 10000;

/**
 * @brief Minimum timeout allowed for confirmation dialogs.
 *
 * Prevents accidentally setting an unusably short timeout.
 */
constexpr uint32_t CONFIRM_DIALOG_MIN_TIMEOUT_MS = 2000;

/**
 * @brief Maximum timeout allowed for confirmation dialogs.
 *
 * Prevents excessive blocking in case of programming error.
 */
constexpr uint32_t CONFIRM_DIALOG_MAX_TIMEOUT_MS = 60000;

} // namespace PushButton

#endif // PUSHBUTTON_CONFIG_H
