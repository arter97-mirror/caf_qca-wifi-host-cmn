/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: ISC
 */

/*
 * DOC: wmi_unified_ipa_ring_stats_api.c
 *
 * Implement unified WMI wrapper APIs for IPA ring statistics.
 */

#include "wmi_unified_priv.h"
#include "wmi_unified_ipa_ring_stats_api.h"

#ifdef WLAN_FEATURE_IPA_RING_STATS
QDF_STATUS
wmi_unified_ipa_ring_stats_req_cmd_send(wmi_unified_t wmi_handle,
				   enum hal_srng_ring_id srng_id)
{

	if (!wmi_handle || !wmi_handle->ops)
		return QDF_STATUS_E_FAILURE;

	if (wmi_handle->ops->send_ipa_ring_stats_req_cmd)
		return wmi_handle->ops->send_ipa_ring_stats_req_cmd(wmi_handle,
							       srng_id);

	return QDF_STATUS_E_FAILURE;
}

QDF_STATUS
wmi_extract_ipa_ring_stats_event(wmi_unified_t wmi_handle,
			    void *evt_buf,
			    uint32_t evt_len,
			    struct ipa_ring_stats_event_params *param)
{
	if (!wmi_handle || !wmi_handle->ops || !param)
		return QDF_STATUS_E_FAILURE;

	if (wmi_handle->ops->extract_ipa_ring_stats_event)
		return wmi_handle->ops->extract_ipa_ring_stats_event(wmi_handle,
								evt_buf,
								evt_len,
								param);

	return QDF_STATUS_E_FAILURE;
}

#else
QDF_STATUS
wmi_unified_ipa_ring_stats_req_cmd_send(wmi_unified_t wmi_handle,
				   enum hal_srng_ring_id srng_id)
{
	return QDF_STATUS_SUCCESS;
}

QDF_STATUS
wmi_extract_ipa_ring_stats_event(wmi_unified_t wmi_handle,
			    void *evt_buf,
			    uint32_t evt_len,
			    struct ipa_ring_stats_event_params *param)
{
	return QDF_STATUS_SUCCESS;
}

#endif
