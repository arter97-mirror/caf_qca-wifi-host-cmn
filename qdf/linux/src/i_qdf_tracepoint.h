/*
 * Copyright (c) 2021-2024 Qualcomm Innovation Center, Inc. All rights reserved.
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

/**
 * DOC: i_qdf_tracepoint.h
 * This file provides internal interface for triggering tracepoints
 */
#if  !defined(_I_QDF_TRACEPOINT_H)
#define _I_QDF_TRACEPOINT_H

#include <qdf_tracepoint_defs.h>

/**
 * __qdf_trace_dp_rx_tcp_pkt_enabled() - Get the dp_rx_tcp_pkt tracepoint
 *  enabled or disabled state
 *
 * Return: True if the tracepoint is enabled else false
 */
static inline
bool __qdf_trace_dp_rx_tcp_pkt_enabled(void)
{
	return trace_dp_rx_tcp_pkt_enabled();
}

static inline
bool __qdf_trace_dp_fisa_trace_rdi_invalid_enabled(void)
{
	return trace_dp_fisa_trace_rdi_invalid_enabled();
}

static inline
void __qdf_trace_dp_fisa_trace_rdi_invalid(uint8_t reo_dest_ind)
{
	trace_dp_fisa_trace_rdi_invalid(reo_dest_ind);
}

static inline
bool __qdf_trace_dp_fisa_flush_vdev_fail_enabled(void)
{
	return trace_dp_fisa_flush_vdev_fail_enabled();
}

static inline
void __qdf_trace_dp_fisa_flush_vdev_fail(uint8_t head_vdev_id,
					 uint8_t flow_vdev_id, uint8_t reason,
					 uint32_t flow_id,
					 const void *head_vdev_ptr,
					 const void *flow_vdev_ptr,
					 uint32_t flush_head_vdev_ref_fail,
					 uint32_t flush_flow_vdev_ref_fail,
					 uint32_t flush_vdev_ptr_mismatch,
					 uint32_t flush_mld_mismatch_drop)
{
	trace_dp_fisa_flush_vdev_fail(head_vdev_id, flow_vdev_id, reason,
				      flow_id, head_vdev_ptr, flow_vdev_ptr,
				      flush_head_vdev_ref_fail,
				      flush_flow_vdev_ref_fail,
				      flush_vdev_ptr_mismatch,
				      flush_mld_mismatch_drop);
}

static inline
bool __qdf_trace_dp_fisa_hex_dump_skb_data_enabled(void)
{
	return trace_dp_fisa_hex_dump_skb_data_enabled();
}

static inline
void __qdf_trace_dp_fisa_hex_dump_skb_data(uint8_t reason, const void *ip,
					   uint32_t index, const void *skb,
					   const void *next,
					   const void *frag_list,
					   const void *data, uint32_t len,
					   uint32_t data_len)
{
	trace_dp_fisa_hex_dump_skb_data(reason, ip, index, skb, next,
					frag_list, data, len, data_len);
}

static inline
bool __qdf_trace_dp_fisa_udp_aggr_append_fail_enabled(void)
{
	return trace_dp_fisa_udp_aggr_append_fail_enabled();
}

static inline
void __qdf_trace_dp_fisa_udp_aggr_append_fail(uint32_t flow_id,
					      const void *nbuf, uint32_t len,
					      const void *head_skb,
					      uint32_t udp_aggr_append_fail)
{
	trace_dp_fisa_udp_aggr_append_fail(flow_id, nbuf, len, head_skb,
					   udp_aggr_append_fail);
}

static inline
bool __qdf_trace_dp_fisa_udp_flush_fail_summary_enabled(void)
{
	return trace_dp_fisa_udp_flush_fail_summary_enabled();
}

static inline
void __qdf_trace_dp_fisa_udp_flush_fail_summary(uint32_t linear_fail,
						uint32_t sanity_drop,
						uint32_t nonlinear_fail)
{
	trace_dp_fisa_udp_flush_fail_summary(linear_fail, sanity_drop,
					     nonlinear_fail);
}

static inline
bool __qdf_trace_dp_fisa_udp_flush_stats_enabled(void)
{
	return trace_dp_fisa_udp_flush_stats_enabled();
}

static inline
void __qdf_trace_dp_fisa_udp_flush_stats(uint32_t flow_id, uint8_t reason_code,
					 uint32_t flush_vdev_ref_fail,
					 uint32_t udp_flush_linear_osif_rx_fail,
					 uint32_t udp_flush_sanity_len_mismatch_drop,
					 uint32_t udp_flush_nonlinear_osif_rx_fail)
{
	trace_dp_fisa_udp_flush_stats(flow_id, reason_code, flush_vdev_ref_fail,
				      udp_flush_linear_osif_rx_fail,
				      udp_flush_sanity_len_mismatch_drop,
				      udp_flush_nonlinear_osif_rx_fail);
}

static inline
bool __qdf_trace_dp_fisa_osif_rx_fail_enabled(void)
{
	return trace_dp_fisa_osif_rx_fail_enabled();
}

static inline
void __qdf_trace_dp_fisa_osif_rx_fail(uint32_t flow_id, uint8_t vdev_id,
				      uint8_t rx_ctx_id, const void *nbuf,
				      uint32_t osif_rx_fail)
{
	trace_dp_fisa_osif_rx_fail(flow_id, vdev_id, rx_ctx_id, nbuf,
				   osif_rx_fail);
}

/**
 * __qdf_trace_dp_band_link_id_enabled() - Check if dp_band_link_id tracepoint
 * is enabled
 *
 * Return: true if enabled, false otherwise
 */
static inline
bool __qdf_trace_dp_band_link_id_enabled(void)
{
	return trace_dp_band_link_id_enabled();
}

/**
 * __qdf_trace_dp_band_link_id() - Trace band and link_id information
 * @band: Band value
 * @link_id: Link ID value
 *
 * This function triggers the dp_band_link_id tracepoint, which logs
 * the band and link_id.
 *
 * Return: None
 */
static inline
void __qdf_trace_dp_band_link_id(uint8_t band, uint8_t link_id)
{
	trace_dp_band_link_id(band, link_id);
}

/**
 * __qdf_trace_dp_band_enabled() - Check if dp_band tracepoint is enabled
 *
 * Return: true if enabled, false otherwise
 */
static inline
bool __qdf_trace_dp_band_enabled(void)
{
	return trace_dp_band_enabled();
}

/**
 * __qdf_trace_dp_band() - Trace band information
 * @band: Band
 *
 * This function triggers the dp_band tracepoint, which logs
 * the band.
 *
 * Return: None
 */
static inline
void __qdf_trace_dp_band(uint8_t band)
{
	trace_dp_band(band);
}

/**
 * __qdf_trace_dp_peer_info_enabled() - Check if dp_peer_info tracepoint
 * is enabled
 *
 * Return: true if enabled, false otherwise
 */
static inline
bool __qdf_trace_dp_peer_info_enabled(void)
{
	return trace_dp_peer_info_enabled();
}

/**
 * __qdf_trace_dp_peer_info() - Trace peer info
 * @freq: Peer frequency
 * @vdev_id: VDEV ID.
 * @peer_mac: Peer MAC address.
 *
 * This function triggers the dp_peer_info tracepoint, which logs
 * peer frequency, vdev ID, peer MAC address, link ID validity,
 * and local link ID.
 *
 * Return: None
 */
static inline
void __qdf_trace_dp_peer_info(uint32_t freq, uint8_t vdev_id,
			      const uint8_t *peer_mac)
{
	trace_dp_peer_info(freq, vdev_id, peer_mac);
}

/**
 * __qdf_trace_dp_band_link_peer_info_enabled() - Check dp_band_link_peer_info
 * tracepoint is enabled
 *
 * Return: true if enabled, false otherwise
 */
static inline
bool __qdf_trace_dp_band_link_peer_info_enabled(void)
{
	return trace_dp_band_link_peer_info_enabled();
}

/**
 * __qdf_trace_dp_band_link_peer_info() - Trace band, link ID, and
 * peer MAC info
 * @freq: Frequency.
 * @band: Band.
 * @link_id: Link ID.
 * @peer_mac: Peer MAC address.
 *
 * This function triggers the dp_band_link_peer_info tracepoint, which logs
 * frequency, band, link ID, and peer MAC address.
 *
 * Return: None
 */
static inline
void __qdf_trace_dp_band_link_peer_info(uint32_t freq, uint8_t band,
					uint8_t link_id,
					const uint8_t *peer_mac)
{
	trace_dp_band_link_peer_info(freq, band, link_id, peer_mac);
}

/**
 * __qdf_trace_dp_peer_link_info_enabled() - Check if dp_peer_link_info
 * tracepoint is enabled
 *
 * Return: true if enabled, false otherwise
 */
static inline
bool __qdf_trace_dp_peer_link_info_enabled(void)
{
	return trace_dp_peer_link_info_enabled();
}

/**
 * __qdf_trace_dp_peer_link_info() - Trace peer link info
 * @link_id: Link ID.
 * @freq: Frequency.
 * @link_id_valid: Link ID valid flag.
 * @peer_mac: Peer MAC address.
 *
 * This function triggers the dp_peer_link_info tracepoint, which logs
 * link ID, frequency, link ID validity, and peer MAC address.
 *
 * Return: None
 */
static inline
void __qdf_trace_dp_peer_link_info(uint8_t link_id, uint32_t freq,
				   uint8_t link_id_valid,
				   const uint8_t *peer_mac)
{
	trace_dp_peer_link_info(link_id, freq, link_id_valid, peer_mac);
}

/**
 * __qdf_trace_dp_rx_tcp_pkt() - Trace tcp packet in rx direction
 * @skb: pointer to network buffer
 * @tcp_seq_num: TCP sequence number
 * @tcp_ack_num: TCP acknowledgment number
 * @srcport: TCP source port
 * @dstport: TCP destination port
 * @latency: latency
 * @status: Rx status
 *
 * Return: None
 */
static inline
void __qdf_trace_dp_rx_tcp_pkt(struct sk_buff *skb, uint32_t tcp_seq_num,
			       uint32_t tcp_ack_num, uint16_t srcport,
			       uint16_t dstport, uint64_t latency,
			       uint8_t status)
{
	trace_dp_rx_tcp_pkt(skb, tcp_seq_num, tcp_ack_num, srcport, dstport,
			    latency, status);
}

/**
 * __qdf_trace_dp_tx_comp_tcp_pkt_enabled() - Get the dp_tx_comp_tcp_pkt
 *  tracepoint enabled or disabled state
 *
 * Return: True if the tracepoint is enabled else false
 */
static inline
bool __qdf_trace_dp_tx_comp_tcp_pkt_enabled(void)
{
	return trace_dp_tx_comp_tcp_pkt_enabled();
}

/**
 * __qdf_trace_dp_tx_comp_tcp_pkt() - Trace tcp packet in tx completion
 * @skb: pointer to network buffer
 * @tcp_seq_num: TCP sequence number
 * @tcp_ack_num: TCP acknowledgment number
 * @srcport: TCP source port
 * @dstport: TCP destination port
 * @latency: latency
 * @status: Tx status
 *
 * Return: None
 */
static inline
void __qdf_trace_dp_tx_comp_tcp_pkt(struct sk_buff *skb, uint32_t tcp_seq_num,
				    uint32_t tcp_ack_num, uint16_t srcport,
				    uint16_t dstport, uint64_t latency,
				    uint8_t status)
{
	trace_dp_tx_comp_tcp_pkt(skb, tcp_seq_num, tcp_ack_num, srcport,
				 dstport, latency, status);
}

/**
 * __qdf_trace_dp_rx_udp_pkt_enabled() - Get the dp_rx_udp_pkt tracepoint
 *  enabled or disabled state
 *
 * Return: True if the tracepoint is enabled else false
 */
static inline
bool __qdf_trace_dp_rx_udp_pkt_enabled(void)
{
	return trace_dp_rx_udp_pkt_enabled();
}

/**
 * __qdf_trace_dp_rx_udp_pkt() - Trace udp packet in rx direction
 * @skb: pointer to network buffer
 * @ip_id: ip identification field
 * @srcport: UDP source port
 * @dstport: UDP destination port
 * @latency: latency
 * @status: Rx status
 *
 * Return: None
 */
static inline
void __qdf_trace_dp_rx_udp_pkt(struct sk_buff *skb, uint16_t ip_id,
			       uint16_t srcport, uint16_t dstport,
			       uint64_t latency, uint8_t status)
{
	trace_dp_rx_udp_pkt(skb, ip_id, srcport, dstport, latency, status);
}

/**
 * __qdf_trace_dp_tx_comp_udp_pkt_enabled() - Get the dp_tx_comp_udp_pkt
 *  tracepoint enabled or disabled state
 *
 * Return: True if the tracepoint is enabled else false
 */
static inline
bool __qdf_trace_dp_tx_comp_udp_pkt_enabled(void)
{
	return trace_dp_tx_comp_udp_pkt_enabled();
}

/**
 * __qdf_trace_dp_tx_comp_udp_pkt() - Trace udp packet in tx completion
 * @skb: pointer to network buffer
 * @ip_id: ip identification field
 * @srcport: UDP source port
 * @dstport: UDP destination port
 * @latency: latency
 * @status: Tx status
 *
 * Return: None
 */
static inline
void __qdf_trace_dp_tx_comp_udp_pkt(struct sk_buff *skb, uint16_t ip_id,
				    uint16_t srcport, uint16_t dstport,
				    uint64_t latency, uint8_t status)
{
	trace_dp_tx_comp_udp_pkt(skb, ip_id, srcport, dstport, latency,
				 status);
}

/**
 * __qdf_trace_dp_rx_generic_ip_pkt_enabled() - Get the dp_rx_generic_ip_pkt
 *					tracepoint enabled or disabled state
 *
 * Return: True if the tracepoint is enabled else false
 */
static inline
bool __qdf_trace_dp_rx_generic_ip_pkt_enabled(void)
{
	return trace_dp_rx_generic_ip_pkt_enabled();
}

/**
 * __qdf_trace_dp_rx_generic_ip_pkt() - Trace generic ip packet in rx direction
 * @skb: pointer to network buffer
 * @ip_proto: ip protocol type
 * @ip_id: ip identification field
 * @trans_hdr_4_bytes: transport header first 4 bytes
 * @latency: latency
 *
 * Return: None
 */
static inline
void __qdf_trace_dp_rx_generic_ip_pkt(struct sk_buff *skb, uint8_t ip_proto,
				      uint16_t ip_id, uint32_t trans_hdr_4_bytes,
				      uint64_t latency)
{
	trace_dp_rx_generic_ip_pkt(skb, ip_proto, ip_id,
				   trans_hdr_4_bytes,
				   latency);
}

/**
 * __qdf_trace_dp_tx_comp_generic_ip_pkt_enabled() - Get the dp_tx_comp_generic_ip_pkt
 *						tracepoint enabled or disabled state
 *
 * Return: True if the tracepoint is enabled else false
 */
static inline
bool __qdf_trace_dp_tx_comp_generic_ip_pkt_enabled(void)
{
	return trace_dp_tx_comp_generic_ip_pkt_enabled();
}

/**
 * __qdf_trace_dp_tx_comp_generic_ip_pkt() - Trace generic ip packet in
 *					     tx direction
 * @skb: pointer to network buffer
 * @ip_proto: IP protocol field
 * @ip_id: ip identification field
 * @trans_hdr_4_bytes: transport header first 4 bytes
 * @latency: latency
 *
 * Return: None
 */
static inline
void __qdf_trace_dp_tx_comp_generic_ip_pkt(struct sk_buff *skb,
					   uint8_t ip_proto,
					   uint16_t ip_id,
					   uint32_t trans_hdr_4_bytes,
					   uint64_t latency)
{
	trace_dp_tx_comp_generic_ip_pkt(skb, ip_proto, ip_id,
					trans_hdr_4_bytes,
					latency);
}

/**
 * __qdf_trace_dp_rx_pkt_enabled() - Get the dp_rx_pkt tracepoint
 *  enabled or disabled state
 *
 * Return: True if the tracepoint is enabled else false
 */
static inline
bool __qdf_trace_dp_rx_pkt_enabled(void)
{
	return trace_dp_rx_pkt_enabled();
}

/**
 * __qdf_trace_dp_rx_pkt() - Trace non-tcp/udp packet in rx direction
 * @skb: pointer to network buffer
 * @ether_type: type in ethernet header
 * @latency: latency
 *
 * Return: None
 */
static inline
void __qdf_trace_dp_rx_pkt(struct sk_buff *skb, uint16_t ether_type,
			   uint64_t latency)
{
	trace_dp_rx_pkt(skb, ether_type, latency);
}

/**
 * __qdf_trace_dp_tx_comp_pkt_enabled() - Get the dp_tx_comp_pkt tracepoint
 *  enabled or disabled state
 *
 * Return: True if the tracepoint is enabled else false
 */
static inline
bool __qdf_trace_dp_tx_comp_pkt_enabled(void)
{
	return trace_dp_tx_comp_pkt_enabled();
}

/**
 * __qdf_trace_dp_tx_comp_pkt() - Trace non-tcp/udp packet in rx direction
 * @skb: pointer to network buffer
 * @ether_type: type in ethernet header
 * @latency: latency
 *
 * Return: None
 */
static inline
void __qdf_trace_dp_tx_comp_pkt(struct sk_buff *skb, uint16_t ether_type,
				uint64_t latency)
{
	trace_dp_tx_comp_pkt(skb, ether_type, latency);
}

/**
 * __qdf_trace_dp_del_reg_write_enabled() - Get the dp_del_reg_write tracepoint
 *  enabled or disabled state
 *
 * Return: True if the tracepoint is enabled else false
 */
static inline
bool __qdf_trace_dp_del_reg_write_enabled(void)
{
	return trace_dp_del_reg_write_enabled();
}

/**
 * __qdf_trace_dp_del_reg_write() - Trace delayed register writes
 * @srng_id: srng id
 * @enq_val: enqueue value
 * @deq_val: dequeue value
 * @sched_time: scheduled time
 * @enq_time: enqueue time
 * @deq_time: dequeue time
 *
 * Return: None
 */
static inline
void __qdf_trace_dp_del_reg_write(uint8_t srng_id, uint32_t enq_val,
				  uint32_t deq_val, uint64_t sched_time,
				  uint64_t enq_time, uint64_t deq_time)
{
	trace_dp_del_reg_write(srng_id, enq_val, deq_val, sched_time, enq_time,
			       deq_time);
}

/**
 * __qdf_trace_dp_tx_enqueue_enabled() - Get the dp_tx_enqueue tracepoint
 *  enabled or disabled state
 *
 * Return: True if the tracepoint is enabled else false
 */
static inline
bool __qdf_trace_dp_tx_enqueue_enabled(void)
{
	return trace_dp_tx_enqueue_enabled();
}

/**
 * __qdf_trace_dp_tx_enqueue() - Trace dp_tx_enqueue
 * @skb: pointer to network buffer
 * @hp: head idx
 * @ring_id: TCL ring id
 * @coalesce: TCL register write coalescing
 *
 * Return: None
 */
static inline
void __qdf_trace_dp_tx_enqueue(struct sk_buff *skb, uint32_t hp,
			       uint8_t ring_id, int coalesce)
{
	trace_dp_tx_enqueue(skb, hp, ring_id, coalesce);
}

/**
 * __qdf_trace_dp_ce_tasklet_sched_latency_enabled() - Get the
 *  dp_ce_tasklet_sched_lat tracepoint enabled or disabled state
 *
 * Return: True if the tracepoint is enabled else false
 */
static inline
bool __qdf_trace_dp_ce_tasklet_sched_latency_enabled(void)
{
	return trace_dp_ce_tasklet_sched_latency_enabled();
}

/**
 * __qdf_trace_dp_ce_tasklet_sched_latency() - Trace ce tasklet scheduling
 *  latency
 * @ce_id: ce id
 * @sched_latency: ce tasklet sched latency
 *
 * Return: None
 */
static inline void
__qdf_trace_dp_ce_tasklet_sched_latency(uint8_t ce_id, uint64_t sched_latency)
{
	trace_dp_ce_tasklet_sched_latency(ce_id, sched_latency);
}

/**
 * __qdf_trace_hif_hist_event_enabled() - Get the hif event tracepoint
 *  enabled or disabled state
 *
 * Return: True if the tracepoint is enabled else false
 */
static inline
bool __qdf_trace_hif_hist_event_enabled(void)
{
	return trace_hif_hist_event_enabled();
}

/**
 * __qdf_trace_hif_hist_event() - Trace hif history event
 *  latency
 * @ce: copy engine or not
 * @hal_ring_id: ring id
 * @hp: ring hp
 * @tp: ring tp
 * @cpu_id: cpu id
 * @timestamp: time stamp
 * @type: event type
 *
 * Return: None
 */
static inline void
__qdf_trace_hif_hist_event(bool ce, uint8_t hal_ring_id, uint32_t hp,
			   uint32_t tp, int cpu_id, uint64_t timestamp,
			   uint8_t type)
{
	trace_hif_hist_event(ce, hal_ring_id, hp, tp, cpu_id,
			     timestamp, type);
}

/**
 * __qdf_trace_dp_tx_pp_alloc_enabled() - Check if dp_tx_pp_alloc tracepoint
 *  is enabled
 *
 * Return: True if the tracepoint is enabled else false
 */
static inline
bool __qdf_trace_dp_tx_pp_alloc_enabled(void)
{
	return trace_dp_tx_pp_alloc_enabled();
}

/**
 * __qdf_trace_dp_tx_pp_alloc() - Trace page pool allocation
 * @pp: Page pool pointer
 * @pool_id: Pool ID
 * @offset: Buffer offset in page
 * @from_cache: Whether allocation was from cache
 * @latency_ns: Latency in nanoseconds
 * @loop_count: Number of pools checked before allocation
 *
 * Return: None
 */
static inline
void __qdf_trace_dp_tx_pp_alloc(void *pp, uint32_t pool_id, uint32_t offset,
				bool from_cache, uint64_t latency_ns,
				uint8_t loop_count)
{
	trace_dp_tx_pp_alloc(pp, pool_id, offset, from_cache, latency_ns,
			     loop_count);
}

/**
 * __qdf_trace_dp_tx_pp_grow_enabled() - Check if dp_tx_pp_grow tracepoint
 *  is enabled
 *
 * Return: True if the tracepoint is enabled else false
 */
static inline
bool __qdf_trace_dp_tx_pp_grow_enabled(void)
{
	return trace_dp_tx_pp_grow_enabled();
}

/**
 * __qdf_trace_dp_tx_pp_grow() - Trace page pool growth
 * @pp: Page pool pointer
 * @pool_id: Pool ID
 * @new_size: Size after growth
 * @latency_ns: Latency in nanoseconds
 *
 * Return: None
 */
static inline
void __qdf_trace_dp_tx_pp_grow(void *pp, uint32_t pool_id,
			       uint32_t new_size, uint64_t latency_ns)
{
	trace_dp_tx_pp_grow(pp, pool_id, new_size, latency_ns);
}

/**
 * __qdf_trace_dp_tx_pp_attach_idle_enabled() - Check if dp_tx_pp_attach_idle
 *  tracepoint is enabled
 *
 * Return: True if the tracepoint is enabled else false
 */
static inline
bool __qdf_trace_dp_tx_pp_attach_idle_enabled(void)
{
	return trace_dp_tx_pp_attach_idle_enabled();
}

/**
 * __qdf_trace_dp_tx_pp_attach_idle() - Trace idle pool attachment
 * @pp: Page pool pointer
 * @pool_id: Pool ID
 * @from_ho: Whether from high-order idle pool
 * @active_count: New active pool count
 * @latency_ns: Latency in nanoseconds
 *
 * Return: None
 */
static inline
void __qdf_trace_dp_tx_pp_attach_idle(void *pp, uint32_t pool_id,
				      bool from_ho, uint32_t active_count,
				      uint64_t latency_ns)
{
	trace_dp_tx_pp_attach_idle(pp, pool_id, from_ho, active_count,
				   latency_ns);
}

/**
 * __qdf_trace_dp_tdls_mac_selection_enabled() - Check TDLS MAC trace state
 *
 * Return: True if the tracepoint is enabled, otherwise false
 */
static inline
bool __qdf_trace_dp_tdls_mac_selection_enabled(void)
{
	return trace_dp_tdls_mac_selection_enabled();
}

/**
 * __qdf_trace_dp_tdls_mac_selection() - Trace TDLS MAC selection state
 * @vdev_active: Whether the vdev is active
 * @tdls_link_up: Number of active TDLS links
 *
 * Return: None
 */
static inline
void __qdf_trace_dp_tdls_mac_selection(uint8_t vdev_active,
				       int tdls_link_up)
{
	trace_dp_tdls_mac_selection(vdev_active, tdls_link_up);
}

#ifdef FEATURE_WIFI_TRANSPORT
/**
 * __qdf_trace_wifi_transport_tx_submit_enabled() - Check if
 *  wifi_transport_tx_submit tracepoint is enabled
 *
 * Return: True if the tracepoint is enabled else false
 */
static inline
bool __qdf_trace_wifi_transport_tx_submit_enabled(void)
{
	return trace_wifi_transport_tx_submit_enabled();
}

/**
 * __qdf_trace_wifi_transport_tx_submit() - Trace WiFi transport TX submit
 * @cookie: HOST-assigned TX cookie from cookie_array[TP]
 * @skb_len: Length of the skb payload copied into the TX buffer
 * @ttp: Time-to-play TSF from TX metadata
 * @flush: Non-zero if the caller requested an immediate CE0 flush
 * @ip_id: IPv4 identification field; 0 for non-IPv4 packets
 *
 * Return: None
 */
static inline
void __qdf_trace_wifi_transport_tx_submit(uint16_t cookie, uint32_t skb_len,
					  uint64_t ttp, uint32_t flush,
					  uint16_t ip_id)
{
	trace_wifi_transport_tx_submit(cookie, skb_len, ttp, flush, ip_id);
}

/**
 * __qdf_trace_wifi_transport_tx_flush_enabled() - Check if
 *  wifi_transport_tx_flush tracepoint is enabled
 *
 * Return: True if the tracepoint is enabled else false
 */
static inline
bool __qdf_trace_wifi_transport_tx_flush_enabled(void)
{
	return trace_wifi_transport_tx_flush_enabled();
}

/**
 * __qdf_trace_wifi_transport_tx_flush() - Trace WiFi transport TX flush burst
 * @num_msgs: Number of CE0 framing messages sent in this flush
 * @num_bufs: Total number of TX buffers across all messages
 *
 * Return: None
 */
static inline
void __qdf_trace_wifi_transport_tx_flush(uint32_t num_msgs, uint32_t num_bufs)
{
	trace_wifi_transport_tx_flush(num_msgs, num_bufs);
}

/**
 * __qdf_trace_wifi_transport_tx_completion_enabled() - Check if
 *  wifi_transport_tx_completion tracepoint is enabled
 *
 * Return: True if the tracepoint is enabled else false
 */
static inline
bool __qdf_trace_wifi_transport_tx_completion_enabled(void)
{
	return trace_wifi_transport_tx_completion_enabled();
}

/**
 * __qdf_trace_wifi_transport_tx_completion() - Trace WiFi transport TX
 *  completion from FW
 * @cookie: TX descriptor cookie echoed by FW
 * @ppdu_tx_tsf: PPDU TX start TSF from FW
 * @tx_status: Transmission status (XPAN_TX_STATUS: success/failure/drop)
 * @mcs: MCS rate at which the packet was transmitted
 *
 * Return: None
 */
static inline
void __qdf_trace_wifi_transport_tx_completion(uint16_t cookie,
					      uint64_t ppdu_tx_tsf,
					      uint8_t tx_status, uint8_t mcs)
{
	trace_wifi_transport_tx_completion(cookie, ppdu_tx_tsf, tx_status, mcs);
}

/**
 * __qdf_trace_wifi_transport_rx_indication_enabled() - Check if
 *  wifi_transport_rx_indication tracepoint is enabled
 *
 * Return: True if the tracepoint is enabled else false
 */
static inline
bool __qdf_trace_wifi_transport_rx_indication_enabled(void)
{
	return trace_wifi_transport_rx_indication_enabled();
}

/**
 * __qdf_trace_wifi_transport_rx_indication() - Trace WiFi transport RX
 *  audio payload delivery
 * @num_bufs: Number of RX buffer entries in the XPAN_RX_INDICATION message
 * @buf_len: Buffer length of the first RX entry; 0 if num_bufs is zero
 *
 * Return: None
 */
static inline
void __qdf_trace_wifi_transport_rx_indication(uint32_t num_bufs,
					      uint32_t buf_len)
{
	trace_wifi_transport_rx_indication(num_bufs, buf_len);
}

/**
 * __qdf_trace_wifi_transport_rx_pkt_enabled() - Check if
 *  wifi_transport_rx_pkt tracepoint is enabled
 *
 * Return: True if the tracepoint is enabled else false
 */
static inline
bool __qdf_trace_wifi_transport_rx_pkt_enabled(void)
{
	return trace_wifi_transport_rx_pkt_enabled();
}

/**
 * __qdf_trace_wifi_transport_rx_pkt() - Trace per-packet WiFi transport RX
 * @ip_id: IPv4 identification field; 0 for non-IPv4 packets
 * @buf_len: Length of the received buffer
 *
 * Return: None
 */
static inline
void __qdf_trace_wifi_transport_rx_pkt(uint16_t ip_id, uint32_t buf_len)
{
	trace_wifi_transport_rx_pkt(ip_id, buf_len);
}
#endif /* FEATURE_WIFI_TRANSPORT */
#endif /* _I_QDF_TRACEPOINT_H */
