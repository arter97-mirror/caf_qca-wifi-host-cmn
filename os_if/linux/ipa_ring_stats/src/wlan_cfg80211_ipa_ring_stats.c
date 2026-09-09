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
#include <qdf_mc_timer.h>
#include <linux/wireless.h>
#include <linux/netdevice.h>
#include <wlan_cfg80211.h>
#include <wlan_osif_priv.h>
#include <wlan_cfg80211_ipa_ring_stats.h>
#include "qdf_module.h"
#include <wlan_objmgr_psoc_obj.h>
#include <wlan_objmgr_pdev_obj.h>
#include <wlan_ipa_ucfg_api.h>

/*
 * IPA stats netlink attribute policy
 */
const struct nla_policy
wlan_cfg80211_ipa_ring_stats_policy[QCA_WLAN_VENDOR_ATTR_IPA_RING_STATS_PARAM_MAX + 1] = {
	[QCA_WLAN_VENDOR_ATTR_IPA_RING_STATS_PARAM_RING_ID] = {
					.type = NLA_U32,
					.len = sizeof(uint32_t) },
};

/*
 * IPA stats are valid for RING_STATS_CACHE_VALID_MS, assuming first round
 * trip to fetch IPA stats from firmware and second invocation of fetching 
 * ipa stats will be completed within RING_STATS_CACHE_VALID_MS.
 */
#define RING_STATS_CACHE_VALID_MS 200
static struct ipa_uc_fw_stats ring_stats_cache;
static qdf_time_t ring_stats_cache_ts;

/**
 * wlan_ipa_ring_stats_get() - Read HP/TP/size for an IPA ring
 * @psoc: psoc object, used to resolve a pdev for the FW stats request
 * @ring_id: QCA_WLAN_VENDOR_IPA_RING_STATS_ID_REO or _ID_TCL
 * @hp: output: head pointer index
 * @tp: output: tail pointer index
 * @nentries: output: total ring capacity
 *
 * Triggers a fresh WLAN_IPA_UC_STAT_REASON_DEBUG firmware stats request
 * (blocking up to the firmware round-trip timeout) and derives hp/tp/size
 * entirely from the resulting struct ipa_uc_fw_stats snapshot:
 *
 * REO (Rx): size = rx_ind_ring_siz; hp/tp are the doorbell/read-index
 * cached values.
 *
 * TCL (Tx): size = tx_comp_ring_size; hp/tp are the cumulative
 * enqueued/completed packet counters.
 *
 * Userspace always requests both Rx and Tx back-to-back so cache the ipa
 * stats briefly and reuse it for the second call instead of fetching again.
 *
 * Return: 0 on success; negative errno on failure
 */
int wlan_ipa_ring_stats_get(struct wlan_objmgr_psoc *psoc, uint32_t ring_id,
			   uint32_t *hp, uint32_t *tp, uint32_t *nentries)
{
	struct wlan_objmgr_pdev *pdev;
	QDF_STATUS status;

	if (qdf_get_time_of_the_day_ms() - ring_stats_cache_ts >=
		RING_STATS_CACHE_VALID_MS) {
		pdev = wlan_objmgr_get_pdev_by_id(psoc, 0, WLAN_IPA_ID);
		if (!pdev) {
			osif_err("Failed to get pdev");
			return -ENODEV;
		}

		status = ucfg_ipa_uc_fw_stats_get(pdev, &ring_stats_cache);
		wlan_objmgr_pdev_release_ref(pdev, WLAN_IPA_ID);
		if (status != QDF_STATUS_SUCCESS) {
			osif_err("Failed to fetch IPA fw stats: %d", status);
			return -ETIMEDOUT;
		}
		ring_stats_cache_ts = qdf_get_time_of_the_day_ms();
	}

	if (ring_id == QCA_WLAN_VENDOR_IPA_RING_STATS_ID_REO) {
		*nentries = ring_stats_cache.rx_ind_ring_size;
		if (*nentries == 0) {
			osif_err("REO ring size is zero");
			return -ENODEV;
		}
		*hp = ring_stats_cache.rx_ind_ring_dbell_ind_cached_val;
		*tp = ring_stats_cache.rx_ind_ring_rd_idx_cached_val;
	} else if (ring_id == QCA_WLAN_VENDOR_IPA_RING_STATS_ID_TCL) {
		*nentries = ring_stats_cache.tx_comp_ring_size;
		if (*nentries == 0) {
			osif_err("TCL ring size is zero");
			return -ENODEV;
		}
		*hp = ring_stats_cache.tx_pkts_enqueued;
		*tp = ring_stats_cache.tx_pkts_completed;
	} else {
		osif_err("Invalid IPA stats ring id %u", ring_id);
		return -EINVAL;
	}

	return 0;
}
qdf_export_symbol(wlan_ipa_ring_stats_get);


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

	ret = wlan_ipa_ring_stats_get(psoc, id_val, &hp, &tp, &nentries);
	if (ret)
		return ret;

	if (id_val ==  QCA_WLAN_VENDOR_IPA_RING_STATS_ID_TCL) {
		/* Since hp/tp are cumulative enqueued/completed packet counters
		 * to get the actual hp/tp, wrap it with the ring size.
		 */
		hp %= nentries;
		tp %= nentries;
	}

	free_entries = 0;
	if (nentries > 0) {
		used = (hp >= tp) ? (hp - tp) : (nentries - tp + hp);
		free_entries = (used <= nentries) ? (nentries - used) : 0;
	}

	if (id_val == QCA_WLAN_VENDOR_IPA_RING_STATS_ID_REO) {
		/* Firmware actually uses 3/4 of the allocated Rx indication
		 * ring, hence free entries are reduced further by unused buffer.
		 */
		free_entries -= nentries/4;
	}

	osif_info("HW stats(%s): hp=%u, tp=%u, free_entries=%u",
		(id_val == 0 ? "RX" : "TX"), hp, tp, free_entries);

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

