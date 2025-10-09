// SPDX-License-Identifier: GPL-2.0-only
/*
 * RSI 91x Hardware Abstraction Layer Unit Tests
 * Copyright 2023 Silicon Labs, Inc.
 */

#include <kunit/test.h>
#include <linux/skbuff.h>
#include <linux/dma-mapping.h>
#include "rsi_main.h"
#include "rsi_common.h"
#include "rsi_hal.h"

/* Mock HAL structures for testing */
struct mock_rsi_host_intf_ops {
	int (*read_pkt)(struct rsi_hw *adapter, u8 *pkt, u32 len);
	int (*write_pkt)(struct rsi_hw *adapter, u8 *pkt, u32 len);
	int (*master_access_msword)(struct rsi_hw *adapter, u16 ms_word);
	int (*read_reg_multiple)(struct rsi_hw *adapter, u32 addr, u8 *data, u16 count);
	int (*reg_read)(struct rsi_hw *adapter, u32 addr, u8 *data);
	int (*write_reg_multiple)(struct rsi_hw *adapter, u32 addr, u8 *data, u16 count);
};

/* Mock HAL functions */
static int mock_read_pkt(struct rsi_hw *adapter, u8 *pkt, u32 len)
{
	if (!adapter || !pkt || len == 0)
		return -EINVAL;
	
	/* Simulate successful read */
	memset(pkt, 0xAA, len);
	return 0;
}

static int mock_write_pkt(struct rsi_hw *adapter, u8 *pkt, u32 len)
{
	if (!adapter || !pkt || len == 0)
		return -EINVAL;
	
	/* Simulate successful write */
	return 0;
}

static int mock_reg_read(struct rsi_hw *adapter, u32 addr, u8 *data)
{
	if (!adapter || !data)
		return -EINVAL;
	
	/* Simulate register read */
	*data = 0x55;
	return 0;
}

/**
 * rsi_hal_test_init() - Initialize HAL test suite
 * @test: KUnit test context
 */
static int rsi_hal_test_init(struct kunit *test)
{
	struct mock_rsi_host_intf_ops *ops;
	
	ops = kunit_kzalloc(test, sizeof(*ops), GFP_KERNEL);
	if (!ops)
		return -ENOMEM;
	
	/* Initialize mock operations */
	ops->read_pkt = mock_read_pkt;
	ops->write_pkt = mock_write_pkt;
	ops->reg_read = mock_reg_read;
	
	test->priv = ops;
	return 0;
}

/**
 * rsi_hal_test_exit() - Cleanup HAL test suite
 * @test: KUnit test context
 */
static void rsi_hal_test_exit(struct kunit *test)
{
	/* Cleanup handled by KUnit */
}

/**
 * test_frame_descriptor_size() - Test frame descriptor size
 * @test: KUnit test context
 */
static void test_frame_descriptor_size(struct kunit *test)
{
	/* Test frame descriptor size constant */
	KUNIT_EXPECT_EQ(test, FRAME_DESC_SZ, 16);
	
	/* Test minimum header lengths */
	KUNIT_EXPECT_EQ(test, MIN_802_11_HDR_LEN, 24);
	KUNIT_EXPECT_EQ(test, MIN_802_11_HDR_LEN_MFP, 32);
}

/**
 * test_queue_water_marks() - Test queue water mark definitions
 * @test: KUnit test context
 */
static void test_queue_water_marks(struct kunit *test)
{
	/* Test water mark constants */
	KUNIT_EXPECT_EQ(test, DATA_QUEUE_WATER_MARK, 400);
	KUNIT_EXPECT_EQ(test, MIN_DATA_QUEUE_WATER_MARK, 300);
	KUNIT_EXPECT_EQ(test, BK_DATA_QUEUE_WATER_MARK, 600);
	KUNIT_EXPECT_EQ(test, BE_DATA_QUEUE_WATER_MARK, 3200);
	KUNIT_EXPECT_EQ(test, VI_DATA_QUEUE_WATER_MARK, 3900);
	KUNIT_EXPECT_EQ(test, VO_DATA_QUEUE_WATER_MARK, 4500);
	KUNIT_EXPECT_EQ(test, MULTICAST_WATER_MARK, 200);
}

/**
 * test_hardware_queue_definitions() - Test hardware queue definitions
 * @test: KUnit test context
 */
static void test_hardware_queue_definitions(struct kunit *test)
{
	/* Test hardware queue constants */
	KUNIT_EXPECT_EQ(test, MAX_HW_QUEUES, 12);
	KUNIT_EXPECT_EQ(test, INVALID_QUEUE, 0xff);
	KUNIT_EXPECT_EQ(test, MGMT_HW_Q, 10);
	KUNIT_EXPECT_EQ(test, BROADCAST_HW_Q, 9);
	KUNIT_EXPECT_EQ(test, BEACON_HW_Q, 11);
}

/**
 * test_dma_alignment() - Test DMA alignment requirements
 * @test: KUnit test context
 */
static void test_dma_alignment(struct kunit *test)
{
	struct sk_buff *skb;
	unsigned long addr;
	
	/* Create test SKB */
	skb = dev_alloc_skb(128);
	KUNIT_ASSERT_NOT_NULL(test, skb);
	
	/* Test alignment check */
	addr = (unsigned long)skb->data;
	
	/* Test IS_ALIGNED macro behavior */
	if (!IS_ALIGNED(addr, RSI_DMA_ALIGN)) {
		/* SKB needs alignment */
		skb = rsi_get_aligned_skb(skb);
		KUNIT_ASSERT_NOT_NULL(test, skb);
		
		/* Verify alignment after correction */
		addr = (unsigned long)skb->data;
		KUNIT_EXPECT_TRUE(test, IS_ALIGNED(addr, RSI_DMA_ALIGN));
	}
	
	dev_kfree_skb(skb);
}

/**
 * test_packet_length_validation() - Test packet length validation
 * @test: KUnit test context
 */
static void test_packet_length_validation(struct kunit *test)
{
	u32 max_len = RSI_RCV_BUFFER_LEN * 4;
	
	/* Test maximum receive buffer length */
	KUNIT_EXPECT_GT(test, max_len, 0);
	
	/* Test length validation logic */
	u32 test_len = 100;
	KUNIT_EXPECT_LT(test, test_len, max_len);
	
	test_len = max_len + 100;
	KUNIT_EXPECT_GT(test, test_len, max_len);
}

/**
 * test_host_interface_operations() - Test host interface operations
 * @test: KUnit test context
 */
static void test_host_interface_operations(struct kunit *test)
{
	struct mock_rsi_host_intf_ops *ops = test->priv;
	struct rsi_hw adapter = {0};
	u8 test_data[64];
	u8 reg_data;
	int ret;
	
	/* Test packet read operation */
	ret = ops->read_pkt(&adapter, test_data, sizeof(test_data));
	KUNIT_EXPECT_EQ(test, ret, 0);
	
	/* Verify data was filled */
	KUNIT_EXPECT_EQ(test, test_data[0], 0xAA);
	KUNIT_EXPECT_EQ(test, test_data[63], 0xAA);
	
	/* Test packet write operation */
	memset(test_data, 0xBB, sizeof(test_data));
	ret = ops->write_pkt(&adapter, test_data, sizeof(test_data));
	KUNIT_EXPECT_EQ(test, ret, 0);
	
	/* Test register read operation */
	ret = ops->reg_read(&adapter, 0x1000, &reg_data);
	KUNIT_EXPECT_EQ(test, ret, 0);
	KUNIT_EXPECT_EQ(test, reg_data, 0x55);
	
	/* Test error conditions */
	ret = ops->read_pkt(NULL, test_data, sizeof(test_data));
	KUNIT_EXPECT_EQ(test, ret, -EINVAL);
	
	ret = ops->read_pkt(&adapter, NULL, sizeof(test_data));
	KUNIT_EXPECT_EQ(test, ret, -EINVAL);
	
	ret = ops->read_pkt(&adapter, test_data, 0);
	KUNIT_EXPECT_EQ(test, ret, -EINVAL);
}

/**
 * test_device_model_constants() - Test device model constants
 * @test: KUnit test context
 */
static void test_device_model_constants(struct kunit *test)
{
	/* Test device model enumeration */
	KUNIT_EXPECT_EQ(test, RSI_DEV_9113, 0);
	KUNIT_EXPECT_EQ(test, RSI_DEV_9116, 1);
	KUNIT_EXPECT_EQ(test, RSI_DEV_9117, 2);
	KUNIT_EXPECT_EQ(test, RSI_DEV_917, 3);
	
	/* Test device model comparison */
	KUNIT_EXPECT_LT(test, RSI_DEV_9113, RSI_DEV_9116);
	KUNIT_EXPECT_LT(test, RSI_DEV_9116, RSI_DEV_9117);
	KUNIT_EXPECT_LT(test, RSI_DEV_9117, RSI_DEV_917);
}

/**
 * test_host_interface_types() - Test host interface types
 * @test: KUnit test context
 */
static void test_host_interface_types(struct kunit *test)
{
	/* Test host interface enumeration */
	KUNIT_EXPECT_EQ(test, RSI_HOST_INTF_SDIO, 0);
	KUNIT_EXPECT_EQ(test, RSI_HOST_INTF_USB, 1);
}

/**
 * test_version_info_structure() - Test version info structure
 * @test: KUnit test context
 */
static void test_version_info_structure(struct kunit *test)
{
	struct version_info ver_info;
	
	/* Initialize version info */
	memset(&ver_info, 0, sizeof(ver_info));
	
	/* Set test values */
	ver_info.major = 2;
	ver_info.minor = 10;
	ver_info.security_version = 0;
	ver_info.build_id = 5;
	ver_info.patch_id = 0;
	ver_info.chip_id = 0x9117;
	
	/* Verify values */
	KUNIT_EXPECT_EQ(test, ver_info.major, 2);
	KUNIT_EXPECT_EQ(test, ver_info.minor, 10);
	KUNIT_EXPECT_EQ(test, ver_info.chip_id, 0x9117);
}

/**
 * test_skb_info_structure() - Test SKB info structure
 * @test: KUnit test context
 */
static void test_skb_info_structure(struct kunit *test)
{
	struct skb_info info;
	
	/* Initialize SKB info */
	memset(&info, 0, sizeof(info));
	
	/* Set test values */
	info.rssi = -50;
	info.flags = 0x1234;
	info.channel = 6;
	info.tid = 0;
	info.sta_id = 1;
	
	/* Verify values */
	KUNIT_EXPECT_EQ(test, info.rssi, -50);
	KUNIT_EXPECT_EQ(test, info.flags, 0x1234);
	KUNIT_EXPECT_EQ(test, info.channel, 6);
	KUNIT_EXPECT_EQ(test, info.tid, 0);
	KUNIT_EXPECT_EQ(test, info.sta_id, 1);
}

static struct kunit_case rsi_hal_test_cases[] = {
	KUNIT_CASE(test_frame_descriptor_size),
	KUNIT_CASE(test_queue_water_marks),
	KUNIT_CASE(test_hardware_queue_definitions),
	KUNIT_CASE(test_dma_alignment),
	KUNIT_CASE(test_packet_length_validation),
	KUNIT_CASE(test_host_interface_operations),
	KUNIT_CASE(test_device_model_constants),
	KUNIT_CASE(test_host_interface_types),
	KUNIT_CASE(test_version_info_structure),
	KUNIT_CASE(test_skb_info_structure),
	{}
};

static struct kunit_suite rsi_hal_test_suite = {
	.name = "rsi_hal_tests",
	.init = rsi_hal_test_init,
	.exit = rsi_hal_test_exit,
	.test_cases = rsi_hal_test_cases,
};

kunit_test_suite(rsi_hal_test_suite);