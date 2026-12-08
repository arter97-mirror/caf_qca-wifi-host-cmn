/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: ISC
 */

/**
 * DOC: target_if_ipa_ring_stats.h
 *
 * Offload LMAC interface APIs for IPA stats.
 */

#ifndef __TARGET_IF_IPA_RING_STATS_H__
#define __TARGET_IF_IPA_RING_STATS_H__

#ifdef WLAN_FEATURE_IPA_RING_STATS

#include <qdf_status.h>

struct wlan_lmac_if_tx_ops;

/**
 * target_if_ipa_stats_register_tx_ops() - register IPA stats tx ops funcs
 * @tx_ops: pointer to LMAC tx ops
 *
 * This API is used by the LMAC interface layer to register IPA stats
 * transmit callbacks (send_ipa_stats_req) into the tx_ops table.
 *
 * Return: QDF_STATUS_SUCCESS on success, QDF_STATUS_E_* on error
 */
QDF_STATUS
target_if_ipa_ring_stats_register_tx_ops(struct wlan_lmac_if_tx_ops *tx_ops);

#else
static inline QDF_STATUS
target_if_ipa_ring_stats_register_tx_ops(struct wlan_lmac_if_tx_ops *tx_ops)
{
	return QDF_STATUS_SUCCESS;
}

#endif

#endif /* __TARGET_IF_IPA_RING_STATS_H__ */
