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
 * DOC: wlan_cfg80211_ipa_ring_stats.h
 *
 * This header file provides declaration for cfg80211 command handler API
 * related to IPA ring stats.
 */

#ifndef __WLAN_CFG80211_IPA_RING_STATS_H__
#define __WLAN_CFG80211_IPA_RING_STATS_H__

#include <wlan_objmgr_cmn.h>
#include <qdf_types.h>
#include <net/cfg80211.h>
#include <qca_vendor.h>

#ifdef WLAN_FEATURE_IPA_RING_STATS

extern const struct nla_policy
	wlan_cfg80211_ipa_ring_stats_policy
	[QCA_WLAN_VENDOR_ATTR_IPA_RING_STATS_PARAM_MAX + 1];

/**
 * wlan_cfg80211_start_ipa_ring_stats() - Handle IPA ring stats cfg80211 command
 * @wiphy: target wiphy
 * @psoc: pointer to psoc common object
 * @data: Pointer to the data passed via vendor interface
 * @data_len: Length of the data passed
 *
 * Return: 0 on success; negative errno on failure
 */
int wlan_cfg80211_start_ipa_ring_stats(struct wiphy *wiphy,
				  struct wlan_objmgr_psoc *psoc,
				  const void *data, int data_len);

/**
 * wlan_ipa_ring_stats_get() - Read HP/TP/size for an IPA ring
 * @psoc: psoc object, used to resolve a pdev for the FW stats request
 * @ring_id: QCA_WLAN_VENDOR_IPA_RING_STATS_ID_REO or _ID_TCL
 * @hp: output: head pointer index
 * @tp: output: tail pointer index
 * @nentries: output: total ring capacity
 *
 * Return: 0 on success; negative errno on failure
 */
int wlan_ipa_ring_stats_get(struct wlan_objmgr_psoc *psoc, uint32_t ring_id,
			   uint32_t *hp, uint32_t *tp, uint32_t *nentries);

#else
static inline
int wlan_cfg80211_start_ipa_ring_stats(struct wiphy *wiphy,
				  struct wlan_objmgr_psoc *psoc,
				  const void *data, int data_len)
{
	return 0;
}

static inline
int wlan_ipa_ring_stats_get(struct wlan_objmgr_psoc *psoc, uint32_t ring_id,
			   uint32_t *hp, uint32_t *tp, uint32_t *nentries)
{
	return -ENOTSUPP;
}
#endif /* WLAN_FEATURE_IPA_RING_STATS */

#endif /* __WLAN_CFG80211_IPA_RING_STATS_H__ */

