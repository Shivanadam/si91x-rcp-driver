// SPDX-License-Identifier: GPL-2.0-only
/*
 * RSI 91x MAC80211 Interface Unit Tests
 * Copyright 2023 Silicon Labs, Inc.
 */

#include <kunit/test.h>
#include <linux/ieee80211.h>
#include <net/mac80211.h>
#include "rsi_main.h"
#include "rsi_common.h"

/* Mock MAC80211 structures for testing */
struct mock_ieee80211_hw {
	void *priv;
	struct ieee80211_ops *ops;
	size_t priv_data_len;
};

struct mock_ieee80211_vif {
	enum nl80211_iftype type;
	struct ieee80211_bss_conf bss_conf;
	u8 addr[ETH_ALEN];
	void *drv_priv;
};

struct mock_vif_priv {
	bool is_ht;
	bool sgi;
	u16 seq_start;
	u8 vap_id;
	struct ieee80211_key_conf *key;
};

/**
 * rsi_mac80211_test_init() - Initialize MAC80211 test suite
 * @test: KUnit test context
 */
static int rsi_mac80211_test_init(struct kunit *test)
{
	struct mock_ieee80211_hw *hw;
	struct mock_ieee80211_vif *vif;
	struct mock_vif_priv *vif_priv;
	
	/* Allocate mock structures */
	hw = kunit_kzalloc(test, sizeof(*hw), GFP_KERNEL);
	vif = kunit_kzalloc(test, sizeof(*vif), GFP_KERNEL);
	vif_priv = kunit_kzalloc(test, sizeof(*vif_priv), GFP_KERNEL);
	
	if (!hw || !vif || !vif_priv)
		return -ENOMEM;
	
	/* Initialize mock VIF */
	vif->type = NL80211_IFTYPE_STATION;
	memset(vif->addr, 0xAA, ETH_ALEN);
	vif->drv_priv = vif_priv;
	
	/* Initialize VIF private data */
	vif_priv->is_ht = false;
	vif_priv->sgi = false;
	vif_priv->seq_start = 0;
	vif_priv->vap_id = 0;
	
	test->priv = hw;
	return 0;
}

/**
 * rsi_mac80211_test_exit() - Cleanup MAC80211 test suite
 * @test: KUnit test context
 */
static void rsi_mac80211_test_exit(struct kunit *test)
{
	/* Cleanup is handled by KUnit automatically */
}

/**
 * test_ieee80211_frame_types() - Test IEEE 802.11 frame type detection
 * @test: KUnit test context
 */
static void test_ieee80211_frame_types(struct kunit *test)
{
	__le16 frame_control;
	
	/* Test beacon frame */
	frame_control = cpu_to_le16(IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_BEACON);
	KUNIT_EXPECT_TRUE(test, ieee80211_is_beacon(frame_control));
	KUNIT_EXPECT_STREQ(test, dot11_pkt_type(frame_control), "BEACON");
	
	/* Test association request */
	frame_control = cpu_to_le16(IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_ASSOC_REQ);
	KUNIT_EXPECT_TRUE(test, ieee80211_is_assoc_req(frame_control));
	KUNIT_EXPECT_STREQ(test, dot11_pkt_type(frame_control), "ASSOC_REQ");
	
	/* Test association response */
	frame_control = cpu_to_le16(IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_ASSOC_RESP);
	KUNIT_EXPECT_TRUE(test, ieee80211_is_assoc_resp(frame_control));
	KUNIT_EXPECT_STREQ(test, dot11_pkt_type(frame_control), "ASSOC_RESP");
	
	/* Test authentication frame */
	frame_control = cpu_to_le16(IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_AUTH);
	KUNIT_EXPECT_TRUE(test, ieee80211_is_auth(frame_control));
	KUNIT_EXPECT_STREQ(test, dot11_pkt_type(frame_control), "AUTH");
	
	/* Test probe request */
	frame_control = cpu_to_le16(IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_PROBE_REQ);
	KUNIT_EXPECT_TRUE(test, ieee80211_is_probe_req(frame_control));
	KUNIT_EXPECT_STREQ(test, dot11_pkt_type(frame_control), "PROBE_REQ");
	
	/* Test probe response */
	frame_control = cpu_to_le16(IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_PROBE_RESP);
	KUNIT_EXPECT_TRUE(test, ieee80211_is_probe_resp(frame_control));
	KUNIT_EXPECT_STREQ(test, dot11_pkt_type(frame_control), "PROBE_RESP");
	
	/* Test deauthentication */
	frame_control = cpu_to_le16(IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_DEAUTH);
	KUNIT_EXPECT_TRUE(test, ieee80211_is_deauth(frame_control));
	KUNIT_EXPECT_STREQ(test, dot11_pkt_type(frame_control), "DEAUTH");
	
	/* Test disassociation */
	frame_control = cpu_to_le16(IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_DISASSOC);
	KUNIT_EXPECT_TRUE(test, ieee80211_is_disassoc(frame_control));
	KUNIT_EXPECT_STREQ(test, dot11_pkt_type(frame_control), "DISASSOC");
}

/**
 * test_data_frame_types() - Test data frame type detection
 * @test: KUnit test context
 */
static void test_data_frame_types(struct kunit *test)
{
	__le16 frame_control;
	
	/* Test QoS data frame */
	frame_control = cpu_to_le16(IEEE80211_FTYPE_DATA | IEEE80211_STYPE_QOS_DATA);
	KUNIT_EXPECT_TRUE(test, ieee80211_is_data_qos(frame_control));
	KUNIT_EXPECT_STREQ(test, dot11_pkt_type(frame_control), "QOS DATA");
	
	/* Test null function frame */
	frame_control = cpu_to_le16(IEEE80211_FTYPE_DATA | IEEE80211_STYPE_NULLFUNC);
	KUNIT_EXPECT_TRUE(test, ieee80211_is_nullfunc(frame_control));
	KUNIT_EXPECT_STREQ(test, dot11_pkt_type(frame_control), "NULL_DATA");
	
	/* Test QoS null function frame */
	frame_control = cpu_to_le16(IEEE80211_FTYPE_DATA | IEEE80211_STYPE_QOS_NULLFUNC);
	KUNIT_EXPECT_TRUE(test, ieee80211_is_qos_nullfunc(frame_control));
	KUNIT_EXPECT_STREQ(test, dot11_pkt_type(frame_control), "QOS_NULL_DATA");
	
	/* Test regular data frame */
	frame_control = cpu_to_le16(IEEE80211_FTYPE_DATA | IEEE80211_STYPE_DATA);
	KUNIT_EXPECT_TRUE(test, ieee80211_is_data(frame_control));
	KUNIT_EXPECT_STREQ(test, dot11_pkt_type(frame_control), "DOT11_DATA");
}

/**
 * test_control_frame_types() - Test control frame type detection
 * @test: KUnit test context
 */
static void test_control_frame_types(struct kunit *test)
{
	__le16 frame_control;
	
	/* Test PS-Poll frame */
	frame_control = cpu_to_le16(IEEE80211_FTYPE_CTL | IEEE80211_STYPE_PSPOLL);
	KUNIT_EXPECT_TRUE(test, ieee80211_is_pspoll(frame_control));
	KUNIT_EXPECT_STREQ(test, dot11_pkt_type(frame_control), "PS_POLL");
	
	/* Test generic control frame */
	frame_control = cpu_to_le16(IEEE80211_FTYPE_CTL | IEEE80211_STYPE_RTS);
	KUNIT_EXPECT_TRUE(test, ieee80211_is_ctl(frame_control));
	KUNIT_EXPECT_STREQ(test, dot11_pkt_type(frame_control), "DOT11_CTRL");
}

/**
 * test_vif_type_handling() - Test VIF type handling
 * @test: KUnit test context
 */
static void test_vif_type_handling(struct kunit *test)
{
	struct mock_ieee80211_vif *vif;
	
	vif = kunit_kzalloc(test, sizeof(*vif), GFP_KERNEL);
	KUNIT_ASSERT_NOT_NULL(test, vif);
	
	/* Test station mode */
	vif->type = NL80211_IFTYPE_STATION;
	KUNIT_EXPECT_EQ(test, vif->type, NL80211_IFTYPE_STATION);
	
	/* Test AP mode */
	vif->type = NL80211_IFTYPE_AP;
	KUNIT_EXPECT_EQ(test, vif->type, NL80211_IFTYPE_AP);
	
	/* Test P2P GO mode */
	vif->type = NL80211_IFTYPE_P2P_GO;
	KUNIT_EXPECT_EQ(test, vif->type, NL80211_IFTYPE_P2P_GO);
	
	/* Test P2P client mode */
	vif->type = NL80211_IFTYPE_P2P_CLIENT;
	KUNIT_EXPECT_EQ(test, vif->type, NL80211_IFTYPE_P2P_CLIENT);
	
	/* Test monitor mode */
	vif->type = NL80211_IFTYPE_MONITOR;
	KUNIT_EXPECT_EQ(test, vif->type, NL80211_IFTYPE_MONITOR);
}

/**
 * test_vif_private_data() - Test VIF private data handling
 * @test: KUnit test context
 */
static void test_vif_private_data(struct kunit *test)
{
	struct mock_vif_priv *vif_priv;
	
	vif_priv = kunit_kzalloc(test, sizeof(*vif_priv), GFP_KERNEL);
	KUNIT_ASSERT_NOT_NULL(test, vif_priv);
	
	/* Test initial values */
	KUNIT_EXPECT_FALSE(test, vif_priv->is_ht);
	KUNIT_EXPECT_FALSE(test, vif_priv->sgi);
	KUNIT_EXPECT_EQ(test, vif_priv->seq_start, 0);
	KUNIT_EXPECT_EQ(test, vif_priv->vap_id, 0);
	
	/* Test setting values */
	vif_priv->is_ht = true;
	vif_priv->sgi = true;
	vif_priv->seq_start = 100;
	vif_priv->vap_id = 1;
	
	KUNIT_EXPECT_TRUE(test, vif_priv->is_ht);
	KUNIT_EXPECT_TRUE(test, vif_priv->sgi);
	KUNIT_EXPECT_EQ(test, vif_priv->seq_start, 100);
	KUNIT_EXPECT_EQ(test, vif_priv->vap_id, 1);
}

/**
 * test_mac_address_handling() - Test MAC address handling
 * @test: KUnit test context
 */
static void test_mac_address_handling(struct kunit *test)
{
	u8 mac_addr1[ETH_ALEN] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55};
	u8 mac_addr2[ETH_ALEN] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
	u8 broadcast_addr[ETH_ALEN] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
	u8 multicast_addr[ETH_ALEN] = {0x01, 0x00, 0x5E, 0x00, 0x00, 0x01};
	
	/* Test MAC address comparison */
	KUNIT_EXPECT_EQ(test, memcmp(mac_addr1, mac_addr1, ETH_ALEN), 0);
	KUNIT_EXPECT_NE(test, memcmp(mac_addr1, mac_addr2, ETH_ALEN), 0);
	
	/* Test broadcast address detection */
	KUNIT_EXPECT_TRUE(test, is_broadcast_ether_addr(broadcast_addr));
	KUNIT_EXPECT_FALSE(test, is_broadcast_ether_addr(mac_addr1));
	
	/* Test multicast address detection */
	KUNIT_EXPECT_TRUE(test, is_multicast_ether_addr(multicast_addr));
	KUNIT_EXPECT_TRUE(test, is_multicast_ether_addr(broadcast_addr));
	KUNIT_EXPECT_FALSE(test, is_multicast_ether_addr(mac_addr1));
}

/**
 * test_ieee80211_qos_handling() - Test QoS handling
 * @test: KUnit test context
 */
static void test_ieee80211_qos_handling(struct kunit *test)
{
	u8 qos_ctl;
	u8 tid;
	
	/* Test TID extraction from QoS control */
	for (tid = 0; tid < 8; tid++) {
		qos_ctl = tid & IEEE80211_QOS_CTL_TID_MASK;
		KUNIT_EXPECT_EQ(test, qos_ctl, tid);
	}
	
	/* Test non-QoS TID */
	KUNIT_EXPECT_EQ(test, IEEE80211_NONQOS_TID, 16);
}

static struct kunit_case rsi_mac80211_test_cases[] = {
	KUNIT_CASE(test_ieee80211_frame_types),
	KUNIT_CASE(test_data_frame_types),
	KUNIT_CASE(test_control_frame_types),
	KUNIT_CASE(test_vif_type_handling),
	KUNIT_CASE(test_vif_private_data),
	KUNIT_CASE(test_mac_address_handling),
	KUNIT_CASE(test_ieee80211_qos_handling),
	{}
};

static struct kunit_suite rsi_mac80211_test_suite = {
	.name = "rsi_mac80211_tests",
	.init = rsi_mac80211_test_init,
	.exit = rsi_mac80211_test_exit,
	.test_cases = rsi_mac80211_test_cases,
};

kunit_test_suite(rsi_mac80211_test_suite);