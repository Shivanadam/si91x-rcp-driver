// SPDX-License-Identifier: GPL-2.0-only
/*
 * RSI 91x Unit Test Suite
 * Copyright 2023 Silicon Labs, Inc.
 */

#include <kunit/test.h>
#include <linux/module.h>
#include "rsi_main.h"
#include "rsi_common.h"

/**
 * rsi_test_suite_init() - Initialize the RSI test suite
 * @test: KUnit test context
 */
static int rsi_test_suite_init(struct kunit *test)
{
	kunit_info(test, "Initializing RSI 91x unit test suite");
	return 0;
}

/**
 * rsi_test_suite_exit() - Cleanup the RSI test suite
 * @test: KUnit test context
 */
static void rsi_test_suite_exit(struct kunit *test)
{
	kunit_info(test, "Cleaning up RSI 91x unit test suite");
}

/**
 * test_rsi_driver_version() - Test driver version information
 * @test: KUnit test context
 */
static void test_rsi_driver_version(struct kunit *test)
{
	/* Test that driver version is properly defined */
	KUNIT_EXPECT_STREQ(test, DRV_VER, "SiWT917.2.10.0.5");
	kunit_info(test, "Driver version: %s", DRV_VER);
}

/**
 * test_rsi_zone_definitions() - Test debug zone definitions
 * @test: KUnit test context
 */
static void test_rsi_zone_definitions(struct kunit *test)
{
	/* Test that debug zones are properly defined */
	KUNIT_EXPECT_EQ(test, ERR_ZONE, BIT(0));
	KUNIT_EXPECT_EQ(test, INFO_ZONE, BIT(1));
	KUNIT_EXPECT_EQ(test, INIT_ZONE, BIT(2));
	KUNIT_EXPECT_EQ(test, MGMT_TX_ZONE, BIT(3));
	KUNIT_EXPECT_EQ(test, MGMT_RX_ZONE, BIT(4));
	KUNIT_EXPECT_EQ(test, DATA_TX_ZONE, BIT(5));
	KUNIT_EXPECT_EQ(test, DATA_RX_ZONE, BIT(6));
	KUNIT_EXPECT_EQ(test, FSM_ZONE, BIT(7));
	KUNIT_EXPECT_EQ(test, ISR_ZONE, BIT(8));
	KUNIT_EXPECT_EQ(test, INT_MGMT_ZONE, BIT(9));
	KUNIT_EXPECT_EQ(test, MGMT_DEBUG_ZONE, BIT(10));
}

/**
 * test_rsi_queue_definitions() - Test queue number definitions
 * @test: KUnit test context
 */
static void test_rsi_queue_definitions(struct kunit *test)
{
	/* Test queue number definitions */
	KUNIT_EXPECT_EQ(test, RSI_COEX_Q, 0x0);
	KUNIT_EXPECT_EQ(test, RSI_ZIGB_Q, 0x1);
	KUNIT_EXPECT_EQ(test, RSI_BT_Q, 0x2);
	KUNIT_EXPECT_EQ(test, RSI_WLAN_Q, 0x3);
	KUNIT_EXPECT_EQ(test, RSI_WIFI_MGMT_Q, 0x4);
	KUNIT_EXPECT_EQ(test, RSI_WIFI_DATA_Q, 0x5);
	KUNIT_EXPECT_EQ(test, RSI_BT_MGMT_Q, 0x6);
	KUNIT_EXPECT_EQ(test, RSI_BT_DATA_Q, 0x7);
}

/**
 * test_rsi_fsm_states() - Test FSM state definitions
 * @test: KUnit test context
 */
static void test_rsi_fsm_states(struct kunit *test)
{
	/* Test FSM state definitions */
	KUNIT_EXPECT_EQ(test, FSM_FW_NOT_LOADED, 0);
	KUNIT_EXPECT_EQ(test, FSM_CARD_NOT_READY, 1);
	KUNIT_EXPECT_EQ(test, FSM_COMMON_DEV_PARAMS_SENT, 2);
	KUNIT_EXPECT_EQ(test, FSM_BOOT_PARAMS_SENT, 3);
	KUNIT_EXPECT_EQ(test, FSM_EEPROM_READ_MAC_ADDR, 4);
	KUNIT_EXPECT_EQ(test, FSM_EEPROM_READ_RF_TYPE, 5);
	KUNIT_EXPECT_EQ(test, FSM_RESET_MAC_SENT, 6);
	KUNIT_EXPECT_EQ(test, FSM_RADIO_CAPS_SENT, 7);
	KUNIT_EXPECT_EQ(test, FSM_BB_RF_PROG_SENT, 8);
	KUNIT_EXPECT_EQ(test, FSM_MAC_INIT_DONE, 9);
}

static struct kunit_case rsi_test_cases[] = {
	KUNIT_CASE(test_rsi_driver_version),
	KUNIT_CASE(test_rsi_zone_definitions),
	KUNIT_CASE(test_rsi_queue_definitions),
	KUNIT_CASE(test_rsi_fsm_states),
	{}
};

static struct kunit_suite rsi_test_suite = {
	.name = "rsi_basic_tests",
	.init = rsi_test_suite_init,
	.exit = rsi_test_suite_exit,
	.test_cases = rsi_test_cases,
};

kunit_test_suite(rsi_test_suite);