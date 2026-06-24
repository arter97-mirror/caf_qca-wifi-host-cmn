/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 * OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

/**
 * DOC: wlan_cfg80211_ipa_ring_stats.c
 *
 * This file defines driver functions interfacing with linux kernel
 * for IPA stats cfg80211 vendor commands
 */

#include <qdf_list.h>
#include <qdf_status.h>
#include <linux/wireless.h>
#include <linux/netdevice.h>
#include <wlan_cfg80211.h>
#include <wlan_osif_priv.h>
#include <wlan_cfg80211_ipa_ring_stats.h>
#include "qdf_module.h"
#include "hif.h"
#include "ce_main.h"
#include "init_deinit_lmac.h"

/*
 * IPA stats netlink attribute policy
 */
const struct nla_policy
wlan_cfg80211_ipa_ring_stats_policy[QCA_WLAN_VENDOR_ATTR_IPA_RING_STATS_PARAM_MAX + 1] = {
	[QCA_WLAN_VENDOR_ATTR_IPA_RING_STATS_PARAM_RING_ID] = {
					.type = NLA_U32,
					.len = sizeof(uint32_t) },
};

/**
 * ipa_ring_id_to_ce_id() - Map vendor ring ID to Copy Engine ID
 * @ring_id: vendor ring ID from NL attribute
 *           QCA_WLAN_VENDOR_IPA_RING_STATS_ID_TCL → CE5 (IPA Tx)
 *           QCA_WLAN_VENDOR_IPA_RING_STATS_ID_REO → CE8 (IPA Rx)
 *
 * Return: CE ID on success, CE_ID_MAX on invalid ring_id.
 */
static enum ce_id_type ipa_ring_id_to_ce_id(uint32_t ring_id)
{
	switch (ring_id) {
	case QCA_WLAN_VENDOR_IPA_RING_STATS_ID_TCL:
		return CE_ID_5;
	case QCA_WLAN_VENDOR_IPA_RING_STATS_ID_REO:
		return CE_ID_8;
	default:
		return CE_ID_MAX;
	}
}

/**
 * wlan_cfg80211_start_ipa_ring_stats - Handle IPA ring stats request
 * @wiphy: pointer to wiphy
 * @psoc: the pointer of wlan_objmgr_psoc
 * @data: pointer to vendor command data
 * @data_len: data length
 *
 * Return: 0 on success; errno on failure
 */
int
wlan_cfg80211_start_ipa_ring_stats(struct wiphy *wiphy,
				struct wlan_objmgr_psoc *psoc,
				const void *data,
				int data_len)
{
	struct nlattr *attr[QCA_WLAN_VENDOR_ATTR_IPA_RING_STATS_PARAM_MAX + 1];
	struct nlattr *id_attr;
	uint32_t id_val;
	struct sk_buff *skb;
	struct hif_opaque_softc *hif_ctx;
	enum ce_id_type ce_id;
	uint32_t hp = 0, tp = 0, nentries = 0, free_entries = 0, used;
	int ret;

	if (wlan_cfg80211_nla_parse(attr,
				    QCA_WLAN_VENDOR_ATTR_IPA_RING_STATS_PARAM_MAX,
				    data, data_len,
				    wlan_cfg80211_ipa_ring_stats_policy)) {
		osif_err("Failed to parse IPA stats vendor attributes");
		return -EINVAL;
	}

	id_attr = attr[QCA_WLAN_VENDOR_ATTR_IPA_RING_STATS_PARAM_RING_ID];
	if (!id_attr) {
		osif_err("IPA stats id is missing");
		return -EINVAL;
	}

	id_val = nla_get_u32(id_attr);

	if (id_val >= QCA_WLAN_VENDOR_IPA_RING_STATS_ID_MAX) {
		osif_err("Invalid IPA stats ring id %u", id_val);
		return -EINVAL;
	}

	ce_id = ipa_ring_id_to_ce_id(id_val);
	if (ce_id == CE_ID_MAX) {
		osif_err("No CE mapping for ring id %u", id_val);
		return -EINVAL;
	}

	hif_ctx = lmac_get_hif_hdl(psoc);
	if (!hif_ctx) {
		osif_err("HIF handle is NULL");
		return -ENODEV;
	}

	ret = hif_ce_get_ring_state(hif_ctx, (uint8_t)ce_id, &hp, &tp, &nentries);
	if (ret) {
		osif_err("hif_ce_get_ring_state CE%u failed: %d",
			    (unsigned int)ce_id, ret);
		return ret;
	}

	free_entries = 0;
	if (nentries > 0) {
		used = (hp >= tp) ? (hp - tp) : (nentries - tp + hp);
		free_entries = (used <= nentries) ? (nentries - used) : 0;
	}

	skb = wlan_cfg80211_vendor_cmd_alloc_reply_skb(
			wiphy,
			nla_total_size(sizeof(uint32_t)) * 5);
	if (!skb)
		return -ENOMEM;

	ret = nla_put_u32(skb,
			  QCA_WLAN_VENDOR_ATTR_IPA_RING_STATS_PARAM_RING_ID,
			  id_val);
	if (ret)
		goto nla_fail;

	ret = nla_put_u32(skb,
			  QCA_WLAN_VENDOR_ATTR_IPA_RING_STATS_PARAM_HP_IDX,
			  hp);
	if (ret)
		goto nla_fail;

	ret = nla_put_u32(skb,
			  QCA_WLAN_VENDOR_ATTR_IPA_RING_STATS_PARAM_TP_IDX,
			  tp);
	if (ret)
		goto nla_fail;

	ret = nla_put_u32(skb,
			  QCA_WLAN_VENDOR_ATTR_IPA_RING_STATS_PARAM_FREE_ENTRIES,
			  free_entries);
	if (ret)
		goto nla_fail;

	ret = nla_put_u32(skb,
			  QCA_WLAN_VENDOR_ATTR_IPA_RING_STATS_PARAM_RING_ENTRIES,
			  nentries);
	if (ret)
		goto nla_fail;

	return wlan_cfg80211_vendor_cmd_reply(skb);

nla_fail:
	kfree_skb(skb);
	return ret;
}
qdf_export_symbol(wlan_cfg80211_start_ipa_ring_stats);

