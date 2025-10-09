# SPDX-License-Identifier: GPL-2.0-only

# RSI 91x Unit Tests Makefile

obj-$(CONFIG_RSI_UNIT_TESTS) += rsi_unit_tests.o

rsi_unit_tests-y := rsi_test_suite.o

rsi_unit_tests-$(CONFIG_RSI_UNIT_TESTS_CORE) += rsi_core_test.o
rsi_unit_tests-$(CONFIG_RSI_UNIT_TESTS_MAC80211) += rsi_mac80211_test.o
rsi_unit_tests-$(CONFIG_RSI_UNIT_TESTS_MGMT) += rsi_mgmt_test.o
rsi_unit_tests-$(CONFIG_RSI_UNIT_TESTS_HAL) += rsi_hal_test.o

# Include paths for RSI driver headers
ccflags-y += -I$(src)/../rsi
ccflags-y += -I$(src)/../include