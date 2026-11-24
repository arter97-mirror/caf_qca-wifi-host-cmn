/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 *
 * Permission to use, copy, modify, and/or distribute this software for
 * any purpose with or without fee is hereby granted, provided that the
 * above copyright notice and this permission notice appear in all
 * copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL
 * WARRANTIES WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE
 * AUTHOR BE LIABLE FOR ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL
 * DAMAGES OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR
 * PROFITS, WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER
 * TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE OR
 * PERFORMANCE OF THIS SOFTWARE.
 */

#include "cdp_txrx_cmn_struct.h"
#include "hal_hw_headers.h"
#include "dp_types.h"
#include "dp_rx.h"
#include "dp_tx.h"
#include "dp_be_rx.h"
#include "dp_peer.h"
#include "hal_rx.h"
#include "hal_bn_rx.h"
#include "hal_be_rx.h"
#include "hal_api.h"
#include "hal_be_api.h"
#include "qdf_nbuf.h"
#ifdef MESH_MODE_SUPPORT
#include "if_meta_hdr.h"
#endif
#include "dp_internal.h"
#include "dp_ipa.h"
#ifdef FEATURE_WDS
#include "dp_txrx_wds.h"
#endif
#include "dp_hist.h"
#include "dp_rx_buffer_pool.h"
#include "hal_internal.h"
#include "dp_rx_defrag.h"
#ifdef FEATURE_DAL_DP_SUPPORT
#include "dp_dal_rx.h"
#endif

#ifndef CONFIG_DP_TRACE
static inline void
dp_rx_trace_pkt(struct dp_txrx_peer *txrx_peer, qdf_nbuf_t skb)
{
}
#else
static inline void
dp_rx_trace_pkt(struct dp_txrx_peer *txrx_peer, qdf_nbuf_t skb)
{
	if (txrx_peer) {
		QDF_NBUF_CB_DP_TRACE_PRINT(skb) = false;
		qdf_dp_trace_set_track(skb, QDF_RX);
		QDF_NBUF_CB_RX_DP_TRACE(skb) = 1;
		QDF_NBUF_CB_RX_PACKET_TRACK(skb) = QDF_NBUF_RX_PKT_DATA_TRACK;
	}
}
#endif

#ifdef QCA_DP_RX_NBUF_AND_NBUF_DATA_PREFETCH
static inline void
dp_rx_prefetch_nbuf_data_bn(qdf_nbuf_t nbuf, qdf_nbuf_t next)
{
	qdf_prefetch(nbuf->data);
	qdf_prefetch(nbuf->data + 64);
	qdf_prefetch(nbuf->data + 128);

	if (next) {
		qdf_prefetch(next->data);
		qdf_prefetch(next->data + 64);
		if (next->next) {
			uint8_t *addr = (uint8_t *)next->next;

			/* skb->next and skb->cb span four cache lines */
			qdf_prefetch(addr);
			qdf_prefetch(addr + 64);
			qdf_prefetch(addr + 128);
			qdf_prefetch(addr + 192);
		}
	}
}
#else
static inline void
dp_rx_prefetch_nbuf_data_bn(qdf_nbuf_t nbuf, qdf_nbuf_t next)
{
}
#endif

#ifdef WLAN_FEATURE_DP_RX_RING_HISTORY
/**
 * dp_rx_ring_record_entry_bn() - Record RX ring entry for BN
 * @soc: DP SOC handle
 * @ring_num: Ring number
 * @ring_desc: Ring descriptor
 * @cc_status: Cookie conversion status
 * @rx_desc: RX descriptor
 *
 * When cc_status is 1, gets paddr and sw_cookie from rx_desc.
 * Otherwise uses standard dp_rx_ring_record_entry logic.
 *
 * Return: None
 */
static void
dp_rx_ring_record_entry_bn(struct dp_soc *soc, uint8_t ring_num,
			   hal_ring_desc_t ring_desc, uint8_t cc_status,
			   struct dp_rx_desc *rx_desc)
{
	struct dp_buf_info_record *record;
	uint32_t idx;

	if (qdf_unlikely(!soc->rx_ring_history[ring_num]))
		return;

	if (qdf_likely(cc_status)) {
		if (qdf_unlikely(!rx_desc || !rx_desc->nbuf))
			return;

		idx = dp_history_get_next_index(
				&soc->rx_ring_history[ring_num]->index,
				DP_RX_HIST_MAX);

		record = &soc->rx_ring_history[ring_num]->entry[idx];

		record->timestamp = qdf_get_log_timestamp();
		record->hbi.paddr = QDF_NBUF_CB_PADDR(rx_desc->nbuf);
		record->hbi.sw_cookie = rx_desc->cookie;
		record->hbi.rbm = 0;
	} else {
		dp_rx_ring_record_entry(soc, ring_num, ring_desc);
	}
}
#else
static inline void
dp_rx_ring_record_entry_bn(struct dp_soc *soc, uint8_t ring_num,
			   hal_ring_desc_t ring_desc, uint8_t cc_status,
			   struct dp_rx_desc *rx_desc)
{
}
#endif /* WLAN_FEATURE_DP_RX_RING_HISTORY */

#ifdef DP_RX_MSDU_DONE_FAILURE_DEBUG
/**
 * dp_rx_msdu_done_failure_debug_bn() - Debug MSDU DONE failure for BN
 * @soc: DP SOC handle
 * @nbuf: network buffer
 *
 * Debug MSDU DONE failure and trigger crash dump.
 *
 * Return: None
 */
static void
dp_rx_msdu_done_failure_debug_bn(struct dp_soc *soc, qdf_nbuf_t nbuf)
{
	dp_err("MSDU DONE failure %d nbuf=%px reo_ring_id=%d",
	       soc->stats.rx.err.msdu_done_fail,
	       (void *)nbuf,
	       QDF_NBUF_CB_RX_CTX_ID(nbuf));
	qdf_assert_always(0);
}
#else
static inline void
dp_rx_msdu_done_failure_debug_bn(struct dp_soc *soc, qdf_nbuf_t nbuf)
{
	dp_err("MSDU DONE failure %d reo_ring_id=%d",
	       soc->stats.rx.err.msdu_done_fail,
	       QDF_NBUF_CB_RX_CTX_ID(nbuf));
}
#endif /* DP_RX_MSDU_DONE_FAILURE_DEBUG */

/**
 * dp_rx_handle_nbuf_rxdma_err_bn() - Handle RXDMA error processing
 * @pdev: DP pdev
 * @nbuf: network buffer
 * @peer_id: peer ID
 * @err_code: RXDMA error code
 * @rx_tlv_hdr: RX TLV header
 * @rx_desc_pool_id: RX descriptor pool ID
 *
 * This function handles RXDMA error processing including peer lookup,
 * link ID determination, and error-specific processing.
 *
 * Return: None
 */
static void
dp_rx_handle_nbuf_rxdma_err_bn(struct dp_pdev *pdev, qdf_nbuf_t nbuf,
			       uint16_t peer_id,
			       enum hal_rxdma_error_code err_code,
			       uint8_t *rx_tlv_hdr,
			       uint8_t rx_desc_pool_id)
{
	struct dp_soc *soc = pdev->soc;
	struct dp_txrx_peer *txrx_peer = NULL;
	dp_txrx_ref_handle txrx_ref_handle = NULL;
	uint8_t link_id = 0;

	txrx_peer = dp_tgt_txrx_peer_get_ref_by_id(
			soc, peer_id,
			&txrx_ref_handle,
			DP_MOD_ID_RX_ERR);
	if (!txrx_peer)
		dp_info_rl("txrx_peer is null peer_id %u",
			   peer_id);

	dp_rx_nbuf_set_link_id_from_tlv(soc, qdf_nbuf_data(nbuf), nbuf);

	if (pdev && pdev->link_peer_stats &&
	    txrx_peer && txrx_peer->is_mld_peer) {
		link_id = dp_rx_get_stats_arr_idx_from_link_id(
							nbuf,
							txrx_peer);
	}

	if (txrx_peer)
		dp_rx_set_nbuf_band(nbuf, txrx_peer, link_id);

	switch (err_code) {
	case HAL_RXDMA_ERR_DECRYPT:
		if (txrx_peer) {
			DP_PEER_PER_PKT_STATS_INC(txrx_peer,
						  rx.err.decrypt_err,
						  1,
						  link_id);
			dp_rx_nbuf_free(nbuf);
			break;
		}

		dp_rx_process_rxdma_err(soc, nbuf,
					rx_tlv_hdr, NULL,
					err_code,
					rx_desc_pool_id,
					link_id);
		break;
	case HAL_RXDMA_ERR_TKIP_MIC:
		dp_rx_process_mic_error(soc, nbuf,
					rx_tlv_hdr,
					txrx_peer);
		if (txrx_peer)
			DP_PEER_PER_PKT_STATS_INC(txrx_peer,
						  rx.err.mic_err,
						  1,
						  link_id);
		break;
	case HAL_RXDMA_ERR_UNENCRYPTED:
		if (txrx_peer)
			DP_PEER_PER_PKT_STATS_INC(txrx_peer,
						  rx.err.rxdma_wifi_parse_err,
						  1,
						  link_id);

		dp_rx_process_rxdma_err(soc, nbuf,
					rx_tlv_hdr,
					txrx_peer,
					err_code,
					rx_desc_pool_id,
					link_id);
		break;
	case HAL_RXDMA_ERR_MSDU_LIMIT:
	case HAL_RXDMA_ERR_FLUSH_REQUEST:
		dp_rx_nbuf_free(nbuf);
		break;
	default:
		dp_err_rl("Non-support error code %d", err_code);
		dp_rx_nbuf_free(nbuf);
	}

	if (txrx_peer)
		dp_txrx_peer_unref_delete(txrx_ref_handle,
					  DP_MOD_ID_RX_ERR);
}

#ifdef DP_RX_PEEK_MSDU_DONE_WAR
/**
 * dp_rx_war_peek_msdu_done_bn() - Check MSDU done WAR for BN
 * @soc: DP SOC handle
 * @rx_desc: RX descriptor
 * @reo_ring_num: REO ring number
 *
 * This function checks if MSDU done WAR is needed and implements a retry
 * mechanism. If dp_rx_war_peek_msdu_done check fails, it allows retry up to
 * max retries before returning failure.
 *
 * Return: QDF_STATUS_SUCCESS if MSDU done check succeeds
 *         QDF_STATUS_E_AGAIN if MSDU done check fails and should retry
 *         QDF_STATUS_E_FAILURE if MSDU done check fails after max retries
 */
static QDF_STATUS
dp_rx_war_peek_msdu_done_bn(struct dp_soc *soc,
			    struct dp_rx_desc *rx_desc,
			    uint8_t reo_ring_num)
{
	if (qdf_likely(dp_rx_war_peek_msdu_done(soc, rx_desc))) {
		/* Reset retry count on success */
		soc->dp_rx_msdu_done_retry_cnt[reo_ring_num] = 0;
		return QDF_STATUS_SUCCESS;
	}

	/* Increase the count of RX MSDUs with retry attempts */
	DP_STATS_INCC(soc, rx.err.msdu_done_retry, 1,
		      (!soc->dp_rx_msdu_done_retry_cnt[reo_ring_num]));

	/* MSDU done check failed */
	if (++soc->dp_rx_msdu_done_retry_cnt[reo_ring_num] <=
	    DP_RX_MSDU_DONE_WAR_MAX_RETRIES) {
		dp_info_rl("MSDU DONE check failed, retry count: %u/%u",
			   soc->dp_rx_msdu_done_retry_cnt[reo_ring_num],
			   DP_RX_MSDU_DONE_WAR_MAX_RETRIES);
		return QDF_STATUS_E_AGAIN;
	}

	/* Max retries reached, proceed with failure handling */
	dp_info_rl("MSDU DONE check failed after %u retries",
		   DP_RX_MSDU_DONE_WAR_MAX_RETRIES);

	/* Reset retry count for next failure sequence */
	soc->dp_rx_msdu_done_retry_cnt[reo_ring_num] = 0;

	return QDF_STATUS_E_FAILURE;
}
#else
static inline QDF_STATUS
dp_rx_war_peek_msdu_done_bn(struct dp_soc *soc,
			    struct dp_rx_desc *rx_desc,
			    uint8_t reo_ring_num)
{
	return QDF_STATUS_SUCCESS;
}
#endif /* DP_RX_PEEK_MSDU_DONE_WAR */

#if defined(QCA_DP_RX_NBUF_NO_MAP_UNMAP) && !defined(BUILD_X86) && \
	!defined(FEATURE_DAL_DP_SUPPORT)
/*
 * With a single replenish ring the refill is one-for-one with the reaped
 * buffers, so the no-map batch replenish can skip the ring availability
 * and skip-replenish logic of the generic path.
 */
static inline void
dp_bn_rx_replenish(struct dp_soc *soc, uint8_t mac_id, uint32_t num_reaped,
		   union dp_rx_desc_list_elem_t **head,
		   union dp_rx_desc_list_elem_t **tail)
{
	if (qdf_unlikely(soc->num_replenish_rings[mac_id] != 1)) {
		dp_rx_buffers_replenish_wrapper(soc, mac_id, num_reaped,
						head, tail, false);
		return;
	}

	dp_rx_buffers_replenish_simple(soc, mac_id,
				       &soc->rx_refill_buf_ring[mac_id],
				       &soc->rx_desc_buf[mac_id],
				       num_reaped, head, tail);
}
#else
static inline void
dp_bn_rx_replenish(struct dp_soc *soc, uint8_t mac_id, uint32_t num_reaped,
		   union dp_rx_desc_list_elem_t **head,
		   union dp_rx_desc_list_elem_t **tail)
{
	dp_rx_buffers_replenish_wrapper(soc, mac_id, num_reaped, head, tail,
					false);
}
#endif

uint32_t dp_rx_process_bn(struct dp_intr *int_ctx,
			  hal_ring_handle_t hal_ring_hdl, uint8_t reo_ring_num,
			  uint32_t quota)
{
	hal_ring_desc_t ring_desc;
	hal_soc_handle_t hal_soc;
	struct dp_rx_desc *rx_desc = NULL;
	qdf_nbuf_t nbuf, next;
	bool near_full;
	union dp_rx_desc_list_elem_t *head[MAX_PDEV_CNT];
	union dp_rx_desc_list_elem_t *tail[MAX_PDEV_CNT];
	uint32_t num_pending = 0;
	uint32_t rx_bufs_used = 0, rx_buf_cookie;
	uint16_t msdu_len = 0;
	uint16_t peer_id;
	uint8_t vdev_id;
	struct dp_txrx_peer *txrx_peer = NULL;
	dp_txrx_ref_handle txrx_ref_handle = NULL;
	struct dp_vdev *vdev;
	uint32_t pkt_len = 0;
	enum hal_reo_error_status error;
	uint8_t *rx_tlv_hdr;
	uint32_t rx_bufs_reaped[MAX_PDEV_CNT];
	uint8_t mac_id = 0;
	struct dp_pdev *rx_pdev;
	uint8_t enh_flag;
	struct dp_soc *soc = int_ctx->soc;
	struct cdp_tid_rx_stats *tid_stats;
	qdf_nbuf_t nbuf_head;
	qdf_nbuf_t nbuf_tail;
	qdf_nbuf_t deliver_list_head;
	qdf_nbuf_t deliver_list_tail;
	uint32_t num_rx_bufs_reaped = 0;
	uint32_t intr_id;
	struct hif_opaque_softc *scn;
	int32_t tid = 0;
	bool is_prev_msdu_last = true;
	uint32_t num_entries_avail = 0;
	uint32_t rx_ol_pkt_cnt = 0;
	uint32_t num_entries = 0;
	QDF_STATUS status;
	qdf_nbuf_t ebuf_head;
	qdf_nbuf_t ebuf_tail;
	uint8_t pkt_capture_offload = 0;
	struct dp_srng *rx_ring = &soc->reo_dest_ring[reo_ring_num];
	int max_reap_limit, ring_near_full;
	uint64_t qtime = 0;
	uint32_t old_tid;
	uint32_t peer_ext_stats;
	uint32_t dsf;
	uint32_t l3_pad;
	uint8_t link_id = 0;
	uint16_t buf_size;
	uint8_t is_ctrl_refill = 0;
	uint8_t buf_type;
	uint8_t cc_status;
	hal_ring_desc_t last_prefetched_hw_desc;
	struct dp_rx_desc *last_sw_desc = NULL;

	DP_HIST_INIT();
	DP_RX_FAST_LIST_DECL;

	if (!soc || !hal_ring_hdl)
		return 0;

	hal_soc = soc->hal_soc;
	if (!hal_soc)
		return 0;

	scn = soc->hif_handle;
	intr_id = int_ctx->dp_intr_id;
	num_entries = hal_srng_get_num_entries(hal_soc, hal_ring_hdl);
	dp_runtime_pm_mark_last_busy(soc);
	buf_size = wlan_cfg_rx_buffer_size(soc->wlan_cfg_ctx);

more_data:
	if (qdf_likely(txrx_peer))
		dp_txrx_peer_unref_delete(txrx_ref_handle, DP_MOD_ID_RX);

	/* reset local variables here to be reused in the function */
	nbuf_head = NULL;
	nbuf_tail = NULL;
	deliver_list_head = NULL;
	deliver_list_tail = NULL;
	DP_RX_FAST_LIST_RESET();
	txrx_peer = NULL;
	vdev = NULL;
	num_rx_bufs_reaped = 0;
	ebuf_head = NULL;
	ebuf_tail = NULL;
	ring_near_full = 0;
	max_reap_limit = dp_rx_get_loop_pkt_limit(soc);

	qdf_mem_zero(rx_bufs_reaped, sizeof(rx_bufs_reaped));
	qdf_mem_zero(head, sizeof(head));
	qdf_mem_zero(tail, sizeof(tail));
	old_tid = 0xff;
	dsf = 0;
	peer_ext_stats = 0;
	rx_pdev = NULL;
	tid_stats = NULL;

	dp_pkt_get_timestamp(&qtime);

	ring_near_full = _dp_srng_test_and_update_nf_params(soc, rx_ring,
							    &max_reap_limit);

	peer_ext_stats = wlan_cfg_is_peer_ext_stats_enabled(soc->wlan_cfg_ctx);
	dp_rx_srng_access_start(int_ctx, soc, hal_ring_hdl);

	hal_srng_update_ring_usage_wm_no_lock(soc->hal_soc, hal_ring_hdl);

	if (!num_pending)
		num_pending = hal_srng_dst_num_valid(hal_soc, hal_ring_hdl, 0);

	if (num_pending > quota)
		num_pending = quota;

	dp_srng_dst_inv_cached_descs(soc, hal_ring_hdl, num_pending);
	last_prefetched_hw_desc =
		dp_srng_dst_prefetch_32_byte_desc(hal_soc,
						  hal_ring_hdl,
						  num_pending);

	/*
	 * start reaping the buffers from reo ring and queue
	 * them in per vdev queue.
	 * Process the received pkts in a different per vdev loop.
	 */
	while (qdf_likely(num_pending)) {
		ring_desc = dp_srng_dst_get_next(soc, hal_ring_hdl);

		if (qdf_unlikely(!ring_desc))
			break;

		error = HAL_RX_ERROR_STATUS_GET(ring_desc);

		if (qdf_unlikely(error == HAL_REO_ERROR_DETECTED)) {
			dp_rx_err("%pK: HAL RING 0x%pK:error %d",
				  soc, hal_ring_hdl, error);
			DP_STATS_INC(soc, rx.err.hal_reo_error[reo_ring_num],
				     1);
			/* Don't know how to deal with this -- assert */
			qdf_assert(0);
		}

		/* Only MSDU BUFFER type is expected in normal pkt path */
		buf_type = hal_rx_reo_buf_type_get(hal_soc, ring_desc);
		if (qdf_unlikely(buf_type != HAL_RX_REO_MSDU_BUF_ADDR_TYPE)) {
			DP_STATS_INC(soc, rx.err.reo_err_msdu_buf_rcved, 1);
			dp_err("msdu with wrong buffer type received!!!");
			continue;
		}

		status = dp_rx_ring_desc_validate(ring_desc);
		if (qdf_unlikely(QDF_IS_STATUS_ERROR(status))) {
			status = dp_rx_stale_entry_handle(soc, reo_ring_num);
			if (QDF_IS_STATUS_SUCCESS(status)) {
				hal_srng_dst_dec_tp(hal_soc, hal_ring_hdl);
				break;
			}
			DP_STATS_INC(soc, rx.err.stale_rx_desc, 1);
			continue;
		}

		dp_rx_reset_stale_entry_detection(soc, reo_ring_num);

		cc_status = HAL_RX_REO_CC_STATUS_GET_BN(ring_desc);
		/* cookie conversion status 1, fetch VA directly */
		if (qdf_likely(cc_status)) {
			rx_desc = (struct dp_rx_desc *)
					hal_rx_get_reo_desc_va(ring_desc);
		} else {
			rx_desc = NULL;
			rx_buf_cookie = HAL_RX_BUF_COOKIE_GET(ring_desc);
			dp_rx_desc_sw_cc_check(soc, rx_buf_cookie, &rx_desc);
		}

		dp_rx_ring_record_entry_bn(soc, reo_ring_num, ring_desc,
					   cc_status, rx_desc);

		status = dp_rx_desc_sanity(soc, hal_soc, hal_ring_hdl,
					   ring_desc, rx_desc);
		if (QDF_IS_STATUS_ERROR(status)) {
			dp_rx_ring_desc_invalidate(ring_desc);
			continue;
		}

		/*
		 * this is a unlikely scenario where the host is reaping
		 * a descriptor which it already reaped just a while ago
		 * but is yet to replenish it back to HW.
		 * In this case host will dump the last 128 descriptors
		 * including the software descriptor rx_desc and assert.
		 */

		if (qdf_unlikely(!rx_desc->in_use)) {
			DP_RX_ERR_HANDLE_DESC_DUP(soc, hal_ring_hdl,
						  ring_desc, rx_desc);
			dp_rx_ring_desc_invalidate(ring_desc);
			continue;
		}

		if (qdf_unlikely(!dp_rx_desc_check_magic(rx_desc))) {
			DP_STATS_INC(soc, rx.err.rx_desc_invalid_magic, 1);
			dp_rx_dump_info_and_assert(soc, hal_ring_hdl,
						   ring_desc, rx_desc);
		}

		pkt_capture_offload =
			dp_rx_copy_desc_info_in_nbuf_cb(soc, ring_desc,
							rx_desc->nbuf,
							reo_ring_num,
							&is_ctrl_refill);
		if (is_ctrl_refill)
			goto refill_opt_dp_ctrl;

		if (qdf_unlikely(qdf_nbuf_is_rx_chfrag_cont(rx_desc->nbuf))) {
			/* In dp_rx_sg_create() until the last buffer,
			 * end bit should not be set. As continuation bit set,
			 * this is not a last buffer.
			 */
			qdf_nbuf_set_rx_chfrag_end(rx_desc->nbuf, 0);

			/* previous msdu has end bit set, so current one is
			 * the new MPDU
			 */
			if (is_prev_msdu_last) {
				uint32_t frags_total;

				/* Get number of entries available in HW ring */
				num_entries_avail =
				hal_srng_dst_num_valid(hal_soc,
						       hal_ring_hdl, 1);

				/*
				 * Peek ahead to count actual fragments.
				 * Returns total frags (including the current
				 * triggering one) if all are present, or 0 if
				 * the ring ran dry before finding the last frag
				 * (HW DMA still in progress).
				 */
				frags_total =
					dp_rx_can_reap_all_frags(
							soc,
							hal_ring_hdl,
							num_entries_avail);
				if (!frags_total) {
					DP_STATS_INC(soc,
						     rx.msdu_scatter_wait_break,
						     1);
					dp_rx_cookie_reset_invalid_bit(
								     ring_desc);
					/* As we are going to break out of the
					 * loop because of unavailability of
					 * descs to form complete SG, we need to
					 * reset the TP in the REO destination
					 * ring.
					 */
					hal_srng_dst_dec_tp(hal_soc,
							    hal_ring_hdl);
					break;
				}

				/*
				 * All fragments are present.  If quota alone
				 * exhausted num_pending before we could collect
				 * them all, extend both quota and num_pending
				 * by the deficit.
				 */
				if (frags_total > num_pending) {
					uint32_t extra =
						frags_total - num_pending;

					quota += extra;
					num_pending += extra;
				}

				is_prev_msdu_last = false;
			}
		} else {
			QDF_STATUS msdu_done_status;
			struct dp_rx_desc *old_rx_desc;

			msdu_done_status = dp_rx_war_peek_msdu_done_bn(
						soc, rx_desc, reo_ring_num);

			if (qdf_unlikely(msdu_done_status ==
					 QDF_STATUS_E_AGAIN)) {
				/* Reset TP and break for next NAPI poll */
				dp_rx_cookie_reset_invalid_bit(ring_desc);
				hal_srng_dst_dec_tp(hal_soc, hal_ring_hdl);
				break;
			}

			if (qdf_unlikely(msdu_done_status ==
					 QDF_STATUS_E_FAILURE)) {
				/* Handle MSDU done failure */
				old_rx_desc =
					dp_rx_war_store_msdu_done_fail_desc(
						soc, rx_desc, reo_ring_num);
				if (qdf_likely(old_rx_desc)) {
					if (dp_rx_add_to_ipa_desc_free_list(
							soc, old_rx_desc,
							is_ctrl_refill) !=
					    QDF_STATUS_SUCCESS) {
						rx_bufs_reaped[old_rx_desc->pool_id]++;
						dp_rx_add_to_free_desc_list(
							&head[old_rx_desc->pool_id],
							&tail[old_rx_desc->pool_id],
							old_rx_desc);
					}
					quota--;
					num_pending--;
					num_rx_bufs_reaped++;
				}
				rx_desc->msdu_done_fail = 1;
				DP_STATS_INC(soc, rx.err.msdu_done_fail, 1);
				dp_err("MSDU DONE failure %d",
				       soc->stats.rx.err.msdu_done_fail);
				dp_rx_msdu_done_fail_event_record(
						soc, rx_desc, rx_desc->nbuf);
				dp_rx_ring_desc_invalidate(ring_desc);
				continue;
			}
		}

		dp_rx_ring_desc_invalidate(ring_desc);
		if (!is_prev_msdu_last &&
		    !(qdf_nbuf_is_rx_chfrag_cont(rx_desc->nbuf)))
			is_prev_msdu_last = true;

		/*
		 * move unmap after scattered msdu waiting break logic
		 * in case double skb unmap happened.
		 */
		DP_RX_PROCESS_NBUF(soc, nbuf_head, nbuf_tail, ebuf_head,
				   ebuf_tail, rx_desc);

refill_opt_dp_ctrl:
		dp_rx_nbuf_unmap(soc, rx_desc, reo_ring_num);
		quota -= 1;
		num_pending -= 1;

		if (dp_rx_add_to_ipa_desc_free_list(soc, rx_desc,
						    is_ctrl_refill) !=
						QDF_STATUS_SUCCESS) {
			rx_bufs_reaped[rx_desc->pool_id]++;
			dp_rx_add_to_free_desc_list
				(&head[rx_desc->pool_id],
				 &tail[rx_desc->pool_id],
				 rx_desc);
		}
		num_rx_bufs_reaped++;

		dp_rx_prefetch_hw_sw_nbuf_32_byte_desc(soc, hal_soc,
						       num_pending,
						       hal_ring_hdl,
						       &last_prefetched_hw_desc,
						       &last_sw_desc);

		/*
		 * only if complete msdu is received for scatter case,
		 * then allow break.
		 */
		if (is_prev_msdu_last &&
		    dp_rx_reap_loop_pkt_limit_hit(soc, num_rx_bufs_reaped,
						  max_reap_limit))
			break;
	}

	dp_rx_srng_access_end(int_ctx, soc, hal_ring_hdl);
	DP_DSB;

	dp_rx_per_core_stats_update(soc, reo_ring_num, num_rx_bufs_reaped);

	if (rx_bufs_reaped[mac_id])
		dp_bn_rx_replenish(soc, mac_id, rx_bufs_reaped[mac_id],
				   &head[mac_id], &tail[mac_id]);

	/* Peer can be NULL is case of LFR */
	if (qdf_likely(txrx_peer))
		vdev = NULL;

	/*
	 * BIG loop where each nbuf is dequeued from global queue,
	 * processed and queued back on a per vdev basis. These nbufs
	 * are sent to stack as and when we run out of nbufs
	 * or a new nbuf dequeued from global queue has a different
	 * vdev when compared to previous nbuf.
	 */
	nbuf = nbuf_head;
	while (nbuf) {
		next = nbuf->next;
		dp_rx_prefetch_nbuf_data_bn(nbuf, next);
		rx_tlv_hdr = qdf_nbuf_data(nbuf);
		vdev_id = QDF_NBUF_CB_RX_VDEV_ID(nbuf);
		peer_id = dp_rx_get_peer_id_be(nbuf);
		dp_rx_set_mpdu_seq_number_be(nbuf, rx_tlv_hdr);

		dp_rx_deliver_lists_if_ready(soc, vdev, txrx_peer, peer_id,
					     vdev_id, pkt_capture_offload,
					     &deliver_list_head,
					     &deliver_list_tail,
					     DP_RX_FAST_LIST_ARG);

		/* Get TID from struct cb->tid_val, save to tid */
		tid = qdf_nbuf_get_tid_val(nbuf);
		if (qdf_unlikely(tid >= CDP_MAX_DATA_TIDS)) {
			DP_STATS_INC(soc, rx.err.rx_invalid_tid_err, 1);
			dp_verbose_debug("drop invalid tid");
			dp_rx_nbuf_free(nbuf);
			nbuf = next;
			continue;
		}

		if (qdf_unlikely(!txrx_peer)) {
			txrx_peer = dp_rx_get_txrx_peer_and_vdev(soc, nbuf,
								 peer_id,
								 &txrx_ref_handle,
								 pkt_capture_offload,
								 &vdev,
								 &rx_pdev, &dsf,
								 &old_tid);
			if (qdf_unlikely(!txrx_peer) || qdf_unlikely(!vdev)) {
				dp_verbose_debug("drop no peer frame");
				nbuf = next;
				continue;
			}
			enh_flag = rx_pdev->enhanced_stats_en;
		} else if (txrx_peer && txrx_peer->peer_id != peer_id) {
			dp_txrx_peer_unref_delete(txrx_ref_handle,
						  DP_MOD_ID_RX);

			txrx_peer = dp_rx_get_txrx_peer_and_vdev(soc, nbuf,
								 peer_id,
								 &txrx_ref_handle,
								 pkt_capture_offload,
								 &vdev,
								 &rx_pdev, &dsf,
								 &old_tid);
			if (qdf_unlikely(!txrx_peer) || qdf_unlikely(!vdev)) {
				dp_verbose_debug("drop by unmatch peer_id");
				nbuf = next;
				continue;
			}
			enh_flag = rx_pdev->enhanced_stats_en;
		}

		if (qdf_unlikely(dp_rx_is_raw_frame_dropped(vdev, nbuf))) {
			nbuf = next;
			dp_verbose_debug("drop raw frame");
			DP_STATS_INC(soc, rx.err.raw_frm_drop, 1);
			continue;
		}

		dp_rx_trace_pkt(txrx_peer, nbuf);

		rx_bufs_used++;

		/* MLD Link Peer Statistics support */
		if (txrx_peer->is_mld_peer && rx_pdev->link_peer_stats) {
			link_id = dp_rx_get_stats_arr_idx_from_link_id(
								nbuf,
								txrx_peer);
		} else {
			link_id = 0;
		}

		dp_rx_set_nbuf_band(nbuf, txrx_peer, link_id);

		/* when hlos tid override is enabled, save tid in
		 * skb->priority
		 */
		if (qdf_unlikely(vdev->skip_sw_tid_classification &
					DP_TXRX_HLOS_TID_OVERRIDE_ENABLED))
			qdf_nbuf_set_priority(nbuf, tid);

		DP_RX_TID_SAVE(nbuf, tid);
		if (qdf_unlikely(dsf) || qdf_unlikely(peer_ext_stats) ||
		    dp_rx_pkt_tracepoints_enabled())
			qdf_nbuf_set_timestamp(nbuf);

		if (qdf_likely(old_tid != tid)) {
			tid_stats =
		&rx_pdev->stats.tid_stats.tid_rx_stats[reo_ring_num][tid];
			old_tid = tid;
		}

		/*
		 * Check if DMA completed -- msdu_done is the last bit
		 * to be written
		 */
		if (qdf_unlikely(!qdf_nbuf_is_rx_chfrag_cont(nbuf) &&
				 !hal_rx_attn_msdu_done_get(hal_soc, rx_tlv_hdr))) {
			DP_STATS_INC(soc, rx.err.msdu_done_fail, 1);
			dp_rx_msdu_done_failure_debug_bn(soc, nbuf);
			hal_rx_dump_pkt_tlvs(hal_soc, rx_tlv_hdr,
					     QDF_TRACE_LEVEL_INFO);
			tid_stats->fail_cnt[MSDU_DONE_FAILURE]++;
			dp_rx_nbuf_free(nbuf);
			nbuf = next;
			continue;
		}

		DP_HIST_PACKET_COUNT_INC(vdev->pdev->pdev_id);
		dp_ipa_rx_print_opt_dp_pkt(soc, nbuf, DP_RX_PATH_REO);
		/*
		 * First IF condition:
		 * The below condition happens when an MSDU is spread
		 * across multiple buffers. This can happen in two cases
		 * 1. The nbuf size is smaller then the received msdu.
		 *    ex: we have set the nbuf size to 2048 during
		 *        nbuf_alloc. but we received an msdu which is
		 *        2304 bytes in size then this msdu is spread
		 *        across 2 nbufs.
		 *
		 * 2. AMSDUs when RAW mode is enabled.
		 *    ex: 1st MSDU is in 1st nbuf and 2nd MSDU is spread
		 *        across 1st nbuf and 2nd nbuf and last MSDU is
		 *        spread across 2nd nbuf and 3rd nbuf.
		 *
		 * for these scenarios let us create a skb frag_list and
		 * append these buffers till the last MSDU of the AMSDU
		 * Second condition:
		 * This is the most likely case, we receive 802.3 pkts
		 * decapsulated by HW, here we need to set the pkt length.
		 */
		if (qdf_nbuf_is_rx_chfrag_cont(nbuf)) {
			msdu_len = QDF_NBUF_CB_RX_PKT_LEN(nbuf);
			nbuf = dp_rx_sg_create(soc, nbuf, true);
			next = nbuf->next;

			if (qdf_nbuf_is_raw_frame(nbuf)) {
				DP_STATS_INC(vdev->pdev, rx_raw_pkts, 1);
				DP_PEER_PER_PKT_STATS_INC_PKT(txrx_peer,
							      rx.raw, 1,
							      msdu_len,
							      link_id);
			} else {
				DP_STATS_INC(soc, rx.err.scatter_msdu, 1);

				if (!dp_rx_is_sg_supported()) {
					dp_rx_nbuf_free(nbuf);
					dp_info_rl("sg msdu len %d, dropped",
						   msdu_len);
					nbuf = next;
					continue;
				}
			}
		} else {
			l3_pad = hal_rx_get_l3_pad_bytes_be(nbuf, rx_tlv_hdr);
			msdu_len = QDF_NBUF_CB_RX_PKT_LEN(nbuf);
			pkt_len = msdu_len + l3_pad + soc->rx_pkt_tlv_size;

			qdf_nbuf_set_pktlen(nbuf, pkt_len);
			dp_rx_skip_tlvs(soc, nbuf, l3_pad);
		}

		if (vdev->opmode == wlan_op_mode_passthru) {
			if (next)
				qdf_nbuf_set_next(nbuf, NULL);
			if (dp_rx_deliver_raw_passthru(soc, vdev, txrx_peer,
						       nbuf, rx_tlv_hdr))
				dp_rx_nbuf_free(nbuf);
			nbuf = next;
			continue;
		}

		dp_rx_send_pktlog(soc, rx_pdev, nbuf, QDF_TX_RX_STATUS_OK);

		/*
		 * Drop non-EAPOL frames from unauthorized peer.
		 */
		if (qdf_likely(txrx_peer) &&
		    qdf_unlikely(!txrx_peer->authorize) &&
		    !qdf_nbuf_is_raw_frame(nbuf)) {
			bool is_eapol = qdf_nbuf_is_ipv4_eapol_pkt(nbuf) ||
					qdf_nbuf_is_ipv4_wapi_pkt(nbuf);

			if (!is_eapol) {
				DP_PEER_PER_PKT_STATS_INC(txrx_peer,
							  rx.peer_unauth_rx_pkt_drop,
							  1, link_id);
				dp_verbose_debug("drop by unauthorized peer");
				dp_rx_nbuf_free(nbuf);
				nbuf = next;
				continue;
			}
		}

		dp_rx_cksum_offload(vdev->pdev, nbuf, rx_tlv_hdr);

		if (qdf_unlikely(!rx_pdev->rx_fast_flag)) {
			/*
			 * process frame for mulitpass phrase processing
			 */
			if (qdf_unlikely(vdev->multipass_en)) {
				if (dp_rx_multipass_process(txrx_peer, nbuf,
							    tid) == false) {
					DP_PEER_PER_PKT_STATS_INC
						(txrx_peer,
						 rx.multipass_rx_pkt_drop,
						 1, link_id);
					dp_verbose_debug("drop multi pass");
					dp_rx_nbuf_free(nbuf);
					nbuf = next;
					continue;
				}
			}
		}

		if (qdf_likely(vdev->rx_decap_type ==
			       htt_cmn_pkt_type_ethernet) &&
		    qdf_likely(!vdev->mesh_vdev)) {
			dp_rx_wds_learn(soc, vdev,
					rx_tlv_hdr,
					txrx_peer,
					nbuf);
		}

		dp_rx_msdu_stats_update(soc, nbuf, rx_tlv_hdr, txrx_peer,
					reo_ring_num, tid_stats, link_id);

		if (qdf_likely(vdev->rx_decap_type ==
			       htt_cmn_pkt_type_ethernet) &&
		    qdf_likely(!vdev->mesh_vdev)) {
			/* Intrabss-fwd */
			if (dp_rx_check_ap_bridge(vdev))
				if (dp_rx_intrabss_fwd_be(soc, txrx_peer,
							  rx_tlv_hdr,
							  nbuf,
							  link_id)) {
					nbuf = next;
					tid_stats->intrabss_cnt++;
					continue; /* Get next desc */
				}
		}

		dp_rx_fill_gro_info(soc, rx_tlv_hdr, nbuf, &rx_ol_pkt_cnt);

		dp_rx_mark_first_packet_after_wow_wakeup(vdev->pdev, rx_tlv_hdr,
							 nbuf);

		dp_rx_update_stats(soc, nbuf);

		dp_pkt_add_timestamp(txrx_peer->vdev, QDF_PKT_RX_DRIVER_ENTRY,
				     qtime, nbuf);

		qdf_nbuf_set_rx_flow_idx_valid(nbuf,
				!hal_rx_msdu_flow_idx_invalid_be(rx_tlv_hdr));
		dp_rx_list_append(vdev, nbuf, &deliver_list_head,
				  &deliver_list_tail, DP_RX_FAST_LIST_ARG);

		DP_PEER_TO_STACK_INCC_PKT(txrx_peer, 1,
					  QDF_NBUF_CB_RX_PKT_LEN(nbuf),
					  enh_flag);
		DP_PEER_PER_PKT_STATS_INC_PKT(txrx_peer,
					      rx.rx_success, 1,
					      QDF_NBUF_CB_RX_PKT_LEN(nbuf),
					      link_id);

		if (qdf_unlikely(txrx_peer->in_twt))
			DP_PEER_PER_PKT_STATS_INC_PKT(txrx_peer,
						      rx.to_stack_twt, 1,
						      QDF_NBUF_CB_RX_PKT_LEN(nbuf),
						      link_id);

		tid_stats->delivered_to_stack++;
		nbuf = next;
	}

	DP_RX_DELIVER_TO_STACK(soc, vdev, txrx_peer, peer_id,
			       pkt_capture_offload,
			       deliver_list_head,
			       deliver_list_tail);
	dp_rx_deliver_fast_list(soc, vdev, txrx_peer, peer_id,
				pkt_capture_offload,
				DP_RX_FAST_LIST_ARG);
	/*
	 * If we are processing in near-full condition, there are 3 scenario
	 * 1) Ring entries has reached critical state
	 * 2) Ring entries are still near high threshold
	 * 3) Ring entries are below the safe level
	 *
	 * One more loop will move the state to normal processing and yield
	 */
	if (ring_near_full && quota)
		goto more_data;

	if (dp_rx_enable_eol_data_check(soc) && rx_bufs_used) {
		if (quota) {
			num_pending =
				dp_rx_srng_get_num_pending(hal_soc,
							   hal_ring_hdl,
							   num_entries,
							   &near_full);
			if (num_pending) {
				DP_STATS_INC(soc, rx.hp_oos2, 1);

				if (!hif_exec_should_yield(scn, intr_id))
					goto more_data;

				if (qdf_unlikely(near_full)) {
					DP_STATS_INC(soc, rx.near_full, 1);
					goto more_data;
				}
			}
		}

		if (vdev && vdev->osif_fisa_flush)
			vdev->osif_fisa_flush(soc, reo_ring_num);

		if (vdev && vdev->osif_gro_flush && rx_ol_pkt_cnt) {
			vdev->osif_gro_flush(vdev->osif_vdev,
					     reo_ring_num);
		}
	}

	if (qdf_likely(txrx_peer))
		dp_txrx_peer_unref_delete(txrx_ref_handle, DP_MOD_ID_RX);

	/* Update histogram statistics by looping through pdev's */
	DP_RX_HIST_STATS_PER_PDEV();

	return rx_bufs_used; /* Assume no scale factor for now */
}

/**
 * dp_rx_handle_rxdma_err_msdu_buf_bn() - Handle RXDMA error for MSDU buffer
 * @soc: DP SOC handle
 * @ring_desc: ring descriptor
 * @rxdma_err_status: RXDMA error status
 * @rxdma_error_code: RXDMA error code
 *
 * This function handles RXDMA error processing for MSDU buffer descriptor
 * types when RXDMA error is detected.
 *
 * Return: number of buffers processed
 */
static uint32_t
dp_rx_handle_rxdma_err_msdu_buf_bn(struct dp_soc *soc,
				   hal_ring_desc_t ring_desc,
				   uint8_t rxdma_err_status,
				   uint32_t rxdma_error_code)
{
	struct dp_rx_desc *rx_desc = NULL;
	qdf_nbuf_t nbuf;
	uint32_t rx_buf_cookie;
	uint8_t cc_status;
	uint16_t peer_id;
	uint8_t *rx_tlv_hdr;
	struct dp_pdev *pdev;
	uint8_t rx_desc_pool_id;
	uint32_t rx_bufs_used = 0;
	uint8_t is_ctrl_refill = 0;

	/* Check if RXDMA error is detected for non-link desc */
	if (rxdma_err_status != HAL_RXDMA_ERROR_DETECTED)
		return 0;

	dp_info_rl("Got non-link desc with RXDMA ERROR: %d", rxdma_error_code);

	cc_status = HAL_RX_REO_CC_STATUS_GET_BN(ring_desc);
	/* cookie conversion status 1, fetch VA directly */
	if (qdf_likely(cc_status)) {
		rx_desc = (struct dp_rx_desc *)
				hal_rx_get_reo_desc_va(ring_desc);
	} else {
		rx_desc = NULL;
		rx_buf_cookie = HAL_RX_BUF_COOKIE_GET(ring_desc);
		dp_rx_desc_sw_cc_check(soc, rx_buf_cookie, &rx_desc);
	}

	if (qdf_unlikely(!rx_desc || !rx_desc->in_use)) {
		dp_info_rl("Invalid rx_desc or not in use");
		return 0;
	}

	nbuf = rx_desc->nbuf;
	if (qdf_unlikely(!nbuf)) {
		dp_info_rl("nbuf is NULL");
		return 0;
	}

	/* Unmap the buffer */
	dp_rx_nbuf_unmap(soc, rx_desc, 0);
	rx_bufs_used++;

	/* Copy descriptor info to nbuf control block before getting peer_id */
	dp_rx_copy_desc_info_in_nbuf_cb(soc, ring_desc, nbuf,
					0, &is_ctrl_refill);

	/* Get peer_id and other info from nbuf */
	rx_tlv_hdr = qdf_nbuf_data(nbuf);
	peer_id = dp_rx_get_peer_id_be(nbuf);
	rx_desc_pool_id = rx_desc->pool_id;
	pdev = soc->pdev_list[0];

	/* Add rx_desc to free list */
	dp_rx_add_to_free_desc_list(&pdev->free_list_head,
				    &pdev->free_list_tail, rx_desc);

	/* Handle the RXDMA error using the existing function */
	dp_rx_handle_nbuf_rxdma_err_bn(pdev, nbuf, peer_id, rxdma_error_code,
				       rx_tlv_hdr, rx_desc_pool_id);

	return rx_bufs_used;
}

/**
 * dp_rx_rxdma_err_entry_process_bn() - Handles for RXDMA error
 *                                      entry processing
 * @soc: core txrx main context
 * @ring_desc: opaque pointer to the REO error ring descriptor
 * @mpdu_desc_info: pointer to mpdu level description info
 * @link_desc_va: pointer to msdu_link_desc virtual address
 * @err_code: reo error code fetched from ring entry
 *
 * Function to handle msdus fetched from msdu link desc, currently
 * support REO error NULL queue, 2K jump, OOR.
 *
 * Return: msdu count processed
 */
static uint32_t
dp_rx_rxdma_err_entry_process_bn(struct dp_soc *soc,
				 void *ring_desc,
				 struct hal_rx_mpdu_desc_info *mpdu_desc_info,
				 void *link_desc_va,
				 enum hal_rxdma_error_code err_code)
{
	uint32_t rx_bufs_used = 0;
	struct dp_pdev *pdev = soc->pdev_list[0];
	int i;
	uint8_t *rx_tlv_hdr_last;
	uint16_t peer_id;
	struct dp_rx_desc *rx_desc;
	struct rx_desc_pool *rx_desc_pool;
	qdf_nbuf_t nbuf;
	qdf_nbuf_t next_nbuf;
	struct hal_buf_info buf_info;
	struct hal_rx_msdu_list msdu_list;
	uint16_t num_msdus;
	struct buffer_addr_info cur_link_desc_addr_info = { 0 };
	struct buffer_addr_info next_link_desc_addr_info = { 0 };
	/* First field in REO Dst ring Desc is buffer_addr_info */
	void *buf_addr_info = ring_desc;
	qdf_nbuf_t head_nbuf = NULL;
	qdf_nbuf_t tail_nbuf = NULL;
	uint16_t msdu_processed = 0;
	bool ret;
	uint8_t rx_desc_pool_id;
	hal_ring_handle_t hal_ring_hdl = soc->reo_exception_ring.hal_srng;
	bool msdu_dropped = false;

	peer_id = dp_rx_peer_metadata_peer_id_get(
					soc, mpdu_desc_info->peer_meta_data);
more_msdu_link_desc:
	hal_rx_msdu_list_get(soc->hal_soc, link_desc_va, &msdu_list,
			     &num_msdus);
	for (i = 0; i < num_msdus; i++) {
		rx_desc = soc->arch_ops.dp_rx_desc_cookie_2_va(
						soc,
						msdu_list.sw_cookie[i]);

		if (dp_assert_always_internal_stat(rx_desc, soc,
						   rx.err.reo_err_rx_desc_null))
			continue;

		nbuf = rx_desc->nbuf;

		/*
		 * this is a unlikely scenario where the host is reaping
		 * a descriptor which it already reaped just a while ago
		 * but is yet to replenish it back to HW.
		 * In this case host will dump the last 128 descriptors
		 * including the software descriptor rx_desc and assert.
		 */
		if (qdf_unlikely(!rx_desc->in_use) ||
		    qdf_unlikely(!nbuf)) {
			DP_RX_ERR_HANDLE_DESC_DUP(soc, hal_ring_hdl,
						  ring_desc, rx_desc);
			/* ignore duplicate RX desc and continue to process */
			/* Pop out the descriptor */
			msdu_dropped = true;
			continue;
		}

		ret = dp_rx_desc_paddr_sanity_check(rx_desc,
						    msdu_list.paddr[i]);
		if (!ret) {
			DP_STATS_INC(soc, rx.err.nbuf_sanity_fail, 1);
			rx_desc->in_err_state = 1;
			msdu_dropped = true;
			continue;
		}

		rx_desc_pool_id = rx_desc->pool_id;
		rx_desc_pool = &soc->rx_desc_buf[rx_desc_pool_id];

		dp_rx_buf_smmu_mapping_lock(soc);
		dp_rx_nbuf_unmap_pool(soc, rx_desc_pool, nbuf);
		rx_desc->unmapped = 1;
		dp_rx_buf_smmu_mapping_unlock(soc);

		QDF_NBUF_CB_RX_PKT_LEN(nbuf) = msdu_list.msdu_info[i].msdu_len;
		rx_bufs_used++;
		dp_rx_add_to_free_desc_list(&pdev->free_list_head,
					    &pdev->free_list_tail, rx_desc);

		DP_RX_LIST_APPEND(head_nbuf, tail_nbuf, nbuf);

		if (qdf_unlikely(msdu_list.msdu_info[i].msdu_flags &
				 HAL_MSDU_F_MSDU_CONTINUATION)) {
			qdf_nbuf_set_rx_chfrag_cont(nbuf, 1);
			continue;
		}

		if (dp_rx_buffer_pool_refill(soc, head_nbuf,
					     rx_desc_pool_id)) {
			/* MSDU queued back to the pool */
			msdu_dropped = true;
			head_nbuf = NULL;
			goto process_next_msdu;
		}

		rx_tlv_hdr_last = qdf_nbuf_data(tail_nbuf);

		if (qdf_unlikely(head_nbuf != tail_nbuf)) {
			/*
			 * For SG case, only the length of last skb is valid
			 * as HW only populate the msdu_len for last msdu
			 * in rx link descriptor, use the length from
			 * last skb to overwrite the head skb for further
			 * SG processing.
			 */
			QDF_NBUF_CB_RX_PKT_LEN(head_nbuf) =
					QDF_NBUF_CB_RX_PKT_LEN(tail_nbuf);
			nbuf = dp_rx_sg_create(soc, head_nbuf, true);
			qdf_nbuf_set_is_frag(nbuf, 1);
			DP_STATS_INC(soc, rx.err.reo_err_oor_sg_count, 1);
		}
		head_nbuf = NULL;

		dp_rx_handle_nbuf_rxdma_err_bn(pdev, nbuf, peer_id, err_code,
					       rx_tlv_hdr_last,
					       rx_desc_pool_id);
process_next_msdu:
		nbuf = head_nbuf;
		while (nbuf) {
			next_nbuf = qdf_nbuf_next(nbuf);
			dp_rx_nbuf_free(nbuf);
			nbuf = next_nbuf;
		}
		msdu_processed++;
		head_nbuf = NULL;
		tail_nbuf = NULL;
	}

	/*
	 * If the msdu's are spread across multiple link-descriptors,
	 * we cannot depend solely on the msdu_count(e.g., if msdu is
	 * spread across multiple buffers).Hence, it is
	 * necessary to check the next link_descriptor and release
	 * all the msdu's that are part of it.
	 */
	hal_rx_get_next_msdu_link_desc_buf_addr_info(
			link_desc_va,
			&next_link_desc_addr_info);

	if (hal_rx_is_buf_addr_info_valid(
				&next_link_desc_addr_info)) {
		/* Clear the next link desc info for the current link_desc */
		hal_rx_clear_next_msdu_link_desc_buf_addr_info(link_desc_va);
		dp_rx_link_desc_return_by_addr(
				soc,
				buf_addr_info,
				HAL_BM_ACTION_PUT_IN_IDLE_LIST);

		hal_rx_buffer_addr_info_get_paddr(
				&next_link_desc_addr_info,
				&buf_info);
		/* buffer_addr_info is the first element of ring_desc */
		hal_rx_buf_cookie_rbm_get(soc->hal_soc,
					  (uint32_t *)&next_link_desc_addr_info,
					  &buf_info);
		link_desc_va =
			dp_rx_cookie_2_link_desc_va(soc, &buf_info);
		cur_link_desc_addr_info = next_link_desc_addr_info;
		buf_addr_info = &cur_link_desc_addr_info;

		goto more_msdu_link_desc;
	}

	dp_rx_link_desc_return_by_addr(soc, buf_addr_info,
				       HAL_BM_ACTION_PUT_IN_IDLE_LIST);
	if (qdf_unlikely(msdu_processed != mpdu_desc_info->msdu_count))
		DP_STATS_INC(soc, rx.err.msdu_count_mismatch, 1);

	return rx_bufs_used;
}

#ifdef DRIVER_PASSTHRU_MODE
/**
 * dp_rx_err_process_passthru_msdu_bn() - Process passthru msdu buffers
 *  received on rx err ring, BN variant
 * @soc: DP SoC handle
 * @hal_ring_hdl: rx err ring handle, used to reap additional ring entries
 *                belonging to the same scattered MSDU
 * @ring_desc: error ring descriptor
 * @mpdu_desc_info: mpdu descriptor information
 * @num_bufs_reaped: output param, number of ring buffers reaped by this call
 *
 * This is the BN ring-traversal driver -- it owns advancing ring_desc via
 * hal_srng_dst_get_next()/hal_srng_dst_peek(), while the per-buffer
 * reap/deliver logic it calls (dp_rx_err_reap_one_passthru_buf(),
 * dp_rx_err_deliver_passthru_sg_buf()) is common across BE and BN.
 *
 * Return: lmac id if the buffer was a passthru MSDU, MAX_PDEV_CNT otherwise
 */
static int
dp_rx_err_process_passthru_msdu_bn(struct dp_soc *soc,
				   hal_ring_handle_t hal_ring_hdl,
				   hal_ring_desc_t ring_desc,
				   struct hal_rx_mpdu_desc_info *mpdu_desc_info,
				   uint32_t *num_bufs_reaped)
{
	hal_soc_handle_t hal_soc = soc->hal_soc;
	dp_txrx_ref_handle txrx_ref_handle = NULL;
	uint32_t peer_meta_data = mpdu_desc_info->peer_meta_data;
	struct dp_txrx_peer *txrx_peer = NULL;
	qdf_nbuf_t head_nbuf = NULL;
	qdf_nbuf_t tail_nbuf = NULL;
	hal_ring_desc_t cur_desc = ring_desc;
	bool is_cont = false;
	uint8_t lmac_id = 0;
	struct dp_pdev *pdev;

	*num_bufs_reaped = 0;

	/*
	 * Process this buffer if either the passthru bit is set in
	 * peer_meta_data, or a live passthru txrx_peer is found. The peer
	 * may be unresolvable (e.g. already torn down) even though the
	 * passthru bit is set -- dp_rx_err_deliver_passthru_sg_buf() falls
	 * back to searching the pdev's vdev list by opmode in that case.
	 */
	txrx_peer = dp_rx_peer_mdata_get_passthru_peer_ref(soc,
							   &txrx_ref_handle,
							   peer_meta_data,
							   DP_MOD_ID_RX_ERR);
	if (!txrx_peer && !dp_rx_peer_metadata_passthru_pkt_get(soc,
								peer_meta_data))
		return MAX_PDEV_CNT;

	do {
		if (QDF_IS_STATUS_ERROR(
			dp_rx_err_reap_one_passthru_buf(soc, cur_desc,
							&is_cont, &head_nbuf,
							&tail_nbuf, &lmac_id,
							num_bufs_reaped))) {
			if (!*num_bufs_reaped) {
				lmac_id = MAX_PDEV_CNT;
				goto exit;
			}

			break;
		}

		if (!is_cont)
			break;

		hal_srng_dst_get_next(hal_soc, hal_ring_hdl);
		cur_desc = hal_srng_dst_peek(hal_soc, hal_ring_hdl);
		if (!cur_desc) {
			/*
			 * Cheap peek (against the cached_hp latched once at
			 * the top of this dp_rx_err_process_bn() pass) found
			 * nothing, but we're still mid-chain. Before giving
			 * up, pay for exactly one sync'd re-check (live HW
			 * HP register read) -- if HW posted the rest of the
			 * chain after that stale snapshot was taken, this
			 * updates cached_hp and lets us finish the chain in
			 * this same call instead of splitting it across two
			 * passes (which today has no resume path and would
			 * mis-deliver the terminal buffer as its own
			 * standalone MSDU). Doing this only here -- not on
			 * every iteration -- keeps the common case (chain
			 * fully visible already) free of extra register
			 * reads.
			 */
			if (hal_srng_dst_num_valid(hal_soc, hal_ring_hdl, 1))
				cur_desc = hal_srng_dst_peek(hal_soc,
							     hal_ring_hdl);
		}
	} while (cur_desc);

	if (is_cont) {
		/*
		 * Either the ring was drained before the terminal buffer
		 * arrived, or a later buffer in the chain was invalid.
		 * Buffers already reaped above are already unmapped and
		 * queued for replenish -- drop them and report what was
		 * actually consumed instead of asking the caller to retry.
		 */
		dp_rx_err_passthru_sg_free(head_nbuf);
	} else {
		pdev = dp_get_pdev_for_lmac_id(soc, lmac_id);
		dp_rx_err_deliver_passthru_sg_buf(pdev, head_nbuf, tail_nbuf,
						  txrx_peer);
	}

exit:
	if (txrx_ref_handle)
		dp_txrx_peer_unref_delete(txrx_ref_handle, DP_MOD_ID_RX_ERR);
	return lmac_id;
}
#else
static inline int
dp_rx_err_process_passthru_msdu_bn(struct dp_soc *soc,
				   hal_ring_handle_t hal_ring_hdl,
				   hal_ring_desc_t ring_desc,
				   struct hal_rx_mpdu_desc_info *mpdu_desc_info,
				   uint32_t *num_bufs_reaped)
{
	*num_bufs_reaped = 0;
	return MAX_PDEV_CNT;
}
#endif /* DRIVER_PASSTHRU_MODE */

uint32_t
dp_rx_err_process_bn(struct dp_intr *int_ctx, struct dp_soc *soc,
		     hal_ring_handle_t hal_ring_hdl, uint32_t quota)
{
	hal_ring_desc_t ring_desc;
	hal_soc_handle_t hal_soc;
	uint32_t count = 0;
	uint32_t rx_bufs_used = 0;
	uint32_t rx_bufs_reaped = 0;
	uint8_t buf_type;
	uint8_t reo_err_status, rxdma_err_status;
	struct hal_rx_mpdu_desc_info mpdu_desc_info;
	struct hal_buf_info hbi;
	struct dp_pdev *dp_pdev;
	void *link_desc_va;
	struct hal_rx_msdu_list msdu_list; /* MSDU's per MPDU */
	uint16_t num_msdus;
	struct dp_rx_desc *rx_desc = NULL;
	bool ret;
	uint32_t reo_error_code = 0;
	uint32_t rxdma_error_code = 0;
	int max_reap_limit = dp_rx_get_loop_pkt_limit(soc);
	uint16_t peer_id;
	struct dp_txrx_peer *txrx_peer = NULL;
	dp_txrx_ref_handle txrx_ref_handle = NULL;
	uint32_t num_pending, num_entries;
	bool near_full;
	QDF_STATUS status;
	uint8_t mac_id = 0;

	/* Debug -- Remove later */
	qdf_assert(soc && hal_ring_hdl);

	hal_soc = soc->hal_soc;

	/* Debug -- Remove later */
	qdf_assert(hal_soc);
	num_entries = hal_srng_get_num_entries(hal_soc, hal_ring_hdl);
	dp_pdev = soc->pdev_list[0];

more_data:
	dp_srng_access_start(int_ctx, soc, hal_ring_hdl);
	hal_srng_update_ring_usage_wm_no_lock(soc->hal_soc, hal_ring_hdl);

	while (qdf_likely(quota-- && (ring_desc =
				hal_srng_dst_peek(hal_soc,
						  hal_ring_hdl)))) {
		status = dp_rx_ring_desc_validate(ring_desc);
		if (qdf_unlikely(QDF_IS_STATUS_ERROR(status))) {
			DP_STATS_INC(soc, rx.err.stale_rx_desc, 1);
			break;
		}

		DP_STATS_INC(soc, rx.err_ring_pkts, 1);
		reo_err_status = hal_rx_err_status_get(hal_soc, ring_desc);
		rxdma_err_status = HAL_RX_RXDMA_ERR_STATUS_GET_BN(ring_desc);

		buf_type = hal_rx_reo_buf_type_get(hal_soc, ring_desc);

		if (reo_err_status == HAL_REO_ERROR_DETECTED)
			reo_error_code = hal_rx_get_reo_error_code(
							hal_soc, ring_desc);

		if (rxdma_err_status == HAL_RXDMA_ERROR_DETECTED ||
		    rxdma_err_status == HAL_RXDMA_RX_FLUSH)
			rxdma_error_code =
				HAL_RX_RXDMA_ERR_CODE_GET_BN(ring_desc);

		qdf_mem_set(&mpdu_desc_info, sizeof(mpdu_desc_info), 0);

		hal_rx_mpdu_desc_info_get(hal_soc, ring_desc,
					  &mpdu_desc_info);

		/* For REO error ring, only MSDU LINK DESC is expected. */
		if (qdf_unlikely(buf_type != HAL_RX_REO_MSDU_LINK_DESC_TYPE)) {
			int lmac_id;
			uint32_t num_bufs_reaped = 0;

			lmac_id = dp_rx_err_process_passthru_msdu_bn(
					soc, hal_ring_hdl, ring_desc,
					&mpdu_desc_info, &num_bufs_reaped);
			if (lmac_id >= 0 && lmac_id < MAX_PDEV_CNT) {
				rx_bufs_reaped += num_bufs_reaped;
				goto next_entry;
			}

			/* Try to handle RXDMA error for MSDU buffer */
			count = dp_rx_handle_rxdma_err_msdu_buf_bn(
					soc, ring_desc, rxdma_err_status,
					rxdma_error_code);
			if (count > 0) {
				rx_bufs_reaped += count;
				goto next_entry;
			}

			lmac_id = dp_rx_err_exception(soc, ring_desc);
			if (lmac_id >= 0)
				rx_bufs_reaped += 1;
			goto next_entry;
		}

		if (!mpdu_desc_info.msdu_count) {
			dp_err_rl("msdu_count is 0 !!");
			DP_STATS_INC(soc, rx.err.msdu_count_zero, 1);
			dp_rx_link_desc_return(soc, ring_desc,
					       HAL_BM_ACTION_PUT_IN_IDLE_LIST);
			goto next_entry;
		}

		hal_rx_buf_cookie_rbm_get(hal_soc, (uint32_t *)ring_desc,
					  &hbi);
		/*
		 * check for the magic number in the sw cookie
		 */
		qdf_assert_always((hbi.sw_cookie >> LINK_DESC_ID_SHIFT) &
					soc->link_desc_id_start);

		hal_rx_reo_buf_paddr_get(soc->hal_soc, ring_desc, &hbi);
		link_desc_va = dp_rx_cookie_2_link_desc_va(soc, &hbi);
		hal_rx_msdu_list_get(soc->hal_soc, link_desc_va, &msdu_list,
				     &num_msdus);
		if (!num_msdus ||
		    !dp_rx_is_sw_cookie_valid(soc, msdu_list.sw_cookie[0])) {
			dp_info_rl("Invalid MSDU info num_msdus %u cookie: 0x%x",
				   num_msdus, msdu_list.sw_cookie[0]);
			dp_rx_link_desc_return(soc, ring_desc,
					       HAL_BM_ACTION_PUT_IN_IDLE_LIST);
			goto next_entry;
		}

		dp_rx_err_ring_record_entry(soc, msdu_list.paddr[0],
					    msdu_list.sw_cookie[0],
					    msdu_list.rbm[0]);
		// TODO - BE- Check if the RBM is to be checked for all chips
		if (qdf_unlikely((msdu_list.rbm[0] !=
					dp_rx_get_rx_bm_id(soc)) &&
				 (msdu_list.rbm[0] !=
				  soc->idle_link_bm_id) &&
				 (msdu_list.rbm[0] !=
					dp_rx_get_defrag_bm_id(soc)))) {
			/* TODO */
			/* Call appropriate handler */
			if (!wlan_cfg_get_dp_soc_nss_cfg(soc->wlan_cfg_ctx)) {
				DP_STATS_INC(soc, rx.err.invalid_rbm, 1);
				dp_rx_err_err("%pK: Invalid RBM %d",
					      soc, msdu_list.rbm[0]);
			}

			/* Return link descriptor through WBM ring (SW2WBM)*/
			dp_rx_link_desc_return(
					soc, ring_desc,
					HAL_BM_ACTION_RELEASE_MSDU_LIST);
			goto next_entry;
		}

		rx_desc = soc->arch_ops.dp_rx_desc_cookie_2_va(
						soc,
						msdu_list.sw_cookie[0]);
		qdf_assert_always(rx_desc);
		mac_id = rx_desc->pool_id;

		if (mpdu_desc_info.bar_frame) {
			qdf_assert_always(mpdu_desc_info.msdu_count == 1);

			dp_rx_bar_frame_handle(soc, ring_desc, rx_desc,
					       &mpdu_desc_info, reo_err_status,
					       reo_error_code);

			rx_bufs_reaped += 1;
			goto next_entry;
		}

		if (mpdu_desc_info.mpdu_flags & HAL_MPDU_F_FRAGMENT) {
			/*
			 * We only handle one msdu per link desc for fragmented
			 * case. We drop the msdus and release the link desc
			 * back if there are more than one msdu in link desc.
			 */
			if (qdf_unlikely(num_msdus > 1)) {
				count = dp_rx_msdus_drop(soc, ring_desc,
							 &mpdu_desc_info,
							 &mac_id, false);
				rx_bufs_reaped += count;
				goto next_entry;
			}

			/*
			 * this is a unlikely scenario where the host is reaping
			 * a descriptor which it already reaped just a while ago
			 * but is yet to replenish it back to HW.
			 * In this case host will dump the last 128 descriptors
			 * including the software descriptor rx_desc and assert.
			 */

			if (qdf_unlikely(!rx_desc->in_use)) {
				DP_RX_ERR_HANDLE_DESC_DUP(soc, hal_ring_hdl,
							  ring_desc, rx_desc);
				/* ignore duplicate RX desc and continue */
				/* Pop out the descriptor */
				goto next_entry;
			}

			ret = dp_rx_desc_paddr_sanity_check(rx_desc,
							    msdu_list.paddr[0]);
			if (!ret) {
				DP_STATS_INC(soc, rx.err.nbuf_sanity_fail, 1);
				rx_desc->in_err_state = 1;
				goto next_entry;
			}

			count = dp_rx_frag_handle(soc,
						  ring_desc, &mpdu_desc_info,
						  rx_desc, &mac_id, quota);

			rx_bufs_reaped += count;
			DP_STATS_INC(soc, rx.rx_frags, 1);

			peer_id = dp_rx_peer_metadata_peer_id_get(
					soc,
					mpdu_desc_info.peer_meta_data);
			txrx_peer =
				dp_tgt_txrx_peer_get_ref_by_id(soc, peer_id,
							       &txrx_ref_handle,
							       DP_MOD_ID_RX_ERR);
			if (txrx_peer) {
				DP_STATS_INC(txrx_peer->vdev,
					     rx.fragment_count, 1);
				dp_txrx_peer_unref_delete(txrx_ref_handle,
							  DP_MOD_ID_RX_ERR);
			}
			goto next_entry;
		}

		/*
		 * Expect RX errors to be handled after this point,
		 * (a) If both REO and RXDMA error is detected, then treat
		 * it as REO error since RXDMA is non-fatal.
		 * (b) Only if single RXDMA error is detected, then it's
		 * real RXDMA error which is forwarded by FW as host
		 * interested.
		 */

		if (reo_err_status == HAL_REO_ERROR_DETECTED) {
			if (!dp_vdev_is_passthru_mode(soc,
						      mpdu_desc_info.peer_meta_data))
				dp_info_rl("Got pkt with REO ERROR: %d",
					   reo_error_code);
			goto process_reo_err;
		} else if (rxdma_err_status == HAL_RXDMA_ERROR_DETECTED ||
			   (rxdma_err_status == HAL_RXDMA_RX_FLUSH &&
			    rxdma_error_code == HAL_RXDMA_ERR_FLUSH_REQUEST)) {
			if (!dp_vdev_is_passthru_mode(soc,
						      mpdu_desc_info.peer_meta_data))
				dp_info_rl("Got pkt with RXDMA ERROR: %d",
					   rxdma_error_code);
			goto process_rxdma_err;
		} else {
			dp_err_rl("Non of REO or RXDMA error is detected");
			qdf_trace_hex_dump(QDF_MODULE_ID_DP,
					   QDF_TRACE_LEVEL_ERROR,
					   ring_desc,
					   sizeof(struct reo_destination_ring));
			qdf_trigger_self_recovery(NULL,
						  QDF_RX_REG_PKT_ROUTE_ERR);
		}

process_reo_err:
		dp_ipa_rx_err_opt_dp_pkt(soc, ring_desc, link_desc_va,
					 DP_RX_PATH_REO_ERR);
		DP_STATS_INC(soc, rx.err.reo_error[reo_error_code], 1);
		switch (reo_error_code) {
		case HAL_REO_ERR_PN_CHECK_FAILED:
		case HAL_REO_ERR_PN_ERROR_HANDLING_FLAG_SET:
			DP_STATS_INC(dp_pdev, err.reo_error, 1);
			count = dp_rx_msdus_drop(soc,
						 ring_desc,
						 &mpdu_desc_info,
						 &mac_id, true);

			rx_bufs_reaped += count;
			break;
		case HAL_REO_ERR_REGULAR_FRAME_2K_JUMP:
		case HAL_REO_ERR_2K_ERROR_HANDLING_FLAG_SET:
		case HAL_REO_ERR_BAR_FRAME_2K_JUMP:
		case HAL_REO_ERR_REGULAR_FRAME_OOR:
		case HAL_REO_ERR_BAR_FRAME_OOR:
		case HAL_REO_ERR_QUEUE_DESC_ADDR_0:
			DP_STATS_INC(dp_pdev, err.reo_error, 1);
			count = dp_rx_reo_err_entry_process(
					soc,
					ring_desc,
					&mpdu_desc_info,
					link_desc_va,
					reo_error_code);

			rx_bufs_reaped += count;
			break;
		case HAL_REO_ERR_NON_BA_DUPLICATE:
			dp_rx_err_dup_frame(soc, &mpdu_desc_info);
			fallthrough;
		case HAL_REO_ERR_QUEUE_DESC_INVALID:
		case HAL_REO_ERR_AMPDU_IN_NON_BA:
		case HAL_REO_ERR_BA_DUPLICATE:
		case HAL_REO_ERR_BAR_FRAME_NO_BA_SESSION:
		case HAL_REO_ERR_BAR_FRAME_SN_EQUALS_SSN:
		case HAL_REO_ERR_QUEUE_DESC_BLOCKED_SET:

			count = dp_rx_msdus_drop(soc, ring_desc,
						 &mpdu_desc_info,
						 &mac_id, false);
			rx_bufs_reaped += count;
			break;
		default:
			/* Assert if unexpected error type */
			qdf_assert_always(0);
		}
		goto next_entry;

process_rxdma_err:
		dp_ipa_rx_err_opt_dp_pkt(soc, ring_desc, link_desc_va,
					 DP_RX_PATH_WBM_ERR);
		DP_STATS_INC(soc, rx.err.rxdma_error[rxdma_error_code], 1);
		DP_STATS_INC(dp_pdev, err.rxdma_error, 1);
		switch (rxdma_error_code) {
		/* Host interetsed */
		case HAL_RXDMA_ERR_DECRYPT:
		case HAL_RXDMA_ERR_TKIP_MIC:
		case HAL_RXDMA_ERR_UNENCRYPTED:
		case HAL_RXDMA_ERR_MSDU_LIMIT:
		case HAL_RXDMA_ERR_FLUSH_REQUEST:
			count = dp_rx_rxdma_err_entry_process_bn(
					soc, ring_desc, &mpdu_desc_info,
					link_desc_va, rxdma_error_code);
			rx_bufs_reaped += count;
			break;
		default:
			dp_err("Non expected RXDMA status %d, error code %d",
			       rxdma_err_status, rxdma_error_code);
			count = dp_rx_msdus_drop(soc, ring_desc,
						 &mpdu_desc_info,
						 &mac_id, false);
			rx_bufs_reaped += count;
		}
next_entry:
		dp_rx_ring_desc_invalidate(ring_desc);
		hal_srng_dst_get_next(hal_soc, hal_ring_hdl);

		if (dp_rx_reap_loop_pkt_limit_hit(soc, rx_bufs_reaped,
						  max_reap_limit))
			break;
	}

	dp_srng_access_end(int_ctx, soc, hal_ring_hdl);

	if (soc->rx.flags.defrag_timeout_check) {
		uint32_t now_ms =
			qdf_system_ticks_to_msecs(qdf_system_ticks());

		if (now_ms >= soc->rx.defrag.next_flush_ms)
			dp_rx_defrag_waitlist_flush(soc);
	}

	if (rx_bufs_reaped) {
		dp_rx_buffers_replenish_wrapper(soc, mac_id, rx_bufs_reaped,
						&dp_pdev->free_list_head,
						&dp_pdev->free_list_tail,
						false);
		rx_bufs_used += rx_bufs_reaped;
		rx_bufs_reaped = 0;
	}

	if (dp_rx_enable_eol_data_check(soc) && rx_bufs_used) {
		if (quota) {
			num_pending =
				dp_rx_srng_get_num_pending(hal_soc,
							   hal_ring_hdl,
							   num_entries,
							   &near_full);

			if (num_pending) {
				DP_STATS_INC(soc, rx.err.hp_oos2, 1);

				if (!hif_exec_should_yield(soc->hif_handle,
							   int_ctx->dp_intr_id))
					goto more_data;

				if (qdf_unlikely(near_full)) {
					DP_STATS_INC(soc, rx.err.near_full, 1);
					goto more_data;
				}
			}
		}
	}

	return rx_bufs_used; /* Assume no scale factor for now */
}

#ifdef FEATURE_DAL_DP_SUPPORT
/**
 * dp_rx_validate_and_fetch_rx_desc_bn() - BN-specific RX descriptor validation
 * @soc: DP SOC context
 * @ring_desc: HAL ring descriptor
 * @ring_id: Ring ID
 *
 * This function performs BN-specific validation and fetches the RX descriptor.
 * It includes all validation steps from error checking to descriptor sanity
 * and error handling with descriptor cleanup.
 *
 * Return: Pointer to rx_desc on success, NULL on failure
 */
struct dp_rx_desc *
dp_rx_validate_and_fetch_rx_desc_bn(struct dp_soc *soc,
				    hal_ring_desc_t ring_desc,
				    uint8_t ring_id)
{
	hal_soc_handle_t hal_soc = soc->hal_soc;
	struct dp_rx_desc *rx_desc = NULL;
	uint32_t rx_buf_cookie;
	QDF_STATUS status;
	enum hal_reo_error_status error;
	uint8_t buf_type;
	uint8_t cc_status;
	union dp_rx_desc_list_elem_t *head = NULL;
	union dp_rx_desc_list_elem_t *tail = NULL;
	struct rx_desc_pool *rx_desc_pool;
	uint8_t is_ctrl_refill = 0;

	error = HAL_RX_ERROR_STATUS_GET(ring_desc);
	if (qdf_unlikely(error == HAL_REO_ERROR_DETECTED)) {
		dp_rx_err("%pK: HAL RING 0x%pK:error %d", soc,
			  ring_desc, error);
		DP_STATS_INC(soc, rx.err.hal_reo_error[0], 1);
		qdf_assert(0);
		return NULL;
	}

	buf_type = hal_rx_reo_buf_type_get(hal_soc, ring_desc);
	if (qdf_unlikely(buf_type != HAL_RX_REO_MSDU_BUF_ADDR_TYPE)) {
		DP_STATS_INC(soc, rx.err.reo_err_msdu_buf_rcved, 1);
		dp_rx_err("msdu with wrong buffer type received!!!");
		qdf_assert(0);
		return NULL;
	}

	cc_status = HAL_RX_REO_CC_STATUS_GET_BN(ring_desc);
	if (qdf_likely(cc_status)) {
		rx_desc = (struct dp_rx_desc *)hal_rx_get_reo_desc_va(ring_desc);
	} else {
		rx_desc = NULL;
		rx_buf_cookie = HAL_RX_BUF_COOKIE_GET(ring_desc);
		dp_rx_desc_sw_cc_check(soc, rx_buf_cookie, &rx_desc);
	}

	dp_rx_ring_record_entry(soc, ring_id, ring_desc);

	status = dp_rx_desc_sanity(soc, hal_soc,
				   soc->reo_dest_ring[ring_id].hal_srng,
				   ring_desc, rx_desc);
	if (QDF_IS_STATUS_ERROR(status)) {
		if (qdf_unlikely(rx_desc && rx_desc->nbuf)) {
			qdf_assert_always(!rx_desc->unmapped);
			dp_rx_nbuf_unmap(soc, rx_desc, ring_id);
			dp_rx_buffer_pool_nbuf_free(soc, rx_desc->nbuf,
						    rx_desc->pool_id);
			goto err_free_desc;
		}
		qdf_assert(0);
		return NULL;
	}

	if (qdf_unlikely(!rx_desc->in_use)) {
		DP_STATS_INC(soc, rx.err.hal_reo_dest_dup, 1);
		dp_info_rl("Reaping rx_desc not in use!");
		dp_rx_dump_info_and_assert(soc, NULL, ring_desc, rx_desc);
		goto err_free_desc;
	}

	if (qdf_unlikely(!dp_rx_desc_check_magic(rx_desc))) {
		DP_STATS_INC(soc, rx.err.rx_desc_invalid_magic, 1);
		dp_rx_dump_info_and_assert(soc, NULL, ring_desc, rx_desc);
		goto err_free_desc;
	}

	dp_rx_copy_desc_info_in_nbuf_cb(soc, ring_desc,
					rx_desc->nbuf,
					ring_id,
					&is_ctrl_refill);

	return rx_desc;

err_free_desc:
	dp_rx_add_to_free_desc_list(&head, &tail, rx_desc);
	rx_desc_pool = &soc->rx_desc_buf[rx_desc->pool_id];
	dp_rx_add_desc_list_to_free_list(soc, &head, &tail,
					 rx_desc->pool_id, rx_desc_pool);
	return NULL;
}

/**
 * dp_dal_rx_process_nbuf_list_bn - Process a list of qdf_nbufs for RX path (BN arch, DAL mode)
 * @soc: DP SOC context
 * @nbuf_list: Head of the qdf_nbuf list to be processed
 * @reo_ring_num: REO ring number for statistics and flushing
 *
 * BN-architecture variant derived from dp_rx_process_bn third-loop logic.
 * Handles packet validation, multipass processing, stats updates, intrabss
 * forwarding, and delivery to the stack. Marks NBUF as DAL-owned to route
 * into DAL RX threads. No flow-tag/protocol-tag updates here (consistent
 * with BN path).
 *
 * Return: QDF_STATUS_SUCCESS or error code
 */
QDF_STATUS
dp_dal_rx_process_nbuf_list_bn(struct dp_soc *soc, qdf_nbuf_t nbuf_list,
			       uint8_t reo_ring_num)
{
	qdf_nbuf_t nbuf = nbuf_list;
	qdf_nbuf_t next;
	uint8_t *rx_tlv_hdr;
	uint16_t peer_id;
	uint8_t vdev_id;
	struct dp_vdev *vdev = NULL;
	struct dp_txrx_peer *txrx_peer = NULL;
	dp_txrx_ref_handle txrx_ref_handle = NULL;
	int32_t tid = 0;
	uint16_t msdu_len;
	uint32_t pkt_len;
	uint32_t l3_pad;
	qdf_nbuf_t deliver_list_head = NULL;
	qdf_nbuf_t deliver_list_tail = NULL;
	uint8_t pkt_capture_offload = 0;
	struct dp_pdev *rx_pdev = NULL;
	uint32_t dsf = 0;
	uint32_t old_tid = 0xff;
	uint8_t enh_flag = 0;
	uint8_t link_id = 0;
	struct cdp_tid_rx_stats *tid_stats = NULL;
	uint64_t current_time = 0;
	uint32_t rx_ol_pkt_cnt = 0;
	uint32_t peer_ext_stats;

	DP_HIST_INIT();

	if (qdf_unlikely(!soc || !nbuf_list))
		return QDF_STATUS_E_INVAL;

	peer_ext_stats = wlan_cfg_is_peer_ext_stats_enabled(soc->wlan_cfg_ctx);
	dp_pkt_get_timestamp(&current_time);

	/* Process each nbuf in list following BN third-loop semantics */
	while (nbuf) {
		next = qdf_nbuf_next(nbuf);

		rx_tlv_hdr = qdf_nbuf_data(nbuf);
		vdev_id = QDF_NBUF_CB_RX_VDEV_ID(nbuf);
		peer_id = dp_rx_get_peer_id_be(nbuf);
		dp_rx_set_mpdu_seq_number_be(nbuf, rx_tlv_hdr);

		/* Deliver accumulated list if peer/vdev context changes */
		if (dp_rx_is_list_ready(deliver_list_head, vdev, txrx_peer,
					peer_id, vdev_id)) {
			dp_rx_deliver_to_stack(soc, vdev, txrx_peer,
					       deliver_list_head,
					       deliver_list_tail);
			deliver_list_head = NULL;
			deliver_list_tail = NULL;
		}

		/* TID validation */
		tid = qdf_nbuf_get_tid_val(nbuf);
		if (qdf_unlikely(tid >= CDP_MAX_DATA_TIDS)) {
			DP_STATS_INC(soc, rx.err.rx_invalid_tid_err, 1);
			dp_verbose_debug("drop invalid tid");
			dp_rx_nbuf_free(nbuf);
			nbuf = next;
			continue;
		}

		/* Resolve peer and vdev context */
		if (qdf_unlikely(!txrx_peer)) {
			txrx_peer = dp_rx_get_txrx_peer_and_vdev(soc, nbuf,
								 peer_id,
								 &txrx_ref_handle,
								 pkt_capture_offload,
								 &vdev,
								 &rx_pdev, &dsf,
								 &old_tid);
			if (qdf_unlikely(!txrx_peer) || qdf_unlikely(!vdev)) {
				dp_verbose_debug("drop no peer frame");
				nbuf = next;
				continue;
			}
			enh_flag = rx_pdev->enhanced_stats_en;
		} else if (txrx_peer && txrx_peer->peer_id != peer_id) {
			dp_txrx_peer_unref_delete(txrx_ref_handle, DP_MOD_ID_RX);

			txrx_peer = dp_rx_get_txrx_peer_and_vdev(soc, nbuf,
								 peer_id,
								 &txrx_ref_handle,
								 pkt_capture_offload,
								 &vdev,
								 &rx_pdev, &dsf,
								 &old_tid);
			if (qdf_unlikely(!txrx_peer) || qdf_unlikely(!vdev)) {
				dp_verbose_debug("drop by unmatch peer_id");
				nbuf = next;
				continue;
			}
			enh_flag = rx_pdev->enhanced_stats_en;
		}

		if (qdf_unlikely(dp_rx_is_raw_frame_dropped(vdev, nbuf))) {
			nbuf = next;
			dp_verbose_debug("Raw frame dropped");
			DP_STATS_INC(soc, rx.err.raw_frm_drop, 1);
			continue;
		}

		/* Trace markings */
		if (txrx_peer) {
			QDF_NBUF_CB_DP_TRACE_PRINT(nbuf) = false;
			qdf_dp_trace_set_track(nbuf, QDF_RX);
			QDF_NBUF_CB_RX_DP_TRACE(nbuf) = 1;
			QDF_NBUF_CB_RX_PACKET_TRACK(nbuf) =
				QDF_NBUF_RX_PKT_DATA_TRACK;
		}

		/* Link peer stats selection */
		if (txrx_peer->is_mld_peer && rx_pdev->link_peer_stats) {
			link_id = dp_rx_get_stats_arr_idx_from_link_id(nbuf,
								       txrx_peer);
		} else {
			link_id = 0;
		}

		dp_rx_set_nbuf_band(nbuf, txrx_peer, link_id);

		/* HLOS tid override -> skb priority */
		if (qdf_unlikely(vdev->skip_sw_tid_classification &
				 DP_TXRX_HLOS_TID_OVERRIDE_ENABLED))
			qdf_nbuf_set_priority(nbuf, tid);

		DP_RX_TID_SAVE(nbuf, tid);
		if (qdf_unlikely(dsf) || qdf_unlikely(peer_ext_stats) ||
		    dp_rx_pkt_tracepoints_enabled())
			qdf_nbuf_set_timestamp(nbuf);

		if (qdf_likely(old_tid != tid)) {
			tid_stats = &rx_pdev->stats.tid_stats.tid_rx_stats[reo_ring_num][tid];
			old_tid = tid;
		}

		/* DMA completion check for non-SG continuation */
		if (qdf_unlikely(!qdf_nbuf_is_rx_chfrag_cont(nbuf) &&
				 !hal_rx_attn_msdu_done_get(soc->hal_soc, rx_tlv_hdr))) {
			DP_STATS_INC(soc, rx.err.msdu_done_fail, 1);
			dp_err("MSDU DONE failure %d",
			       soc->stats.rx.err.msdu_done_fail);
			hal_rx_dump_pkt_tlvs(soc->hal_soc, rx_tlv_hdr, QDF_TRACE_LEVEL_INFO);
			tid_stats->fail_cnt[MSDU_DONE_FAILURE]++;
			dp_rx_nbuf_free(nbuf);
			qdf_assert(0);
			nbuf = next;
			continue;
		}

		DP_HIST_PACKET_COUNT_INC(vdev->pdev->pdev_id);

		/* Length and TLV handling, SG creation where needed */
		if (qdf_nbuf_is_rx_chfrag_cont(nbuf)) {
			msdu_len = QDF_NBUF_CB_RX_PKT_LEN(nbuf);
			nbuf = dp_rx_sg_create(soc, nbuf, true);
			next = qdf_nbuf_next(nbuf);

			if (qdf_nbuf_is_raw_frame(nbuf)) {
				DP_STATS_INC(vdev->pdev, rx_raw_pkts, 1);
				DP_PEER_PER_PKT_STATS_INC_PKT(txrx_peer,
							      rx.raw, 1,
							      msdu_len,
							      link_id);
			} else {
				DP_STATS_INC(soc, rx.err.scatter_msdu, 1);

				if (!dp_rx_is_sg_supported()) {
					dp_rx_nbuf_free(nbuf);
					dp_info_rl("sg msdu len %d, dropped", msdu_len);
					nbuf = next;
					continue;
				}
				/* Try to reinject SG packet via DAL API */
				if (dp_dal_rx_pkt_reinject(nbuf)) {
					/* DAL consumed the packet, free it and
					 * move to next.
					 */
					dp_rx_nbuf_free(nbuf);
					nbuf = next;
					continue;
				}
			}
		} else {
			l3_pad = hal_rx_get_l3_pad_bytes_be(nbuf, rx_tlv_hdr);
			msdu_len = QDF_NBUF_CB_RX_PKT_LEN(nbuf);
			pkt_len = msdu_len + l3_pad + soc->rx_pkt_tlv_size;

			qdf_nbuf_set_pktlen(nbuf, pkt_len);
			dp_rx_skip_tlvs(soc, nbuf, l3_pad);
		}

		if (vdev->opmode == wlan_op_mode_passthru) {
			if (next)
				qdf_nbuf_set_next(nbuf, NULL);
			if (dp_rx_deliver_raw_passthru(soc, vdev, txrx_peer,
						       nbuf, rx_tlv_hdr))
				dp_rx_nbuf_free(nbuf);
			nbuf = next;
			continue;
		}

		dp_rx_send_pktlog(soc, rx_pdev, nbuf, QDF_TX_RX_STATUS_OK);

		/* Drop non-EAPOL frames from unauthorized peers */
		if (qdf_likely(txrx_peer) &&
		    qdf_unlikely(!txrx_peer->authorize) &&
		    !qdf_nbuf_is_raw_frame(nbuf)) {
			bool is_eapol = qdf_nbuf_is_ipv4_eapol_pkt(nbuf) ||
					qdf_nbuf_is_ipv4_wapi_pkt(nbuf);

			if (!is_eapol) {
				DP_PEER_PER_PKT_STATS_INC(txrx_peer,
							  rx.peer_unauth_rx_pkt_drop,
							  1, link_id);
				dp_verbose_debug("drop by unauthorized peer");
				dp_rx_nbuf_free(nbuf);
				nbuf = next;
				continue;
			}
		}

		dp_rx_cksum_offload(vdev->pdev, nbuf, rx_tlv_hdr);

		/* Multipass handling for BN */
		if (qdf_unlikely(!rx_pdev->rx_fast_flag)) {
			if (qdf_unlikely(vdev->multipass_en)) {
				if (dp_rx_multipass_process(txrx_peer, nbuf, tid) == false) {
					DP_PEER_PER_PKT_STATS_INC(txrx_peer,
								  rx.multipass_rx_pkt_drop,
								  1, link_id);
					dp_verbose_debug("drop multi pass");
					dp_rx_nbuf_free(nbuf);
					nbuf = next;
					continue;
				}
			}
		}

		/* WDS learning for Ethernet decap */
		if (qdf_likely(vdev->rx_decap_type == htt_cmn_pkt_type_ethernet) &&
		    qdf_likely(!vdev->mesh_vdev)) {
			dp_rx_wds_learn(soc, vdev, rx_tlv_hdr, txrx_peer, nbuf);
		}

		dp_rx_msdu_stats_update(soc, nbuf, rx_tlv_hdr, txrx_peer,
					reo_ring_num, tid_stats, link_id);

		/* Intrabss forwarding */
		if (qdf_likely(vdev->rx_decap_type == htt_cmn_pkt_type_ethernet) &&
		    qdf_likely(!vdev->mesh_vdev)) {
			if (dp_rx_check_ap_bridge(vdev))
				if (dp_rx_intrabss_fwd_be(soc, txrx_peer,
							  rx_tlv_hdr, nbuf,
							  link_id)) {
					nbuf = next;
					tid_stats->intrabss_cnt++;
					continue;
				}
		}

		dp_rx_fill_gro_info(soc, rx_tlv_hdr, nbuf, &rx_ol_pkt_cnt);

		dp_rx_mark_first_packet_after_wow_wakeup(vdev->pdev, rx_tlv_hdr, nbuf);
		/* Mark the RX NBUF as DAL owned, this is required to
		 * enqueue the RX buffers in to correct RX threads
		 * created for DAL rings.
		 */
		qdf_nbuf_dal_owned_set(nbuf);

		dp_rx_update_stats(soc, nbuf);

		dp_pkt_add_timestamp(txrx_peer->vdev, QDF_PKT_RX_DRIVER_ENTRY,
				     current_time, nbuf);

		/* Enqueue to delivery list */
		DP_RX_LIST_APPEND(deliver_list_head, deliver_list_tail, nbuf);

		DP_PEER_TO_STACK_INCC_PKT(txrx_peer, 1,
					  QDF_NBUF_CB_RX_PKT_LEN(nbuf),
					  enh_flag);
		DP_PEER_PER_PKT_STATS_INC_PKT(txrx_peer, rx.rx_success, 1,
					      QDF_NBUF_CB_RX_PKT_LEN(nbuf),
					      link_id);

		if (qdf_unlikely(txrx_peer->in_twt))
			DP_PEER_PER_PKT_STATS_INC_PKT(txrx_peer,
						      rx.to_stack_twt, 1,
						      QDF_NBUF_CB_RX_PKT_LEN(nbuf),
						      link_id);

		tid_stats->delivered_to_stack++;

		nbuf = next;
	}

	/* Final delivery to stack */
	DP_RX_DELIVER_TO_STACK(soc, vdev, txrx_peer, 0,
			       pkt_capture_offload,
			       deliver_list_head,
			       deliver_list_tail);

	/* BN flush model: flush only current vdev (if present) */
	if (vdev && vdev->osif_fisa_flush)
		vdev->osif_fisa_flush(soc, reo_ring_num);

	if (vdev && vdev->osif_gro_flush && rx_ol_pkt_cnt)
		vdev->osif_gro_flush(vdev->osif_vdev, reo_ring_num);

	/* Cleanup peer ref */
	if (qdf_likely(txrx_peer))
		dp_txrx_peer_unref_delete(txrx_ref_handle, DP_MOD_ID_RX);

	DP_RX_HIST_STATS_PER_PDEV();

	return QDF_STATUS_SUCCESS;
}
#endif /* FEATURE_DAL_DP_SUPPORT */
