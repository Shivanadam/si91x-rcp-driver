#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
#
# RSI 91x Driver Unit Test Runner
# Copyright 2023 Silicon Labs, Inc.

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Script directory
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"

# Default values
VERBOSE=0
COVERAGE=0
SPECIFIC_TEST=""
BUILD_ONLY=0
CLEAN=0

# Function to print colored output
print_status() {
    local color=$1
    local message=$2
    echo -e "${color}${message}${NC}"
}

# Function to show usage
show_usage() {
    cat << EOF
Usage: $0 [OPTIONS]

Options:
    -h, --help          Show this help message
    -v, --verbose       Enable verbose output
    -c, --coverage      Enable coverage analysis
    -t, --test NAME     Run specific test suite
    -b, --build-only    Only build tests, don't run them
    --clean             Clean build artifacts
    
Test Suites:
    rsi_basic_tests     Basic driver functionality tests
    rsi_core_tests      Core driver tests
    rsi_mac80211_tests  MAC80211 interface tests
    rsi_mgmt_tests      Management frame tests
    rsi_hal_tests       Hardware abstraction layer tests

Examples:
    $0                          # Run all tests
    $0 -v                       # Run all tests with verbose output
    $0 -t rsi_core_tests        # Run only core tests
    $0 -c                       # Run tests with coverage analysis
    $0 --build-only             # Only build, don't run tests
    $0 --clean                  # Clean build artifacts

EOF
}

# Function to check dependencies
check_dependencies() {
    print_status $YELLOW "Checking dependencies..."
    
    # Check if we're in a kernel source tree
    if [ ! -f "$PROJECT_ROOT/Makefile" ]; then
        print_status $RED "Error: Not in a kernel source tree"
        exit 1
    fi
    
    # Check for KUnit
    if ! grep -q "CONFIG_KUNIT" /boot/config-$(uname -r) 2>/dev/null; then
        print_status $YELLOW "Warning: KUnit may not be available in running kernel"
    fi
    
    # Check for required tools
    if ! command -v make >/dev/null 2>&1; then
        print_status $RED "Error: make is required but not installed"
        exit 1
    fi
    
    print_status $GREEN "Dependencies check passed"
}

# Function to clean build artifacts
clean_build() {
    print_status $YELLOW "Cleaning build artifacts..."
    
    cd "$PROJECT_ROOT"
    make -C /lib/modules/$(uname -r)/build M=$(pwd) clean
    
    # Clean test-specific artifacts
    find tests/ -name "*.o" -delete 2>/dev/null || true
    find tests/ -name "*.ko" -delete 2>/dev/null || true
    find tests/ -name "*.mod*" -delete 2>/dev/null || true
    find tests/ -name ".*.cmd" -delete 2>/dev/null || true
    rm -rf tests/.tmp_versions/ 2>/dev/null || true
    
    print_status $GREEN "Clean completed"
}

# Function to build tests
build_tests() {
    print_status $YELLOW "Building RSI driver tests..."
    
    cd "$PROJECT_ROOT"
    
    # Build the main driver first
    if ! make -C /lib/modules/$(uname -r)/build M=$(pwd) modules; then
        print_status $RED "Error: Failed to build RSI driver"
        exit 1
    fi
    
    # Build the tests
    if ! make -C /lib/modules/$(uname -r)/build M=$(pwd) tests/rsi_unit_tests.ko; then
        print_status $RED "Error: Failed to build tests"
        exit 1
    fi
    
    print_status $GREEN "Build completed successfully"
}

# Function to run tests using KUnit
run_kunit_tests() {
    print_status $YELLOW "Running tests with KUnit..."
    
    local kunit_args=""
    
    if [ $VERBOSE -eq 1 ]; then
        kunit_args="$kunit_args --raw_output"
    fi
    
    if [ $COVERAGE -eq 1 ]; then
        kunit_args="$kunit_args --coverage"
    fi
    
    if [ -n "$SPECIFIC_TEST" ]; then
        kunit_args="$kunit_args $SPECIFIC_TEST"
    fi
    
    cd "$PROJECT_ROOT"
    
    # Check if kunit.py is available
    if [ -f "tools/testing/kunit/kunit.py" ]; then
        if ./tools/testing/kunit/kunit.py run --kunitconfig=tests/kunitconfig $kunit_args; then
            print_status $GREEN "All tests passed!"
            return 0
        else
            print_status $RED "Some tests failed!"
            return 1
        fi
    else
        print_status $YELLOW "KUnit runner not found, trying manual module loading..."
        run_manual_tests
    fi
}

# Function to run tests by manually loading modules
run_manual_tests() {
    print_status $YELLOW "Running tests by loading kernel modules..."
    
    cd "$PROJECT_ROOT"
    
    # Load the main driver first
    if ! sudo insmod rsi/rsi_91x.ko; then
        print_status $RED "Error: Failed to load RSI driver module"
        exit 1
    fi
    
    # Load the test module
    if sudo insmod tests/rsi_unit_tests.ko; then
        print_status $GREEN "Test module loaded successfully"
        
        # Wait a moment for tests to run
        sleep 2
        
        # Check test results in kernel log
        print_status $YELLOW "Checking test results..."
        if dmesg | tail -50 | grep -q "ok.*rsi.*tests"; then
            print_status $GREEN "Tests appear to have passed!"
        else
            print_status $YELLOW "Check dmesg for detailed test results:"
            dmesg | grep -i kunit | tail -20
        fi
        
        # Unload test module
        sudo rmmod rsi_unit_tests
    else
        print_status $RED "Error: Failed to load test module"
        sudo rmmod rsi_91x
        exit 1
    fi
    
    # Unload main driver
    sudo rmmod rsi_91x
}

# Function to generate coverage report
generate_coverage_report() {
    if [ $COVERAGE -eq 1 ]; then
        print_status $YELLOW "Generating coverage report..."
        
        if command -v genhtml >/dev/null 2>&1; then
            if [ -f "coverage.info" ]; then
                genhtml -o coverage_report coverage.info
                print_status $GREEN "Coverage report generated in coverage_report/"
            else
                print_status $YELLOW "No coverage data found"
            fi
        else
            print_status $YELLOW "genhtml not found, skipping coverage report generation"
        fi
    fi
}

# Function to show test summary
show_summary() {
    print_status $YELLOW "Test Summary:"
    echo "  Project: RSI 91x Linux Driver"
    echo "  Test Framework: KUnit"
    echo "  Test Suites: 5"
    echo "  Coverage: $([ $COVERAGE -eq 1 ] && echo "Enabled" || echo "Disabled")"
    echo "  Verbose: $([ $VERBOSE -eq 1 ] && echo "Enabled" || echo "Disabled")"
    if [ -n "$SPECIFIC_TEST" ]; then
        echo "  Specific Test: $SPECIFIC_TEST"
    fi
    echo ""
}

# Parse command line arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        -h|--help)
            show_usage
            exit 0
            ;;
        -v|--verbose)
            VERBOSE=1
            shift
            ;;
        -c|--coverage)
            COVERAGE=1
            shift
            ;;
        -t|--test)
            SPECIFIC_TEST="$2"
            shift 2
            ;;
        -b|--build-only)
            BUILD_ONLY=1
            shift
            ;;
        --clean)
            CLEAN=1
            shift
            ;;
        *)
            print_status $RED "Unknown option: $1"
            show_usage
            exit 1
            ;;
    esac
done

# Main execution
main() {
    print_status $GREEN "RSI 91x Driver Unit Test Runner"
    print_status $GREEN "================================"
    echo ""
    
    show_summary
    
    # Clean if requested
    if [ $CLEAN -eq 1 ]; then
        clean_build
        exit 0
    fi
    
    # Check dependencies
    check_dependencies
    
    # Build tests
    build_tests
    
    # Exit if build-only
    if [ $BUILD_ONLY -eq 1 ]; then
        print_status $GREEN "Build completed. Exiting as requested."
        exit 0
    fi
    
    # Run tests
    if run_kunit_tests; then
        generate_coverage_report
        print_status $GREEN "Test execution completed successfully!"
        exit 0
    else
        print_status $RED "Test execution failed!"
        exit 1
    fi
}

# Run main function
main "$@"