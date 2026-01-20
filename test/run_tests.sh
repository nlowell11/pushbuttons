#!/bin/bash
# Test runner script for PushButton library unit tests
#
# Usage:
#   ./test/run_tests.sh           # Build and run all tests
#   ./test/run_tests.sh --no-build # Run without rebuilding
#
# Exit codes:
#   0 - All tests passed
#   1 - Build failed or tests failed
#
# Based on Section 12 (Testing Strategy) of PushButton_Library_Design.md

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
TEST_BINARY="$SCRIPT_DIR/test_state_machine"

echo "============================================"
echo "  PushButton Library Test Runner"
echo "============================================"
echo ""

# Parse arguments
BUILD=true
if [[ "$1" == "--no-build" ]]; then
    BUILD=false
fi

# Change to project directory
cd "$PROJECT_DIR"

# Build tests if requested
if $BUILD; then
    echo "[BUILD] Compiling test_state_machine.cpp..."
    g++ -std=c++11 -I./src -I./test -o "$TEST_BINARY" \
        test/test_state_machine.cpp src/PushButton.cpp

    if [[ $? -ne 0 ]]; then
        echo ""
        echo "*** BUILD FAILED ***"
        exit 1
    fi
    echo "[BUILD] Compilation successful."
    echo ""
fi

# Run tests
echo "[TEST] Running test suite..."
echo ""

"$TEST_BINARY"
EXIT_CODE=$?

echo ""
if [[ $EXIT_CODE -eq 0 ]]; then
    echo "============================================"
    echo "  Test run complete - ALL PASSED"
    echo "============================================"
else
    echo "============================================"
    echo "  Test run complete - FAILURES DETECTED"
    echo "============================================"
fi

exit $EXIT_CODE
