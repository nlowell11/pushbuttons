#!/bin/bash
#===============================================================================
# PushButton Library Test Runner Script
#===============================================================================
#
# Compiles and runs desktop unit tests for the PushButton library.
# Based on Section 12 (Testing Strategy) of docs/PushButton_Library_Design.md
#
# USAGE:
#   ./test/run_tests.sh                # Build and run all tests (default)
#   ./test/run_tests.sh --no-build     # Run without rebuilding
#   ./test/run_tests.sh --clean        # Clean build artifacts and exit
#   ./test/run_tests.sh --help         # Show this help message
#
# COMPILER SELECTION:
#   The script automatically detects g++ or clang++. You can override
#   by setting the CXX environment variable:
#       CXX=clang++ ./test/run_tests.sh
#
# EXIT CODES:
#   0 - All tests passed
#   1 - Build failed or tests failed
#   2 - Missing compiler or invalid arguments
#
# REQUIREMENTS:
#   - g++ or clang++ with C++11 support
#   - bash shell (works on Linux and macOS)
#
#===============================================================================

# Color codes for output (disabled if not a terminal)
if [ -t 1 ]; then
    RED='\033[0;31m'
    GREEN='\033[0;32m'
    YELLOW='\033[1;33m'
    BLUE='\033[0;34m'
    NC='\033[0m' # No Color
else
    RED=''
    GREEN=''
    YELLOW=''
    BLUE=''
    NC=''
fi

# Resolve script and project directories
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
TEST_BINARY="$SCRIPT_DIR/test_state_machine"
TEST_SOURCE="$SCRIPT_DIR/test_state_machine.cpp"
LIB_SOURCE="$PROJECT_DIR/src/PushButton.cpp"

#-------------------------------------------------------------------------------
# Function: Show usage/help message
#-------------------------------------------------------------------------------
show_help() {
    echo "============================================"
    echo "  PushButton Library Test Runner"
    echo "============================================"
    echo ""
    echo "Usage: $0 [OPTIONS]"
    echo ""
    echo "Options:"
    echo "  --no-build    Skip compilation, run existing test binary"
    echo "  --clean       Remove build artifacts and exit"
    echo "  --help, -h    Show this help message"
    echo ""
    echo "Environment Variables:"
    echo "  CXX           Override the C++ compiler (default: g++ or clang++)"
    echo ""
    echo "Examples:"
    echo "  $0                    # Build and run tests"
    echo "  $0 --no-build         # Run tests without rebuilding"
    echo "  CXX=clang++ $0        # Use clang++ instead of g++"
    echo ""
}

#-------------------------------------------------------------------------------
# Function: Clean build artifacts
#-------------------------------------------------------------------------------
clean_build() {
    echo -e "${BLUE}[CLEAN]${NC} Removing build artifacts..."
    if [ -f "$TEST_BINARY" ]; then
        rm -f "$TEST_BINARY"
        echo -e "${GREEN}[CLEAN]${NC} Removed: $TEST_BINARY"
    else
        echo -e "${YELLOW}[CLEAN]${NC} No artifacts to remove"
    fi
}

#-------------------------------------------------------------------------------
# Function: Detect available C++ compiler
#-------------------------------------------------------------------------------
detect_compiler() {
    # Allow override via CXX environment variable
    if [ -n "$CXX" ]; then
        if command -v "$CXX" &> /dev/null; then
            echo "$CXX"
            return 0
        else
            echo -e "${RED}[ERROR]${NC} Specified compiler '$CXX' not found" >&2
            return 1
        fi
    fi

    # Try g++ first, then clang++
    if command -v g++ &> /dev/null; then
        echo "g++"
        return 0
    elif command -v clang++ &> /dev/null; then
        echo "clang++"
        return 0
    else
        echo -e "${RED}[ERROR]${NC} No C++ compiler found. Install g++ or clang++." >&2
        return 1
    fi
}

#-------------------------------------------------------------------------------
# Function: Compile tests
#-------------------------------------------------------------------------------
compile_tests() {
    local compiler="$1"

    echo -e "${BLUE}[BUILD]${NC} Compiling test_state_machine.cpp..."
    echo -e "${BLUE}[BUILD]${NC} Compiler: $compiler"
    echo -e "${BLUE}[BUILD]${NC} Standard: C++11"
    echo -e "${BLUE}[BUILD]${NC} Warnings: -Wall -Wextra"
    echo ""

    # Verify source files exist
    if [ ! -f "$TEST_SOURCE" ]; then
        echo -e "${RED}[ERROR]${NC} Test source not found: $TEST_SOURCE"
        return 1
    fi

    if [ ! -f "$LIB_SOURCE" ]; then
        echo -e "${RED}[ERROR]${NC} Library source not found: $LIB_SOURCE"
        return 1
    fi

    # Compile with warnings enabled
    # -std=c++11: Use C++11 standard
    # -Wall:      Enable all common warnings
    # -Wextra:    Enable extra warnings
    # -I./src:    Include directory for library headers
    # -I./test:   Include directory for mock headers
    "$compiler" \
        -std=c++11 \
        -Wall \
        -Wextra \
        -I"$PROJECT_DIR/src" \
        -I"$SCRIPT_DIR" \
        -o "$TEST_BINARY" \
        "$TEST_SOURCE" \
        "$LIB_SOURCE" 2>&1

    local compile_result=$?

    if [ $compile_result -ne 0 ]; then
        echo ""
        echo -e "${RED}============================================${NC}"
        echo -e "${RED}  BUILD FAILED${NC}"
        echo -e "${RED}============================================${NC}"
        echo ""
        echo "Compilation errors above. Please fix and retry."
        return 1
    fi

    echo -e "${GREEN}[BUILD]${NC} Compilation successful."
    echo ""
    return 0
}

#-------------------------------------------------------------------------------
# Function: Run tests
#-------------------------------------------------------------------------------
run_tests() {
    # Check if test binary exists
    if [ ! -f "$TEST_BINARY" ]; then
        echo -e "${RED}[ERROR]${NC} Test binary not found: $TEST_BINARY"
        echo "Run without --no-build to compile first."
        return 1
    fi

    # Check if test binary is executable
    if [ ! -x "$TEST_BINARY" ]; then
        echo -e "${YELLOW}[WARN]${NC} Test binary not executable, fixing permissions..."
        chmod +x "$TEST_BINARY"
    fi

    echo -e "${BLUE}[TEST]${NC} Running test suite..."
    echo ""

    # Run the tests and capture exit code
    "$TEST_BINARY"
    local test_result=$?

    echo ""
    if [ $test_result -eq 0 ]; then
        echo -e "${GREEN}============================================${NC}"
        echo -e "${GREEN}  ALL TESTS PASSED${NC}"
        echo -e "${GREEN}============================================${NC}"
    else
        echo -e "${RED}============================================${NC}"
        echo -e "${RED}  TESTS FAILED (exit code: $test_result)${NC}"
        echo -e "${RED}============================================${NC}"
    fi

    return $test_result
}

#===============================================================================
# MAIN SCRIPT
#===============================================================================

echo ""
echo "============================================"
echo "  PushButton Library Test Runner"
echo "============================================"
echo ""

# Parse command line arguments
BUILD=true
CLEAN=false

for arg in "$@"; do
    case $arg in
        --no-build)
            BUILD=false
            ;;
        --clean)
            CLEAN=true
            ;;
        --help|-h)
            show_help
            exit 0
            ;;
        *)
            echo -e "${RED}[ERROR]${NC} Unknown option: $arg"
            echo "Use --help for usage information."
            exit 2
            ;;
    esac
done

# Handle clean operation
if $CLEAN; then
    clean_build
    exit 0
fi

# Change to project directory for consistent paths
cd "$PROJECT_DIR"

# Build if requested
if $BUILD; then
    COMPILER=$(detect_compiler)
    if [ $? -ne 0 ]; then
        exit 2
    fi

    if ! compile_tests "$COMPILER"; then
        exit 1
    fi
fi

# Run tests
if ! run_tests; then
    exit 1
fi

exit 0
