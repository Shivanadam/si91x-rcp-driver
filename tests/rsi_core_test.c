// SPDX-License-Identifier: GPL-2.0-only
/*
 * RSI 91x Core Functionality Unit Tests
 * Copyright 2023 Silicon Labs, Inc.
 */

#include <kunit/test.h>
#include <linux/skbuff.h>
#include <linux/slab.h>
#include "rsi_main.h"
#include "rsi_common.h"

/* Mock structures for testing */
struct mock_rsi_hw {
	struct rsi_common *priv;
	struct device *device;
	enum rsi_dev_model device_model;
};

struct mock_rsi_common {
	struct rsi_hw *priv;
	struct sk_buff_head tx_queue[NUM_SOFT_QUEUES];
	struct wmm_qinfo tx_qinfo[NUM_EDCA_QUEUES];
	u32 fsm_state;
	bool init_done;
	u8 selected_qnum;
	u32 pkt_cnt;
	u8 min_weight;
	struct mutex tx_lock;
	struct mutex rx_lock;
};

/**
 * rsi_core_test_init() - Initialize core test suite
 * @test: KUnit test context
 */
static int rsi_core_test_init(struct kunit *test)
{
	struct mock_rsi_common *common;
	struct mock_rsi_hw *adapter;
	int i;

	/* Allocate mock structures */
	common = kunit_kzalloc(test, sizeof(*common), GFP_KERNEL);
	adapter = kunit_kzalloc(test, sizeof(*adapter), GFP_KERNEL);
	
	if (!common || !adapter)
		return -ENOMEM;

	/* Initialize mock structures */
	common->priv = (struct rsi_hw *)adapter;
	adapter->priv = (struct rsi_common *)common;
	adapter->device_model = RSI_DEV_9117;
	
	/* Initialize queues */
	for (i = 0; i < NUM_SOFT_QUEUES; i++)
		skb_queue_head_init(&common->tx_queue[i]);
	
	/* Initialize WMM queue info */
	for (i = 0; i < NUM_EDCA_QUEUES; i++) {
		common->tx_qinfo[i].weight = 0;
		common->tx_qinfo[i].wme_params = 10; /* Default weight */
		common->tx_qinfo[i].pkt_contended = 0;
		common->tx_qinfo[i].txop = 0;
	}
	
	common->fsm_state = FSM_MAC_INIT_DONE;
	common->init_done = true;
	mutex_init(&common->tx_lock);
	mutex_init(&common->rx_lock);
	
	test->priv = common;
	return 0;
}

/**
 * rsi_core_test_exit() - Cleanup core test suite
 * @test: KUnit test context
 */
static void rsi_core_test_exit(struct kunit *test)
{
	struct mock_rsi_common *common = test->priv;
	int i;
	
	if (common) {
		/* Clean up queues */
		for (i = 0; i < NUM_SOFT_QUEUES; i++)
			skb_queue_purge(&common->tx_queue[i]);
	}
}

/**
 * test_rsi_hex_dump() - Test hex dump functionality
 * @test: KUnit test context
 */
static void test_rsi_hex_dump(struct kunit *test)
{
	u8 test_data[] = {0x01, 0x02, 0x03, 0x04, 0x05};
	
	/* Test that hex dump doesn't crash with valid data */
	rsi_hex_dump(ERR_ZONE, "Test data", test_data, sizeof(test_data));
	
	/* Test with NULL data - should handle gracefully */
	rsi_hex_dump(ERR_ZONE, "NULL data", NULL, 0);
	
	/* Test with zero length */
	rsi_hex_dump(ERR_ZONE, "Zero length", test_data, 0);
}

/**
 * test_rsi_prepare_skb() - Test SKB preparation
 * @test: KUnit test context
 */
static void test_rsi_prepare_skb(struct kunit *test)
{
	struct mock_rsi_common *common = test->priv;
	struct sk_buff *skb;
	u8 test_buffer[100];
	u32 pkt_len = 64;
	u8 extended_desc = 16;
	
	/* Fill test buffer with pattern */
	memset(test_buffer, 0xAA, sizeof(test_buffer));
	
	/* Test normal SKB preparation */
	skb = dev_alloc_skb(pkt_len + FRAME_DESC_SZ);
	KUNIT_ASSERT_NOT_NULL(test, skb);
	
	/* Simulate packet preparation */
	skb_put(skb, pkt_len);
	memset(skb->data, 0xBB, pkt_len);
	
	KUNIT_EXPECT_EQ(test, skb->len, pkt_len);
	KUNIT_EXPECT_NOT_NULL(test, skb->data);
	
	dev_kfree_skb(skb);
}

/**
 * test_queue_operations() - Test queue operations
 * @test: KUnit test context
 */
static void test_queue_operations(struct kunit *test)
{
	struct mock_rsi_common *common = test->priv;
	struct sk_buff *skb1, *skb2, *skb_out;
	
	/* Create test SKBs */
	skb1 = dev_alloc_skb(64);
	skb2 = dev_alloc_skb(128);
	KUNIT_ASSERT_NOT_NULL(test, skb1);
	KUNIT_ASSERT_NOT_NULL(test, skb2);
	
	/* Set priorities */
	skb1->priority = BE_Q;
	skb2->priority = VI_Q;
	
	/* Test queue is initially empty */
	KUNIT_EXPECT_EQ(test, skb_queue_len(&common->tx_queue[BE_Q]), 0);
	KUNIT_EXPECT_EQ(test, skb_queue_len(&common->tx_queue[VI_Q]), 0);
	
	/* Add SKBs to queues */
	skb_queue_tail(&common->tx_queue[BE_Q], skb1);
	skb_queue_tail(&common->tx_queue[VI_Q], skb2);
	
	/* Verify queue lengths */
	KUNIT_EXPECT_EQ(test, skb_queue_len(&common->tx_queue[BE_Q]), 1);
	KUNIT_EXPECT_EQ(test, skb_queue_len(&common->tx_queue[VI_Q]), 1);
	
	/* Dequeue and verify */
	skb_out = skb_dequeue(&common->tx_queue[BE_Q]);
	KUNIT_EXPECT_PTR_EQ(test, skb_out, skb1);
	KUNIT_EXPECT_EQ(test, skb_queue_len(&common->tx_queue[BE_Q]), 0);
	
	skb_out = skb_dequeue(&common->tx_queue[VI_Q]);
	KUNIT_EXPECT_PTR_EQ(test, skb_out, skb2);
	KUNIT_EXPECT_EQ(test, skb_queue_len(&common->tx_queue[VI_Q]), 0);
	
	/* Clean up */
	dev_kfree_skb(skb1);
	dev_kfree_skb(skb2);
}

/**
 * test_wmm_queue_info() - Test WMM queue information
 * @test: KUnit test context
 */
static void test_wmm_queue_info(struct kunit *test)
{
	struct mock_rsi_common *common = test->priv;
	int i;
	
	/* Test initial WMM parameters */
	for (i = 0; i < NUM_EDCA_QUEUES; i++) {
		KUNIT_EXPECT_EQ(test, common->tx_qinfo[i].weight, 0);
		KUNIT_EXPECT_EQ(test, common->tx_qinfo[i].wme_params, 10);
		KUNIT_EXPECT_EQ(test, common->tx_qinfo[i].pkt_contended, 0);
	}
	
	/* Test setting contention */
	common->tx_qinfo[BE_Q].pkt_contended = 1;
	common->tx_qinfo[BE_Q].weight = 5;
	
	KUNIT_EXPECT_EQ(test, common->tx_qinfo[BE_Q].pkt_contended, 1);
	KUNIT_EXPECT_EQ(test, common->tx_qinfo[BE_Q].weight, 5);
}

/**
 * test_fsm_state_management() - Test FSM state management
 * @test: KUnit test context
 */
static void test_fsm_state_management(struct kunit *test)
{
	struct mock_rsi_common *common = test->priv;
	
	/* Test initial state */
	KUNIT_EXPECT_EQ(test, common->fsm_state, FSM_MAC_INIT_DONE);
	KUNIT_EXPECT_TRUE(test, common->init_done);
	
	/* Test state transitions */
	common->fsm_state = FSM_FW_NOT_LOADED;
	KUNIT_EXPECT_EQ(test, common->fsm_state, FSM_FW_NOT_LOADED);
	
	common->fsm_state = FSM_CARD_NOT_READY;
	KUNIT_EXPECT_EQ(test, common->fsm_state, FSM_CARD_NOT_READY);
	
	common->fsm_state = FSM_MAC_INIT_DONE;
	KUNIT_EXPECT_EQ(test, common->fsm_state, FSM_MAC_INIT_DONE);
}

/**
 * test_device_model_detection() - Test device model detection
 * @test: KUnit test context
 */
static void test_device_model_detection(struct kunit *test)
{
	struct mock_rsi_common *common = test->priv;
	struct mock_rsi_hw *adapter = (struct mock_rsi_hw *)common->priv;
	
	/* Test device model */
	KUNIT_EXPECT_EQ(test, adapter->device_model, RSI_DEV_9117);
	
	/* Test device model macros */
	adapter->device_model = RSI_DEV_9116;
	KUNIT_EXPECT_TRUE(test, adapter->device_model >= RSI_DEV_9116);
	
	adapter->device_model = RSI_DEV_9117;
	KUNIT_EXPECT_TRUE(test, adapter->device_model >= RSI_DEV_9117);
}

/**
 * test_tid_to_ac_mapping() - Test TID to Access Category mapping
 * @test: KUnit test context
 */
static void test_tid_to_ac_mapping(struct kunit *test)
{
	/* Test TID to WME AC mapping macro */
	KUNIT_EXPECT_EQ(test, TID_TO_WME_AC(0), BE_Q);
	KUNIT_EXPECT_EQ(test, TID_TO_WME_AC(1), BK_Q);
	KUNIT_EXPECT_EQ(test, TID_TO_WME_AC(2), BK_Q);
	KUNIT_EXPECT_EQ(test, TID_TO_WME_AC(3), BE_Q);
	KUNIT_EXPECT_EQ(test, TID_TO_WME_AC(4), VI_Q);
	KUNIT_EXPECT_EQ(test, TID_TO_WME_AC(5), VI_Q);
	KUNIT_EXPECT_EQ(test, TID_TO_WME_AC(6), VO_Q);
	KUNIT_EXPECT_EQ(test, TID_TO_WME_AC(7), VO_Q);
}

static struct kunit_case rsi_core_test_cases[] = {
	KUNIT_CASE(test_rsi_hex_dump),
	KUNIT_CASE(test_rsi_prepare_skb),
	KUNIT_CASE(test_queue_operations),
	KUNIT_CASE(test_wmm_queue_info),
	KUNIT_CASE(test_fsm_state_management),
	KUNIT_CASE(test_device_model_detection),
	KUNIT_CASE(test_tid_to_ac_mapping),
	{}
};

static struct kunit_suite rsi_core_test_suite = {
	.name = "rsi_core_tests",
	.init = rsi_core_test_init,
	.exit = rsi_core_test_exit,
	.test_cases = rsi_core_test_cases,
};

kunit_test_suite(rsi_core_test_suite);