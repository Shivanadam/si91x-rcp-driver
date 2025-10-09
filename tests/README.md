# RSI 91x Linux Driver Unit Tests

This directory contains comprehensive unit tests for the RSI 91x wireless driver using the Linux kernel's KUnit testing framework.

## Overview

The test suite is organized into several modules:

- **rsi_test_suite.c**: Basic driver tests and constants validation
- **rsi_core_test.c**: Core functionality tests (packet processing, queues, FSM)
- **rsi_mac80211_test.c**: MAC80211 interface tests
- **rsi_mgmt_test.c**: Management frame processing tests
- **rsi_hal_test.c**: Hardware Abstraction Layer tests

## Test Categories

### Basic Tests (`rsi_test_suite.c`)
- Driver version validation
- Debug zone definitions
- Queue number definitions
- FSM state definitions

### Core Tests (`rsi_core_test.c`)
- SKB preparation and handling
- Queue operations (enqueue/dequeue)
- WMM queue information management
- FSM state management
- Device model detection
- TID to Access Category mapping

### MAC80211 Tests (`rsi_mac80211_test.c`)
- IEEE 802.11 frame type detection
- VIF (Virtual Interface) type handling
- MAC address operations
- QoS handling
- Frame classification

### Management Tests (`rsi_mgmt_test.c`)
- Management frame header construction
- Beacon frame structure
- Association/Authentication frames
- Probe request/response frames
- Action frames
- Sequence number handling
- Capability information

### HAL Tests (`rsi_hal_test.c`)
- Frame descriptor validation
- Queue water marks
- Hardware queue definitions
- DMA alignment
- Host interface operations
- Device model constants
- Version information structures

## Building and Running Tests

### Prerequisites
- Linux kernel with KUnit support (CONFIG_KUNIT=y)
- RSI driver source code
- Kernel build environment

### Configuration
Add the following to your kernel configuration:

```
CONFIG_KUNIT=y
CONFIG_RSI_91X=m
CONFIG_RSI_UNIT_TESTS=m
CONFIG_RSI_UNIT_TESTS_CORE=y
CONFIG_RSI_UNIT_TESTS_MAC80211=y
CONFIG_RSI_UNIT_TESTS_MGMT=y
CONFIG_RSI_UNIT_TESTS_HAL=y
```

### Building
```bash
# Build the driver and tests
make -C /lib/modules/$(uname -r)/build M=$(PWD) modules

# Or build specific test modules
make -C /lib/modules/$(uname -r)/build M=$(PWD) tests/rsi_unit_tests.ko
```

### Running Tests

#### Using KUnit Test Runner
```bash
# Run all RSI tests
./tools/testing/kunit/kunit.py run --kunitconfig=tests/kunitconfig

# Run specific test suite
./tools/testing/kunit/kunit.py run --kunitconfig=tests/kunitconfig rsi_core_tests

# Run with verbose output
./tools/testing/kunit/kunit.py run --kunitconfig=tests/kunitconfig --raw_output
```

#### Manual Module Loading
```bash
# Load test module
sudo insmod tests/rsi_unit_tests.ko

# Check test results in kernel log
dmesg | grep -i kunit

# Unload test module
sudo rmmod rsi_unit_tests
```

## Test Results Interpretation

### Success Output
```
[    0.000000] TAP version 14
[    0.000000] 1..4
[    0.000000] # Subtest: rsi_basic_tests
[    0.000000] 1..4
[    0.000000] ok 1 - test_rsi_driver_version
[    0.000000] ok 2 - test_rsi_zone_definitions
[    0.000000] ok 3 - test_rsi_queue_definitions
[    0.000000] ok 4 - test_rsi_fsm_states
[    0.000000] ok 1 - rsi_basic_tests
```

### Failure Output
```
[    0.000000] # test_rsi_driver_version: EXPECTATION FAILED at tests/rsi_test_suite.c:42
[    0.000000] # test_rsi_driver_version: Expected DRV_VER == "SiWT917.2.10.0.5", but
[    0.000000] # test_rsi_driver_version:     DRV_VER == "SiWT917.2.10.0.4"
[    0.000000] not ok 1 - test_rsi_driver_version
```

## Adding New Tests

### Creating a New Test Case
```c
static void test_new_functionality(struct kunit *test)
{
    /* Setup test data */
    int expected = 42;
    int actual = function_under_test();
    
    /* Assertions */
    KUNIT_EXPECT_EQ(test, actual, expected);
    KUNIT_EXPECT_NOT_NULL(test, some_pointer);
    KUNIT_EXPECT_TRUE(test, some_condition);
}

/* Add to test cases array */
static struct kunit_case test_cases[] = {
    KUNIT_CASE(test_new_functionality),
    {}
};
```

### Common KUnit Assertions
- `KUNIT_EXPECT_EQ(test, actual, expected)` - Values equal
- `KUNIT_EXPECT_NE(test, actual, expected)` - Values not equal
- `KUNIT_EXPECT_LT(test, left, right)` - Left less than right
- `KUNIT_EXPECT_GT(test, left, right)` - Left greater than right
- `KUNIT_EXPECT_TRUE(test, condition)` - Condition is true
- `KUNIT_EXPECT_FALSE(test, condition)` - Condition is false
- `KUNIT_EXPECT_NULL(test, ptr)` - Pointer is NULL
- `KUNIT_EXPECT_NOT_NULL(test, ptr)` - Pointer is not NULL
- `KUNIT_EXPECT_STREQ(test, actual, expected)` - Strings equal
- `KUNIT_EXPECT_PTR_EQ(test, actual, expected)` - Pointers equal

### Test Initialization and Cleanup
```c
static int test_init(struct kunit *test)
{
    /* Allocate test resources */
    test->priv = kunit_kzalloc(test, sizeof(struct test_data), GFP_KERNEL);
    return test->priv ? 0 : -ENOMEM;
}

static void test_exit(struct kunit *test)
{
    /* Cleanup handled automatically by KUnit */
}
```

## Mock Objects and Stubs

The tests use mock objects to isolate the code under test:

- Mock hardware adapters
- Mock network interfaces
- Mock SKB structures
- Mock host interface operations

This allows testing driver logic without requiring actual hardware.

## Continuous Integration

These tests can be integrated into CI/CD pipelines:

```bash
#!/bin/bash
# CI test script
set -e

# Build tests
make -C /lib/modules/$(uname -r)/build M=$(PWD) tests/

# Run tests
./tools/testing/kunit/kunit.py run --kunitconfig=tests/kunitconfig

# Check for failures
if [ $? -ne 0 ]; then
    echo "Unit tests failed!"
    exit 1
fi

echo "All unit tests passed!"
```

## Coverage Analysis

To analyze test coverage:

```bash
# Build with coverage
make KCOV=1 -C /lib/modules/$(uname -r)/build M=$(PWD) tests/

# Run tests and collect coverage
./tools/testing/kunit/kunit.py run --kunitconfig=tests/kunitconfig --coverage

# Generate coverage report
genhtml -o coverage_report coverage.info
```

## Debugging Tests

### Verbose Output
```bash
./tools/testing/kunit/kunit.py run --raw_output --kunitconfig=tests/kunitconfig
```

### GDB Debugging
```bash
# Run kernel with KUnit in GDB
gdb vmlinux
(gdb) target remote :1234
(gdb) break test_function_name
(gdb) continue
```

### Print Debugging
```c
static void test_debug_example(struct kunit *test)
{
    int value = get_test_value();
    kunit_info(test, "Debug: value = %d", value);
    KUNIT_EXPECT_EQ(test, value, 42);
}
```

## Best Practices

1. **Test Isolation**: Each test should be independent
2. **Clear Naming**: Use descriptive test function names
3. **Single Responsibility**: Each test should verify one thing
4. **Mock External Dependencies**: Use mocks for hardware, network, etc.
5. **Error Cases**: Test both success and failure paths
6. **Boundary Conditions**: Test edge cases and limits
7. **Documentation**: Comment complex test logic
8. **Cleanup**: Ensure proper resource cleanup

## Contributing

When adding new tests:

1. Follow the existing code style
2. Add tests for new functionality
3. Update this README if needed
4. Ensure all tests pass
5. Add appropriate error handling
6. Include both positive and negative test cases