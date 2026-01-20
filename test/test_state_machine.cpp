/**
 * @file test_state_machine.cpp
 * @brief Comprehensive unit tests for the PushButton state machine
 *
 * This file implements desktop unit tests for the PushButton library
 * using mocked Arduino functions. Tests cover:
 *   - Press duration classification (short/medium/long)
 *   - Debounce filtering
 *   - Boundary conditions at timing thresholds
 *   - Independent multi-button operation
 *
 * Based on Section 12 (Testing Strategy) of PushButton_Library_Design.md
 *
 * Build (from pushbuttons directory):
 *   g++ -std=c++11 -I./src -I./test -DTEST_BUILD -o test/test_state_machine \
 *       test/test_state_machine.cpp
 *
 * Run:
 *   ./test/test_state_machine
 *
 * @author PushButton Library Team (via Claude agent2)
 * @version 1.0.0
 */

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>

// ============================================================================
// MOCK ARDUINO INTERNALS - Before including library headers
// ============================================================================

// Mock state storage
static uint32_t mock_millis_value = 0;
static constexpr int MAX_PINS = 40;
static int mock_pin_states[MAX_PINS];
static int mock_pin_modes[MAX_PINS];

// ISR storage
struct IsrEntry {
    void (*isr_with_arg)(void*);
    void* arg;
    bool registered;
};
static IsrEntry registered_isrs[MAX_PINS];

// Arduino constants
#ifndef HIGH
#define HIGH 1
#endif
#ifndef LOW
#define LOW 0
#endif
#ifndef INPUT_PULLUP
#define INPUT_PULLUP 2
#endif
#ifndef CHANGE
#define CHANGE 1
#endif
#ifndef IRAM_ATTR
#define IRAM_ATTR
#endif

// ============================================================================
// extern "C" MOCK FUNCTIONS - Linked by PushButton.cpp
// ============================================================================

extern "C" {

uint32_t millis(void) {
    return mock_millis_value;
}

int digitalRead(uint8_t pin) {
    if (pin < MAX_PINS) {
        return mock_pin_states[pin];
    }
    return HIGH;
}

void pinMode(uint8_t pin, uint8_t mode) {
    if (pin < MAX_PINS) {
        mock_pin_modes[pin] = mode;
    }
}

void attachInterruptArg(uint8_t pin, void (*isr)(void*), void* arg, int mode) {
    (void)mode;  // Unused in test
    if (pin < MAX_PINS) {
        registered_isrs[pin].isr_with_arg = isr;
        registered_isrs[pin].arg = arg;
        registered_isrs[pin].registered = true;
    }
}

} // extern "C"

// ============================================================================
// MOCK HELPER FUNCTIONS
// ============================================================================

void advance_millis(uint32_t ms) {
    mock_millis_value += ms;
}

void mock_press(int pin) {
    if (pin >= 0 && pin < MAX_PINS) {
        mock_pin_states[pin] = LOW;
    }
}

void mock_release(int pin) {
    if (pin >= 0 && pin < MAX_PINS) {
        mock_pin_states[pin] = HIGH;
    }
}

bool mock_trigger_isr(int pin) {
    if (pin >= 0 && pin < MAX_PINS) {
        auto& entry = registered_isrs[pin];
        if (entry.registered && entry.isr_with_arg) {
            entry.isr_with_arg(entry.arg);
            return true;
        }
    }
    return false;
}

void mock_reset() {
    mock_millis_value = 0;
    for (int i = 0; i < MAX_PINS; i++) {
        mock_pin_states[i] = HIGH;
        mock_pin_modes[i] = 0;
        registered_isrs[i] = {nullptr, nullptr, false};
    }
}

// ============================================================================
// INCLUDE LIBRARY HEADERS (After mocks are defined)
// ============================================================================

#include "PushButtonConfig.h"
#include "PushButton.h"

// ============================================================================
// TEST FRAMEWORK
// ============================================================================

static int tests_passed = 0;
static int tests_failed = 0;

#define TEST_ASSERT(condition, msg) \
    do { \
        if (!(condition)) { \
            printf("FAIL: %s (line %d)\n", msg, __LINE__); \
            tests_failed++; \
            return; \
        } \
    } while(0)

#define TEST_PASS(name) \
    do { \
        printf("PASS: %s\n", name); \
        tests_passed++; \
    } while(0)

#define BEGIN_TEST(name) \
    printf("\n--- %s ---\n", name)

// ============================================================================
// CALLBACK TRACKING
// ============================================================================

static int button1_short_count = 0;
static int button1_medium_count = 0;
static int button1_long_count = 0;
static int button2_short_count = 0;
static int button2_medium_count = 0;
static int button2_long_count = 0;
static int button3_short_count = 0;
static int button3_medium_count = 0;
static int button3_long_count = 0;

void reset_callback_counters() {
    button1_short_count = 0;
    button1_medium_count = 0;
    button1_long_count = 0;
    button2_short_count = 0;
    button2_medium_count = 0;
    button2_long_count = 0;
    button3_short_count = 0;
    button3_medium_count = 0;
    button3_long_count = 0;
}

int total_callback_count() {
    return button1_short_count + button1_medium_count + button1_long_count +
           button2_short_count + button2_medium_count + button2_long_count +
           button3_short_count + button3_medium_count + button3_long_count;
}

// ============================================================================
// CALLBACK IMPLEMENTATIONS (Override weak stubs from library)
// ============================================================================

// Button 1 callbacks
void doButton1ShortPress(void) {
    button1_short_count++;
}

void doButton1MediumPress(void) {
    button1_medium_count++;
}

void doButton1LongPress(void) {
    button1_long_count++;
}

// Button 2 callbacks
void doButton2ShortPress(void) {
    button2_short_count++;
}

void doButton2MediumPress(void) {
    button2_medium_count++;
}

void doButton2LongPress(void) {
    button2_long_count++;
}

// Button 3 callbacks
void doButton3ShortPress(void) {
    button3_short_count++;
}

void doButton3MediumPress(void) {
    button3_medium_count++;
}

void doButton3LongPress(void) {
    button3_long_count++;
}

// ============================================================================
// TEST SETUP HELPER
// ============================================================================

static const uint8_t PIN1 = 0;
static const uint8_t PIN2 = 1;
static const uint8_t PIN3 = 2;

void setup_test() {
    mock_reset();
    reset_callback_counters();
    PushButton_init(PIN1, PIN2, PIN3);
}

void simulate_button_press(uint8_t pin, uint32_t press_duration_ms) {
    mock_press(pin);
    mock_trigger_isr(pin);
    advance_millis(press_duration_ms);
    mock_release(pin);
    mock_trigger_isr(pin);
    advance_millis(PushButton::DEBOUNCE_MS + 1);
    handleButtonInterrupts();
}

// ============================================================================
// TEST CASES
// ============================================================================

/**
 * Test 1: Short press (100ms) triggers short callback
 */
void test_short_press() {
    BEGIN_TEST("test_short_press");
    setup_test();

    simulate_button_press(PIN1, 100);

    TEST_ASSERT(button1_short_count == 1, "Short callback should be called once");
    TEST_ASSERT(button1_medium_count == 0, "Medium callback should not be called");
    TEST_ASSERT(button1_long_count == 0, "Long callback should not be called");

    TEST_PASS("test_short_press");
}

/**
 * Test 2: Medium press (500ms) triggers medium callback
 */
void test_medium_press() {
    BEGIN_TEST("test_medium_press");
    setup_test();

    simulate_button_press(PIN1, 500);

    TEST_ASSERT(button1_short_count == 0, "Short callback should not be called");
    TEST_ASSERT(button1_medium_count == 1, "Medium callback should be called once");
    TEST_ASSERT(button1_long_count == 0, "Long callback should not be called");

    TEST_PASS("test_medium_press");
}

/**
 * Test 3: Long press (2000ms) triggers long callback
 */
void test_long_press() {
    BEGIN_TEST("test_long_press");
    setup_test();

    simulate_button_press(PIN1, 2000);

    TEST_ASSERT(button1_short_count == 0, "Short callback should not be called");
    TEST_ASSERT(button1_medium_count == 0, "Medium callback should not be called");
    TEST_ASSERT(button1_long_count == 1, "Long callback should be called once");

    TEST_PASS("test_long_press");
}

/**
 * Test 4: Debounce - rapid press/release <50ms triggers nothing until debounce passes
 */
void test_debounce() {
    BEGIN_TEST("test_debounce");
    setup_test();

    // Press the button
    mock_press(PIN1);
    mock_trigger_isr(PIN1);
    advance_millis(10);

    // Release the button
    mock_release(PIN1);
    mock_trigger_isr(PIN1);

    // Try to process BEFORE debounce time has passed
    advance_millis(30);  // Only 30ms since release
    handleButtonInterrupts();

    TEST_ASSERT(total_callback_count() == 0, "No callback should fire before debounce period");

    // Wait for debounce to complete
    advance_millis(25);  // Now 55ms since release
    handleButtonInterrupts();

    TEST_ASSERT(button1_short_count == 1, "Short callback should fire after debounce");

    TEST_PASS("test_debounce");
}

/**
 * Test 5: Boundary test - exactly 300ms = short press
 */
void test_boundary_300ms() {
    BEGIN_TEST("test_boundary_300ms");
    setup_test();

    simulate_button_press(PIN1, PushButton::SHORT_PRESS_MAX_MS);  // 300ms

    TEST_ASSERT(button1_short_count == 1, "300ms should trigger short callback");
    TEST_ASSERT(button1_medium_count == 0, "Medium callback should not be called at 300ms");
    TEST_ASSERT(button1_long_count == 0, "Long callback should not be called");

    TEST_PASS("test_boundary_300ms");
}

/**
 * Test 6: Boundary test - exactly 301ms = medium press
 */
void test_boundary_301ms() {
    BEGIN_TEST("test_boundary_301ms");
    setup_test();

    simulate_button_press(PIN1, PushButton::SHORT_PRESS_MAX_MS + 1);  // 301ms

    TEST_ASSERT(button1_short_count == 0, "Short callback should not be called at 301ms");
    TEST_ASSERT(button1_medium_count == 1, "301ms should trigger medium callback");
    TEST_ASSERT(button1_long_count == 0, "Long callback should not be called");

    TEST_PASS("test_boundary_301ms");
}

/**
 * Test 7: Boundary test - exactly 1000ms = medium press
 */
void test_boundary_1000ms() {
    BEGIN_TEST("test_boundary_1000ms");
    setup_test();

    simulate_button_press(PIN1, PushButton::MEDIUM_PRESS_MAX_MS);  // 1000ms

    TEST_ASSERT(button1_short_count == 0, "Short callback should not be called");
    TEST_ASSERT(button1_medium_count == 1, "1000ms should trigger medium callback");
    TEST_ASSERT(button1_long_count == 0, "Long callback should not be called at 1000ms");

    TEST_PASS("test_boundary_1000ms");
}

/**
 * Test 8: Boundary test - exactly 1001ms = long press
 */
void test_boundary_1001ms() {
    BEGIN_TEST("test_boundary_1001ms");
    setup_test();

    simulate_button_press(PIN1, PushButton::MEDIUM_PRESS_MAX_MS + 1);  // 1001ms

    TEST_ASSERT(button1_short_count == 0, "Short callback should not be called");
    TEST_ASSERT(button1_medium_count == 0, "Medium callback should not be called at 1001ms");
    TEST_ASSERT(button1_long_count == 1, "1001ms should trigger long callback");

    TEST_PASS("test_boundary_1001ms");
}

/**
 * Test 9: Independent buttons - simultaneous presses both fire
 */
void test_independent_buttons() {
    BEGIN_TEST("test_independent_buttons");
    setup_test();

    // Press both buttons at the same time
    mock_press(PIN1);
    mock_trigger_isr(PIN1);
    mock_press(PIN2);
    mock_trigger_isr(PIN2);

    // Button 1: 200ms (short press)
    advance_millis(200);
    mock_release(PIN1);
    mock_trigger_isr(PIN1);

    // Button 2: additional 400ms (total 600ms = medium press)
    advance_millis(400);
    mock_release(PIN2);
    mock_trigger_isr(PIN2);

    // Wait for debounce and process
    advance_millis(PushButton::DEBOUNCE_MS + 1);
    handleButtonInterrupts();

    TEST_ASSERT(button1_short_count == 1, "Button 1 should have fired short callback");
    TEST_ASSERT(button1_medium_count == 0, "Button 1 should not have medium callback");
    TEST_ASSERT(button2_short_count == 0, "Button 2 should not have short callback");
    TEST_ASSERT(button2_medium_count == 1, "Button 2 should have fired medium callback");
    TEST_ASSERT(button3_short_count == 0, "Button 3 should not be triggered");

    TEST_PASS("test_independent_buttons");
}

/**
 * Additional test: All three buttons simultaneously
 */
void test_all_three_buttons() {
    BEGIN_TEST("test_all_three_buttons");
    setup_test();

    // Press all three buttons
    mock_press(PIN1);
    mock_trigger_isr(PIN1);
    mock_press(PIN2);
    mock_trigger_isr(PIN2);
    mock_press(PIN3);
    mock_trigger_isr(PIN3);

    // Button 1: short (100ms)
    advance_millis(100);
    mock_release(PIN1);
    mock_trigger_isr(PIN1);

    // Button 2: medium (additional 450ms = 550ms total)
    advance_millis(450);
    mock_release(PIN2);
    mock_trigger_isr(PIN2);

    // Button 3: long (additional 600ms = 1150ms total)
    advance_millis(600);
    mock_release(PIN3);
    mock_trigger_isr(PIN3);

    advance_millis(PushButton::DEBOUNCE_MS + 1);
    handleButtonInterrupts();

    TEST_ASSERT(button1_short_count == 1, "Button 1 should have short press");
    TEST_ASSERT(button2_medium_count == 1, "Button 2 should have medium press");
    TEST_ASSERT(button3_long_count == 1, "Button 3 should have long press");
    TEST_ASSERT(button1_medium_count == 0 && button1_long_count == 0,
                "Button 1 should only have short press");
    TEST_ASSERT(button2_short_count == 0 && button2_long_count == 0,
                "Button 2 should only have medium press");
    TEST_ASSERT(button3_short_count == 0 && button3_medium_count == 0,
                "Button 3 should only have long press");

    TEST_PASS("test_all_three_buttons");
}

/**
 * Additional test: Multiple sequential presses on same button
 */
void test_sequential_presses() {
    BEGIN_TEST("test_sequential_presses");
    setup_test();

    // First press: short
    simulate_button_press(PIN1, 100);
    TEST_ASSERT(button1_short_count == 1, "First press should be short");

    advance_millis(100);

    // Second press: medium
    simulate_button_press(PIN1, 500);
    TEST_ASSERT(button1_short_count == 1, "Short count should remain at 1");
    TEST_ASSERT(button1_medium_count == 1, "Second press should be medium");

    advance_millis(100);

    // Third press: long
    simulate_button_press(PIN1, 1500);
    TEST_ASSERT(button1_short_count == 1, "Short count should remain at 1");
    TEST_ASSERT(button1_medium_count == 1, "Medium count should remain at 1");
    TEST_ASSERT(button1_long_count == 1, "Third press should be long");

    TEST_PASS("test_sequential_presses");
}

/**
 * Additional test: Library not initialized
 */
void test_uninitialized_safety() {
    BEGIN_TEST("test_uninitialized_safety");

    mock_reset();
    reset_callback_counters();
    // Note: NOT calling PushButton_init

    handleButtonInterrupts();

    TEST_ASSERT(total_callback_count() == 0, "No callbacks when uninitialized");

    TEST_PASS("test_uninitialized_safety");
}

// ============================================================================
// MAIN TEST RUNNER
// ============================================================================

int main() {
    printf("===========================================\n");
    printf("  PushButton State Machine Unit Tests\n");
    printf("===========================================\n");
    printf("\nTiming thresholds:\n");
    printf("  DEBOUNCE_MS:        %u ms\n", PushButton::DEBOUNCE_MS);
    printf("  SHORT_PRESS_MAX:    %u ms  (0-%u = SHORT)\n",
           PushButton::SHORT_PRESS_MAX_MS, PushButton::SHORT_PRESS_MAX_MS);
    printf("  MEDIUM_PRESS_MAX:   %u ms  (%u-%u = MEDIUM)\n",
           PushButton::MEDIUM_PRESS_MAX_MS,
           PushButton::SHORT_PRESS_MAX_MS + 1, PushButton::MEDIUM_PRESS_MAX_MS);
    printf("  LONG_PRESS_MIN:     %u ms  (>%u = LONG)\n",
           PushButton::LONG_PRESS_MIN_MS, PushButton::MEDIUM_PRESS_MAX_MS);
    printf("\n");

    // Run required test cases (9 from design doc)
    test_short_press();
    test_medium_press();
    test_long_press();
    test_debounce();
    test_boundary_300ms();
    test_boundary_301ms();
    test_boundary_1000ms();
    test_boundary_1001ms();
    test_independent_buttons();

    // Additional tests for completeness
    test_all_three_buttons();
    test_sequential_presses();
    test_uninitialized_safety();

    // Summary
    printf("\n===========================================\n");
    printf("  TEST SUMMARY\n");
    printf("===========================================\n");
    printf("  Passed: %d\n", tests_passed);
    printf("  Failed: %d\n", tests_failed);
    printf("===========================================\n");

    if (tests_failed > 0) {
        printf("\n*** TESTS FAILED ***\n");
        return 1;
    }

    printf("\n*** ALL TESTS PASSED ***\n");
    return 0;
}
