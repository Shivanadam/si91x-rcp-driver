// SPDX-License-Identifier: GPL-2.0-only
/*
 * RSI 91x Management Frame Unit Tests
 * Copyright 2023 Silicon Labs, Inc.
 */

#include <kunit/test.h>
#include <linux/ieee80211.h>
#include <linux/etherdevice.h>
#include "rsi_main.h"
#include "rsi_common.h"

/* Mock management frame structures */
struct mock_mgmt_frame {
	struct ieee80211_hdr hdr;
	u8 payload[256];
};

struct mock_beacon_frame {
	struct ieee80211_hdr hdr;
	__le64 timestamp;
	__le16 beacon_interval;
	__le16 capability;
	u8 variable[0];
};

/**
 * rsi_mgmt_test_init() - Initialize management test suite
 * @test: KUnit test context
 */
static int rsi_mgmt_test_init(struct kunit *test)
{
	kunit_info(test, "Initializing RSI management frame tests");
	return 0;
}

/**
 * rsi_mgmt_test_exit() - Cleanup management test suite
 * @test: KUnit test context
 */
static void rsi_mgmt_test_exit(struct kunit *test)
{
	kunit_info(test, "Cleaning up RSI management frame tests");
}

/**
 * test_mgmt_frame_header() - Test management frame header construction
 * @test: KUnit test context
 */
static void test_mgmt_frame_header(struct kunit *test)
{
	struct ieee80211_hdr hdr;
	u8 bssid[ETH_ALEN] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55};
	u8 sta_addr[ETH_ALEN] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
	
	/* Clear header */
	memset(&hdr, 0, sizeof(hdr));
	
	/* Set frame control for beacon */
	hdr.frame_control = cpu_to_le16(IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_BEACON);
	
	/* Set addresses */
	memcpy(hdr.addr1, eth_broadcast_addr, ETH_ALEN);  /* DA: broadcast */
	memcpy(hdr.addr2, bssid, ETH_ALEN);               /* SA: BSSID */
	memcpy(hdr.addr3, bssid, ETH_ALEN);               /* BSSID */
	
	/* Verify frame control */
	KUNIT_EXPECT_TRUE(test, ieee80211_is_beacon(hdr.frame_control));
	KUNIT_EXPECT_TRUE(test, ieee80211_is_mgmt(hdr.frame_control));
	
	/* Verify addresses */
	KUNIT_EXPECT_TRUE(test, is_broadcast_ether_addr(hdr.addr1));
	KUNIT_EXPECT_EQ(test, memcmp(hdr.addr2, bssid, ETH_ALEN), 0);
	KUNIT_EXPECT_EQ(test, memcmp(hdr.addr3, bssid, ETH_ALEN), 0);
}

/**
 * test_beacon_frame_structure() - Test beacon frame structure
 * @test: KUnit test context
 */
static void test_beacon_frame_structure(struct kunit *test)
{
	struct mock_beacon_frame *beacon;
	u64 timestamp = 0x123456789ABCDEF0ULL;
	u16 beacon_interval = 100;  /* 100 TU */
	u16 capability = 0x1234;
	
	beacon = kunit_kzalloc(test, sizeof(*beacon), GFP_KERNEL);
	KUNIT_ASSERT_NOT_NULL(test, beacon);
	
	/* Set frame control */
	beacon->hdr.frame_control = cpu_to_le16(IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_BEACON);
	
	/* Set beacon fields */
	beacon->timestamp = cpu_to_le64(timestamp);
	beacon->beacon_interval = cpu_to_le16(beacon_interval);
	beacon->capability = cpu_to_le16(capability);
	
	/* Verify beacon fields */
	KUNIT_EXPECT_EQ(test, le64_to_cpu(beacon->timestamp), timestamp);
	KUNIT_EXPECT_EQ(test, le16_to_cpu(beacon->beacon_interval), beacon_interval);
	KUNIT_EXPECT_EQ(test, le16_to_cpu(beacon->capability), capability);
	
	/* Verify frame type */
	KUNIT_EXPECT_TRUE(test, ieee80211_is_beacon(beacon->hdr.frame_control));
}

/**
 * test_association_request_frame() - Test association request frame
 * @test: KUnit test context
 */
static void test_association_request_frame(struct kunit *test)
{
	struct ieee80211_hdr hdr;
	u8 ap_addr[ETH_ALEN] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55};
	u8 sta_addr[ETH_ALEN] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
	
	/* Clear header */
	memset(&hdr, 0, sizeof(hdr));
	
	/* Set frame control for association request */
	hdr.frame_control = cpu_to_le16(IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_ASSOC_REQ);
	
	/* Set addresses for association request */
	memcpy(hdr.addr1, ap_addr, ETH_ALEN);   /* DA: AP */
	memcpy(hdr.addr2, sta_addr, ETH_ALEN);  /* SA: STA */
	memcpy(hdr.addr3, ap_addr, ETH_ALEN);   /* BSSID: AP */
	
	/* Verify frame type */
	KUNIT_EXPECT_TRUE(test, ieee80211_is_assoc_req(hdr.frame_control));
	KUNIT_EXPECT_TRUE(test, ieee80211_is_mgmt(hdr.frame_control));
	
	/* Verify addresses */
	KUNIT_EXPECT_EQ(test, memcmp(hdr.addr1, ap_addr, ETH_ALEN), 0);
	KUNIT_EXPECT_EQ(test, memcmp(hdr.addr2, sta_addr, ETH_ALEN), 0);
	KUNIT_EXPECT_EQ(test, memcmp(hdr.addr3, ap_addr, ETH_ALEN), 0);
}

/**
 * test_authentication_frame() - Test authentication frame
 * @test: KUnit test context
 */
static void test_authentication_frame(struct kunit *test)
{
	struct ieee80211_hdr hdr;
	u8 ap_addr[ETH_ALEN] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55};
	u8 sta_addr[ETH_ALEN] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
	
	/* Clear header */
	memset(&hdr, 0, sizeof(hdr));
	
	/* Set frame control for authentication */
	hdr.frame_control = cpu_to_le16(IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_AUTH);
	
	/* Set addresses */
	memcpy(hdr.addr1, ap_addr, ETH_ALEN);   /* DA: AP */
	memcpy(hdr.addr2, sta_addr, ETH_ALEN);  /* SA: STA */
	memcpy(hdr.addr3, ap_addr, ETH_ALEN);   /* BSSID: AP */
	
	/* Verify frame type */
	KUNIT_EXPECT_TRUE(test, ieee80211_is_auth(hdr.frame_control));
	KUNIT_EXPECT_TRUE(test, ieee80211_is_mgmt(hdr.frame_control));
}

/**
 * test_probe_request_frame() - Test probe request frame
 * @test: KUnit test context
 */
static void test_probe_request_frame(struct kunit *test)
{
	struct ieee80211_hdr hdr;
	u8 sta_addr[ETH_ALEN] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
	
	/* Clear header */
	memset(&hdr, 0, sizeof(hdr));
	
	/* Set frame control for probe request */
	hdr.frame_control = cpu_to_le16(IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_PROBE_REQ);
	
	/* Set addresses for probe request */
	memcpy(hdr.addr1, eth_broadcast_addr, ETH_ALEN);  /* DA: broadcast */
	memcpy(hdr.addr2, sta_addr, ETH_ALEN);            /* SA: STA */
	memcpy(hdr.addr3, eth_broadcast_addr, ETH_ALEN);  /* BSSID: broadcast */
	
	/* Verify frame type */
	KUNIT_EXPECT_TRUE(test, ieee80211_is_probe_req(hdr.frame_control));
	KUNIT_EXPECT_TRUE(test, ieee80211_is_mgmt(hdr.frame_control));
	
	/* Verify broadcast addresses */
	KUNIT_EXPECT_TRUE(test, is_broadcast_ether_addr(hdr.addr1));
	KUNIT_EXPECT_TRUE(test, is_broadcast_ether_addr(hdr.addr3));
}

/**
 * test_deauth_frame() - Test deauthentication frame
 * @test: KUnit test context
 */
static void test_deauth_frame(struct kunit *test)
{
	struct ieee80211_hdr hdr;
	u8 ap_addr[ETH_ALEN] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55};
	u8 sta_addr[ETH_ALEN] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
	
	/* Clear header */
	memset(&hdr, 0, sizeof(hdr));
	
	/* Set frame control for deauthentication */
	hdr.frame_control = cpu_to_le16(IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_DEAUTH);
	
	/* Set addresses */
	memcpy(hdr.addr1, sta_addr, ETH_ALEN);  /* DA: STA */
	memcpy(hdr.addr2, ap_addr, ETH_ALEN);   /* SA: AP */
	memcpy(hdr.addr3, ap_addr, ETH_ALEN);   /* BSSID: AP */
	
	/* Verify frame type */
	KUNIT_EXPECT_TRUE(test, ieee80211_is_deauth(hdr.frame_control));
	KUNIT_EXPECT_TRUE(test, ieee80211_is_mgmt(hdr.frame_control));
}

/**
 * test_action_frame() - Test action frame
 * @test: KUnit test context
 */
static void test_action_frame(struct kunit *test)
{
	struct ieee80211_hdr hdr;
	u8 ap_addr[ETH_ALEN] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55};
	u8 sta_addr[ETH_ALEN] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
	
	/* Clear header */
	memset(&hdr, 0, sizeof(hdr));
	
	/* Set frame control for action frame */
	hdr.frame_control = cpu_to_le16(IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_ACTION);
	
	/* Set addresses */
	memcpy(hdr.addr1, ap_addr, ETH_ALEN);   /* DA: AP */
	memcpy(hdr.addr2, sta_addr, ETH_ALEN);  /* SA: STA */
	memcpy(hdr.addr3, ap_addr, ETH_ALEN);   /* BSSID: AP */
	
	/* Verify frame type */
	KUNIT_EXPECT_TRUE(test, ieee80211_is_action(hdr.frame_control));
	KUNIT_EXPECT_TRUE(test, ieee80211_is_mgmt(hdr.frame_control));
}

/**
 * test_frame_sequence_numbers() - Test frame sequence number handling
 * @test: KUnit test context
 */
static void test_frame_sequence_numbers(struct kunit *test)
{
	struct ieee80211_hdr hdr;
	u16 seq_num, frag_num;
	__le16 seq_ctrl;
	
	/* Test sequence number encoding/decoding */
	for (seq_num = 0; seq_num < 4096; seq_num += 100) {
		for (frag_num = 0; frag_num < 16; frag_num++) {
			/* Encode sequence control */
			seq_ctrl = cpu_to_le16((seq_num << 4) | frag_num);
			hdr.seq_ctrl = seq_ctrl;
			
			/* Decode and verify */
			KUNIT_EXPECT_EQ(test, (le16_to_cpu(hdr.seq_ctrl) >> 4) & 0xFFF, seq_num);
			KUNIT_EXPECT_EQ(test, le16_to_cpu(hdr.seq_ctrl) & 0xF, frag_num);
		}
	}
}

/**
 * test_capability_information() - Test capability information field
 * @test: KUnit test context
 */
static void test_capability_information(struct kunit *test)
{
	u16 capability = 0;
	
	/* Test individual capability bits */
	capability |= WLAN_CAPABILITY_ESS;
	KUNIT_EXPECT_TRUE(test, capability & WLAN_CAPABILITY_ESS);
	
	capability |= WLAN_CAPABILITY_PRIVACY;
	KUNIT_EXPECT_TRUE(test, capability & WLAN_CAPABILITY_PRIVACY);
	
	capability |= WLAN_CAPABILITY_SHORT_PREAMBLE;
	KUNIT_EXPECT_TRUE(test, capability & WLAN_CAPABILITY_SHORT_PREAMBLE);
	
	capability |= WLAN_CAPABILITY_SHORT_SLOT_TIME;
	KUNIT_EXPECT_TRUE(test, capability & WLAN_CAPABILITY_SHORT_SLOT_TIME);
	
	/* Test combined capabilities */
	KUNIT_EXPECT_TRUE(test, capability & (WLAN_CAPABILITY_ESS | WLAN_CAPABILITY_PRIVACY));
}

static struct kunit_case rsi_mgmt_test_cases[] = {
	KUNIT_CASE(test_mgmt_frame_header),
	KUNIT_CASE(test_beacon_frame_structure),
	KUNIT_CASE(test_association_request_frame),
	KUNIT_CASE(test_authentication_frame),
	KUNIT_CASE(test_probe_request_frame),
	KUNIT_CASE(test_deauth_frame),
	KUNIT_CASE(test_action_frame),
	KUNIT_CASE(test_frame_sequence_numbers),
	KUNIT_CASE(test_capability_information),
	{}
};

static struct kunit_suite rsi_mgmt_test_suite = {
	.name = "rsi_mgmt_tests",
	.init = rsi_mgmt_test_init,
	.exit = rsi_mgmt_test_exit,
	.test_cases = rsi_mgmt_test_cases,
};

kunit_test_suite(rsi_mgmt_test_suite);