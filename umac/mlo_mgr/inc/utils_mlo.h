/*
 * Copyright (c) 2021, The Linux Foundation. All rights reserved.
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

/*
 * DOC: contains MLO manager containing util public api's
 */
#ifndef _WLAN_UTILS_MLO_H_
#define _WLAN_UTILS_MLO_H_

#include <wlan_cmn_ieee80211.h>
#include "wlan_mlo_mgr_public_structs.h"
#include <wlan_cm_ucfg_api.h>
#include <wlan_objmgr_vdev_obj.h>
#include <wlan_mlo_epcs.h>

struct wlan_assocreq_phy_caps;

#ifdef WLAN_FEATURE_11BE_MLO

#define MLO_LINKSPECIFIC_ASSOC_REQ_FC0  0x00
#define MLO_LINKSPECIFIC_ASSOC_REQ_FC1  0x00
#define MLO_LINKSPECIFIC_ASSOC_RESP_FC0 0x10
#define MLO_LINKSPECIFIC_ASSOC_RESP_FC1 0x00
#define MLO_LINKSPECIFIC_PROBE_RESP_FC0 0x50
#define MLO_LINKSPECIFIC_PROBE_RESP_FC1 0x00
#define MLO_LINKSPECIFIC_BEACON_FC0     0x80
#define MLO_LINKSPECIFIC_BEACON_FC1     0x00

/**
 * util_gen_link_assoc_req() - Generate link specific assoc request
 * @frame: Pointer to original association request. This should not contain the
 * 802.11 header, and must start from the fixed fields in the association
 * request. This is required due to some caller semantics built into the end to
 * end design.
 * @frame_len: Length of original association request
 * @isreassoc: Whether this is a re-association request
 * @link_id: Link ID for secondary links
 * @link_addr: Secondary link's MAC address
 * @link_frame: Generated secondary link specific association request. Note that
 * this will start from the 802.11 header (unlike the original association
 * request). This should be ignored in the case of failure.
 * @link_frame_maxsize: Maximum size of generated secondary link specific
 * association request
 * @link_frame_len: Pointer to location where populated length of generated
 * secondary link specific association request should be written. This should be
 * ignored in the case of failure.
 *
 * Generate a link specific logically equivalent association request for the
 * secondary link from the original association request containing a Multi-Link
 * element. This applies to both association and re-association requests.
 * Currently, only two link MLO is supported.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure.
 */
QDF_STATUS
util_gen_link_assoc_req(uint8_t *frame, qdf_size_t frame_len, bool isreassoc,
			uint8_t link_id,
			struct qdf_mac_addr link_addr,
			uint8_t *link_frame,
			qdf_size_t link_frame_maxsize,
			qdf_size_t *link_frame_len);

/**
 * util_gen_link_assoc_rsp() - Generate link specific assoc response
 * @frame: Pointer to original association response. This should not contain the
 * 802.11 header, and must start from the fixed fields in the association
 * response. This is required due to some caller semantics built into the end to
 * end design.
 * @frame_len: Length of original association response
 * @isreassoc: Whether this is a re-association response
 * @link_id: Link ID for secondary links
 * @link_addr: Secondary link's MAC address
 * @link_frame: Generated secondary link specific association response. Note
 * that this will start from the 802.11 header (unlike the original association
 * response). This should be ignored in the case of failure.
 * @link_frame_maxsize: Maximum size of generated secondary link specific
 * association response
 * @link_frame_len: Pointer to location where populated length of generated
 * secondary link specific association response should be written. This should
 * be ignored in the case of failure.
 *
 * Generate a link specific logically equivalent association response for the
 * secondary link from the original association response containing a Multi-Link
 * element. This applies to both association and re-association responses.
 * Currently, only two link MLO is supported.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure.
 */
QDF_STATUS
util_gen_link_assoc_rsp(uint8_t *frame, qdf_size_t frame_len, bool isreassoc,
			uint8_t link_id,
			struct qdf_mac_addr link_addr,
			uint8_t *link_frame,
			qdf_size_t link_frame_maxsize,
			qdf_size_t *link_frame_len);

/**
 * util_gen_link_probe_rsp() - Generate link specific probe response
 * @frame: Pointer to original probe response. This should not contain the
 * 802.11 header, and must start from the fixed fields in the probe
 * response. This is required due to some caller semantics built into the end to
 * end design.
 * @frame_len: Length of original probe response
 * @link_addr: Secondary link's MAC address
 * @link_id: Link ID for secondary links
 * @link_frame: Generated secondary link specific probe response. Note
 * that this will start from the 802.11 header (unlike the original probe
 * response). This should be ignored in the case of failure.
 * @link_frame_maxsize: Maximum size of generated secondary link specific
 * probe response
 * @link_frame_len: Pointer to location where populated length of generated
 * secondary link specific probe response should be written. This should
 * be ignored in the case of failure.
 *
 * Generate a link specific logically equivalent probe response for the
 * secondary link from the original probe response containing a Multi-Link
 * element. This applies to both probe responses.
 * Currently, only two link MLO is supported.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure.
 */
QDF_STATUS
util_gen_link_probe_rsp(uint8_t *frame, qdf_size_t frame_len,
			uint8_t link_id,
			struct qdf_mac_addr link_addr,
			uint8_t *link_frame,
			qdf_size_t link_frame_maxsize,
			qdf_size_t *link_frame_len);

/**
 * util_gen_link_probe_rsp_by_mld_addr() - Generate link specific probe response
 * by mld address of the missing link.
 * @frame: Pointer to original probe response. This should not contain the
 * 802.11 header, and must start from the fixed fields in the probe
 * response. This is required due to some caller semantics built into the end to
 * end design.
 * @frame_len: Length of original probe response
 * @link_id: Link ID for secondary links
 * @link_addr: Secondary link's MAC address
 * @ml_probe_mld_addr: MLD address of missing links
 * @link_frame: Generated secondary link specific probe response. Note
 * that this will start from the 802.11 header (unlike the original probe
 * response). This should be ignored in the case of failure.
 * @link_frame_maxsize: Maximum size of generated secondary link specific
 * probe response
 * @link_frame_len: Pointer to location where populated length of generated
 * secondary link specific probe response should be written. This should
 * be ignored in the case of failure.
 *
 * Generate a link specific logically equivalent probe response for the
 * secondary link from the original probe response containing a Multi-Link
 * element. This applies to both probe responses.
 * Currently, only two link MLO is supported.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure.
 */
QDF_STATUS
util_gen_link_probe_rsp_by_mld_addr(uint8_t *frame, qdf_size_t frame_len,
				    uint8_t link_id,
				    struct qdf_mac_addr link_addr,
				    struct qdf_mac_addr ml_probe_mld_addr,
				    uint8_t *link_frame,
				    qdf_size_t link_frame_maxsize,
				    qdf_size_t *link_frame_len);

/**
 * util_gen_link_recfg_assoc_rsp() - Generate link specific assoc response
 * from Link Reconfiguration response frame.
 * @org_assoc_rsp: Pointer to original Association response frame. This
 * should not contain the 802.11 header, and must start from the fixed fields
 * in the Link Reconfiguration Response.
 * This is required due to some caller semantics built into the end to
 * end design.
 * @action_frm: Pointer to Link Reconfiguration response frame.
 * @frame_len: Length of Link Reconfiguration response
 * @ie_offset: IE offset value for action frame
 * @link_id: Link ID for secondary links
 * @link_addr: Secondary link's MAC address
 * @link_frame: Generated secondary link specific association response. Note
 * that this will start from the 802.11 header (unlike the original association
 * response). This should be ignored in the case of failure.
 * @link_frame_maxsize: Maximum size of generated secondary link specific
 * association response
 * @link_frame_len: Pointer to location where populated length of generated
 * secondary link specific association response should be written. This should
 * be ignored in the case of failure.
 *
 * Generate a link specific logically equivalent association response for the
 * secondary link from the Link Reconfiguration response containing a Multi-Link
 * element.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure.
 */
QDF_STATUS
util_gen_link_recfg_assoc_rsp(struct element_info *org_assoc_rsp,
			      uint8_t *action_frm, qdf_size_t frame_len,
			      uint16_t ie_offset,
			      uint8_t link_id,
			      struct qdf_mac_addr link_addr,
			      uint8_t *link_frame,
			      qdf_size_t link_frame_maxsize,
			      qdf_size_t *link_frame_len);

/**
 * util_find_mlie - Find the first Multi-Link element or the start of the first
 * Multi-Link element fragment sequence in a given buffer containing elements,
 * if a Multi-Link element or element fragment sequence exists in the given
 * buffer.
 *
 * @buf: Buffer to be searched for the Multi-Link element or the start of the
 * Multi-Link element fragment sequence
 * @buflen: Length of the buffer
 * @mlieseq: Pointer to location where the starting address of the Multi-Link
 * element or Multi-Link element fragment sequence should be updated if found
 * in the given buffer. The value NULL will be updated to this location if the
 * element or element fragment sequence is not found. This should be ignored by
 * the caller if the function returns error.
 * @mlieseqlen: Pointer to location where the total length of the Multi-Link
 * element or Multi-Link element fragment sequence should be updated if found
 * in the given buffer. This should be ignored by the caller if the function
 * returns error, or if the function indicates that the element or element
 * fragment sequence was not found by providing a starting address of NULL.
 *
 * Find the first Multi-Link element or the start of the first Multi-Link
 * element fragment sequence in a given buffer containing elements, if a
 * Multi-Link element or element fragment sequence exists in the given buffer.
 * The buffer should contain only 802.11 Information elements, and thus should
 * not contain other information like 802.11 header, 802.11 frame body
 * components like fields that are not elements (e.g. Capability Information
 * field, Beacon Interval field), etc.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure
 */
QDF_STATUS
util_find_mlie(uint8_t *buf, qdf_size_t buflen, uint8_t **mlieseq,
	       qdf_size_t *mlieseqlen);

/**
 * util_find_mlie_for_ml_probe_resp_by_mldaddr - Find the basic variant
 * Multi-Link element or the start of the basic variant Multi-Link element
 * fragment sequence in a given buffer containing elements based on the
 * MLD mac address, if a Multi-Link element or element fragment sequence exists
 * in the given buffer.
 *
 * @buf: Buffer to be searched for the Multi-Link element or the start of the
 * Multi-Link element fragment sequence.
 * @buflen: Length of the buffer.
 * @mlieseq: Pointer to location where the starting address of the Multi-Link
 * element or Multi-Link element fragment sequence should be updated if found
 * in the given buffer. The value NULL will be updated to this location if the
 * element or element fragment sequence is not found. This should be ignored by
 * the caller if the function returns error.
 * @mlieseqlen: Pointer to location where the total length of the Multi-Link
 * element or Multi-Link element fragment sequence should be updated if found
 * in the given buffer. This should be ignored by the caller if the function
 * returns error, or if the function indicates that the element or element
 * fragment sequence was not found by providing a starting address of NULL.
 * mac address.
 * @mld_addr: MLD mac address to find the Multi-Link element.
 *
 * Multi-Link Probe response sent by a transmitting BSSID reports two Multi-Link
 * elements: one basic variant element without link info  for the reporting
 * transmitting BSSID and another basic variant element with per-STA profile for
 * the non-transmitting BSSID's partner requested in the Multi-Link probe
 * request. This function aims to fetch the non-transmitting BSSID's Multi-Link
 * element.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure.
 */
QDF_STATUS
util_find_mlie_for_ml_probe_resp_by_mldaddr(uint8_t *buf, qdf_size_t buflen,
					    uint8_t **mlieseq,
					    qdf_size_t *mlieseqlen,
					    struct qdf_mac_addr mld_addr);

/**
 * util_find_mlie_by_variant - Find the first Multi-Link element or the start of
 * the first Multi-Link element fragment sequence in a given buffer containing
 * elements based on variant, if a Multi-Link element or element fragment
 * sequence exists in the given buffer.
 *
 * @buf: Buffer to be searched for the Multi-Link element or the start of the
 * Multi-Link element fragment sequence
 * @buflen: Length of the buffer
 * @mlieseq: Based on the variant, pointer to location where the starting
 * address of the Multi-Link element or Multi-Link element fragment sequence
 * should be updated if found in the given buffer. The value NULL will be
 * updated to this location if the element or element fragment sequence is not
 * found. This should be ignored by the caller if the function returns error.
 * @mlieseqlen: Pointer to location where the total length of the Multi-Link
 * element or Multi-Link element fragment sequence should be updated if found
 * in the given buffer. This should be ignored by the caller if the function
 * returns error, or if the function indicates that the element or element
 * fragment sequence was not found by providing a starting address of NULL.
 * @variant: Multi-Link element variant.  The value should be interpreted by the
 * caller as a member of enum wlan_ml_variant. (This enum is not directly used
 * as an argument, so that non-MLO code that happens to call this function does
 * not need to be aware of the definition of the enum, though such a call would
 * ultimately result in an error).
 *
 * Based on variant, find the Multi-Link element or the start of the Multi-Link
 * element fragment sequence in a given buffer containing elements, if a
 * Multi-Link element or element fragment sequence exists in the given buffer.
 * The buffer should contain only 802.11 Information elements, and thus should
 * not contain other information like 802.11 header, 802.11 frame body
 * components like fields that are not elements (e.g. Capability Information
 * field, Beacon Interval field), etc.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure
 */
QDF_STATUS
util_find_mlie_by_variant(uint8_t *buf, qdf_size_t buflen, uint8_t **mlieseq,
			  qdf_size_t *mlieseqlen, int variant);

/**
 * util_get_mlie_variant() - Get ML IE variant
 * @mlieseq: Starting address of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @mlieseqlen: Total length of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @variant: Pointer to the location where the value of the variant should be
 * updated. On success, the value should be interpreted by the caller as a
 * member of enum wlan_ml_variant. (This enum is not directly used as an
 * argument, so that non-MLO code that happens to call this function does not
 * need to be aware of the definition of the enum, though such a call would
 * ultimately result in an error). The value should be ignored by the caller if
 * the function returns error.
 *
 * Get the variant of the given Multi-Link element or element fragment sequence.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure
 */
QDF_STATUS
util_get_mlie_variant(uint8_t *mlieseq, qdf_size_t mlieseqlen,
		      int *variant);

/**
 * util_get_bvmlie_mldmacaddr() - Get the MLD MAC address
 * @mlieseq: Starting address of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @mlieseqlen: Total length of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @mldmacaddr: Pointer to the location where the MLD MAC address should be
 * updated. This should be ignored by the caller if the function returns error.
 *
 * Get the MLD MAC address from a given Basic variant Multi-Link element
 * or element fragment sequence.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure
 */
QDF_STATUS
util_get_bvmlie_mldmacaddr(uint8_t *mlieseq, qdf_size_t mlieseqlen,
			   struct qdf_mac_addr *mldmacaddr);

/**
 * util_get_bvmlie_eml_cap() - Get the EML capabilities
 * @mlieseq: Starting address of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @mlieseqlen: Total length of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @eml_cap_found: Pointer to the location where a boolean status should be
 * updated indicating whether the EML cabalility was found or not. This should
 * be ignored by the caller if the function returns error.
 * @eml_cap: Pointer to the location where the EML capabilities should be
 * updated. This should be ignored by the caller if the function indicates
 * that the EML capability was not found.
 *
 * Get the EML capabilities from a given Basic variant Multi-Link element or
 * element fragment sequence.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure
 */
QDF_STATUS
util_get_bvmlie_eml_cap(uint8_t *mlieseq, qdf_size_t mlieseqlen,
			bool *eml_cap_found,
			uint16_t *eml_cap);

/**
 * util_get_bvmlie_msd_cap() - Get the MSD capabilities for Basic variant
 * MLO IE
 * @mlieseq: Starting address of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @mlieseqlen: Total length of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @msd_cap_found: Pointer to the location where a boolean status should be
 * updated indicating whether the MSD cabalility was found or not. This should
 * be ignored by the caller if the function returns error.
 * @msd_cap: Pointer to the location where the MSD capabilities should be
 * updated. This should be ignored by the caller if the function indicates
 * that the MSD capability was not found.
 *
 * Get the MSD capabilities from a given Basic variant Multi-Link element or
 * element fragment sequence.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure
 */
QDF_STATUS
util_get_bvmlie_msd_cap(uint8_t *mlieseq, qdf_size_t mlieseqlen,
			bool *msd_cap_found, uint16_t *msd_cap);
/**
 * util_get_bvmlie_primary_linkid() - Get the link identifier
 * @mlieseq: Starting address of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @mlieseqlen: Total length of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @linkidfound: Pointer to the location where a boolean status should be
 * updated indicating whether the link identifier was found or not. This should
 * be ignored by the caller if the function returns error.
 * @linkid: Pointer to the location where the value of the link identifier
 * should be updated. This should be ignored by the caller if the function
 * returns error, or if the function indicates that the link identifier was not
 * found.
 *
 * Get the link identifier from a given Basic variant Multi-Link element or
 * element fragment sequence, of the AP that transmits the Multi-Link
 * element/element fragment sequence or the nontransmitted BSSID in the same
 * multiple BSSID set as the AP that transmits the Multi-Link element/element
 * fragment sequence and that is affiliated with the MLD that is described in
 * the Multi-Link element.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure
 */
QDF_STATUS
util_get_bvmlie_primary_linkid(uint8_t *mlieseq, qdf_size_t mlieseqlen,
			       bool *linkidfound, uint8_t *linkid);

/**
 * util_get_mlie_common_info_len() - Get the MLD common info len
 * @mlieseq: Starting address of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @mlieseqlen: Total length of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @commoninfo_len: Pointer to the location where the value of the MLD common
 * info len should be updated. This should be ignored by the caller if the
 * function returns error.
 *
 * Get the MLD common info len from Multi-Link element transmitted by the AP.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure
 */
QDF_STATUS
util_get_mlie_common_info_len(uint8_t *mlieseq, qdf_size_t mlieseqlen,
			      uint8_t *commoninfo_len);

/**
 * util_get_bvmlie_bssparamchangecnt() - Get the MLD BSS PARAM Change Count
 * @mlieseq: Starting address of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @mlieseqlen: Total length of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @bssparamchangecntfound: Pointer to the location where a boolean status
 * should be updated indicating whether the MLD BSS PARAM Change Count was
 * found or not. This should be ignored by the caller if the function
 * returns error.
 * @bssparamchangecnt: Pointer to the location where the value of the MLD BSS
 * PARAM Change Count should be updated. This should be ignored by the caller
 * if the function returns error, or if the function indicates that the MLD
 * BSS PARAM Change Count was not found.
 *
 * Get the MLD BSS PARAM Change Count from Multi-Link element transmitted
 * by the AP.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure
 */
QDF_STATUS
util_get_bvmlie_bssparamchangecnt(uint8_t *mlieseq, qdf_size_t mlieseqlen,
				  bool *bssparamchangecntfound,
				  uint8_t *bssparamchangecnt);

/**
 * util_get_bvmlie_mldcap() - Get the MLD capabilities
 * @mlieseq: Starting address of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @mlieseqlen: Total length of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @mldcapfound: Pointer to the location where a boolean status should be
 * updated indicating whether the MLD capabilities was found or not. This should
 * be ignored by the caller if the function returns error.
 * @mldcap: Pointer to the location where the value of the MLD capabilities
 * should be updated. This should be ignored by the caller if the function
 * returns error, or if the function indicates that the MLD capabilities was not
 * found.
 *
 * Get the MLD capabilities from a given Basic variant Multi-Link element or
 * element fragment sequence, of the AP that transmits the Multi-Link
 * element/element fragment sequence or the nontransmitted BSSID in the same
 * multiple BSSID set as the AP that transmits the Multi-Link element/element
 * fragment sequence and that is affiliated with the MLD that is described in
 * the Multi-Link element.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure
 */
QDF_STATUS
util_get_bvmlie_mldcap(uint8_t *mlieseq, qdf_size_t mlieseqlen,
		       bool *mldcapfound, uint16_t *mldcap);
/**
 * util_get_bvmlie_ext_mld_cap_op_info() - Get Ext MLD Capabilities and
 * operation
 * @mlie_seq: Starting address of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @mlie_seqlen: Total length of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @ext_mld_cap_found: Pointer to the location where a boolean status should be
 * updated indicating whether the Ext MLD capabilities was found or not.
 * This should be ignored by the caller if the function returns error.
 * @ext_mld_cap: Pointer to the location where the value of the Ext MLD
 * capabilities should be updated. This should be ignored by the caller if the
 * function returns error, or if the function indicates that the MLD
 * capabilities was not found.
 *
 * Get the Ext MLD capabilities from a given Basic variant Multi-Link element or
 * element fragment sequence, of the AP that transmits the Multi-Link element/
 * element fragment sequence or the non-transmitted BSSID in the same
 * multiple BSSID set as the AP that transmits the Multi-Link element/element
 * fragment sequence and that is affiliated with the MLD that is described in
 * the Multi-Link element.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure
 */
QDF_STATUS
util_get_bvmlie_ext_mld_cap_op_info(uint8_t *mlie_seq, qdf_size_t mlie_seqlen,
				    bool *ext_mld_cap_found,
				    uint16_t *ext_mld_cap);

/**
 * util_get_bvmlie_persta_partner_info() - Get per-STA partner link information
 * @mlieseq: Starting address of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @mlieseqlen: Total length of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @partner_info: Pointer to the location where the partner link information
 * should be updated. This should be ignored by the caller if the function
 * returns error. Note that success will be returned and the number of links in
 * this structure will be reported as 0, if no Link Info is found, or no per-STA
 * profile is found, or if none of the per-STA profiles includes a MAC address
 * in the STA Info field (assuming no errors are encountered).
 * @subtype: Frame Subtype
 *
 * Get partner link information and NSTR capability information in the
 * per-STA profiles present in a Basic variant Multi-Link element.
 * The partner link information is returned only for those per-STA profiles
 * which have a MAC address in the STA Info field.
 * The NSTR capability information is returned only for those per-STA profiles
 * which are Complete per-STA profiles.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure
 */
QDF_STATUS
util_get_bvmlie_persta_partner_info(uint8_t *mlieseq,
				    qdf_size_t mlieseqlen,
				    struct mlo_partner_info *partner_info,
				    uint8_t subtype);

#ifdef WLAN_FEATURE_11BN
/**
 * util_get_bvmlie_persta_uhr_cap() - Get UHR capabilities from a per-STA
 * profile in a Basic Multi-Link element.
 * @mlieseq: Starting address of the Basic Multi-Link element sequence
 * @mlieseqlen: Total length of the Multi-Link element sequence
 * @link_id: Link ID of the requested per-STA profile
 * @uhr_cap: Output UHR capability payload. The caller owns the allocated
 * buffer and must free uhr_cap->ptr with qdf_mem_free().
 *
 * Return: QDF_STATUS_SUCCESS if the UHR Capabilities IE is found, an error
 * status otherwise.
 */
QDF_STATUS
util_get_bvmlie_persta_uhr_cap(uint8_t *mlieseq, qdf_size_t mlieseqlen,
			       uint8_t link_id, struct element_info *uhr_cap);

/**
 * util_get_bvmlie_persta_uhr_op() - Get UHR operation from a per-STA profile
 * in a Basic Multi-Link element.
 * @mlieseq: Starting address of the Basic Multi-Link element sequence
 * @mlieseqlen: Total length of the Multi-Link element sequence
 * @link_id: Link ID of the requested per-STA profile
 * @uhr_op: Output UHR operation payload. The caller owns the allocated buffer
 * and must free uhr_op->ptr with qdf_mem_free().
 *
 * Return: QDF_STATUS_SUCCESS if the UHR Operation IE is found, an error
 * status otherwise.
 */
QDF_STATUS
util_get_bvmlie_persta_uhr_op(uint8_t *mlieseq, qdf_size_t mlieseqlen,
			      uint8_t link_id, struct element_info *uhr_op);

/**
 * util_get_bvmlie_persta_profile_buf() - Locate and defragment the per-STA
 * profile for a given link ID in a Basic Multi-Link element, for direct
 * lookup of multiple Capability/Operation elements against it.
 * @mlieseq: Starting address of the Basic Multi-Link element sequence
 * @mlieseqlen: Total length of the Multi-Link element sequence
 * @link_id: Link ID of the requested per-STA profile
 * @payload_copy: Output; set to an allocated buffer holding the
 * defragmented ML IE payload on success. *sta_prof points inside this
 * buffer, so the caller must keep it alive for as long as *sta_prof is
 * read, and must free it with qdf_mem_free() exactly once when done.
 * @sta_prof: Output; set to the start of the per-STA profile's STA Profile
 * field, suitable for wlan_get_ie_ptr_from_eid()/
 * wlan_get_ext_ie_ptr_from_ext_id() lookups.
 * @sta_prof_len: Output; length of *sta_prof.
 *
 * Return: QDF_STATUS_SUCCESS if the per-STA profile for @link_id was found,
 * an error status otherwise (in which case *payload_copy is left NULL and
 * nothing needs to be freed).
 */
QDF_STATUS
util_get_bvmlie_persta_profile_buf(uint8_t *mlieseq, qdf_size_t mlieseqlen,
				   uint8_t link_id, uint8_t **payload_copy,
				   uint8_t **sta_prof,
				   qdf_size_t *sta_prof_len);
#endif /* WLAN_FEATURE_11BN */

/**
 * util_get_prvmlie_mldid - Get the MLD ID from a given Probe Request
 * variant Multi-Link element , of the STA that transmits ML Probe Request
 * with the Multi-Link element
 *
 * @mlieseq: Starting address of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @mlieseqlen: Total length of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @mldidfound: Pointer to the location where a boolean status should be
 * updated indicating whether the MLD ID was found or not. This should
 * be ignored by the caller if the function returns error.
 * @mldid: Pointer to the location where the value of the MLD ID
 * should be updated. This should be ignored by the caller if the function
 * returns error, or if the function indicates that the MLD ID was not
 * found.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure
 */
QDF_STATUS
util_get_prvmlie_mldid(uint8_t *mlieseq, qdf_size_t mlieseqlen,
		       bool *mldidfound, uint8_t *mldid);

/**
 * util_get_prvmlie_persta_link_id() - Get per-STA probe req link information
 *
 * @mlieseq: Starting address of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @mlieseqlen: Total length of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @probereq_info: Pointer to the location where the probe req link information
 * should be updated. This should be ignored by the caller if the function
 * returns error. Note that success will be returned and the number of links in
 * this structure will be reported as 0, if no Link Info is found, or no per-STA
 * profile is found.
 *
 * Get probe req link information in the per-STA profiles present in a Probe req
 * variant Multi-Link element.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure
 */
QDF_STATUS
util_get_prvmlie_persta_link_id(uint8_t *mlieseq,
				qdf_size_t mlieseqlen,
				struct mlo_probereq_info *probereq_info);

/**
 * util_get_rvmlie_mldmacaddr() - Get the MLD MAC address from a given Reconfig
 * variant Multi-Link element.
 *
 * @mlieseq: Starting address of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @mlieseqlen: Total length of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @mldmacaddr: Pointer to the location where the MLD MAC address should be
 * updated. This should be ignored by the caller if the function returns error.
 * @is_mldmacaddr_found: mld address found or not
 *
 * Get the MLD MAC address from a given Reconfig variant Multi-Link element
 * or element fragment sequence.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure
 */
QDF_STATUS
util_get_rvmlie_mldmacaddr(uint8_t *mlieseq, qdf_size_t mlieseqlen,
			   struct qdf_mac_addr *mldmacaddr,
			   bool *is_mldmacaddr_found);

/**
 * util_get_rvmlie_persta_link_info() - Get per-STA reconfig link information
 *
 * @mlieseq: Starting address of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @mlieseqlen: Total length of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @reconfig_info: Pointer to the location where the reconfig link information
 * should be updated. This should be ignored by the caller if the function
 * returns error. Note that success will be returned and the number of links in
 * this structure will be reported as 0, if no Link Info is found, or no per-STA
 * profile is found.
 *
 * Get reconfig link information in the per-STA profiles present in a Reconfig
 * variant Multi-Link element.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure.
 */
QDF_STATUS
util_get_rvmlie_persta_link_info(uint8_t *mlieseq,
				 qdf_size_t mlieseqlen,
				 struct ml_rv_info *reconfig_info);

/**
 * util_get_pav_mlie_link_info() - Get priority access link information
 *
 * @mlieseq: Starting address of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @mlieseqlen: Total length of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @pa_info: Pointer to the location where the priority access multi link
 * information is stored.
 *
 * Get EPCS priority access information from Priority Access Multi-Link element.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure.
 */
QDF_STATUS util_get_pav_mlie_link_info(uint8_t *mlieseq,
				       qdf_size_t mlieseqlen,
				       struct ml_pa_info *pa_info);

/**
 * util_find_extn_eid() - Find the occurrence of an element with given
 * extension element ID in an element buffer
 * @eid: Element ID to look for
 * @extn_eid: Extension Element ID to look for
 * @frame: Buffer containing the element(s) to be searched
 * @len: Length of the buffer
 *
 * Return: element pointer if found, NULL otherwise
 */
uint8_t *util_find_extn_eid(uint8_t eid, uint8_t extn_eid,
			    uint8_t *frame, qdf_size_t len);

/**
 * util_assocreq_parse_mlo_phy_caps_from_body() - Auto-align VHT/HT/HE/EHT/MLO
 * caps in an MLO-IE's Per-STA profile's IE data from Association or
 * Reassociation Request frame body
 * @ies: Pointer to the frame body IEs, no MAC header, no fixed fields
 * @ies_len: Length of IEs
 * @caps: Output. Zeroed and filled in by this function; it is not an error
 * for any individual capability or the Multi-Link element to be absent.
 *
 * Walk the IE list of an Association/Reassociation Request frame body and
 * auto-align pointers/lengths onto the frame buffer for the HT, VHT, HE, and
 * EHT Capabilities elements in the per-STA profile of Multi-Link element.
 * If the Multi-Link element (and/or any Per-STA Profile within it) was
 * fragmented on the wire, it is defragmented into a contiguous buffer first.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure. A missing capability/element
 * is not treated as an error.
 */
QDF_STATUS
util_assocreq_parse_mlo_phy_caps_from_body(uint8_t *ies, qdf_size_t ies_len,
					   struct wlan_assocreq_phy_caps *caps);

/**
 * util_free_assocreq_phy_mlo_caps() - Free resources held by caps
 * @caps: Caps previously filled in by util_parse_assocreq_phy_mlo_caps_body()
 *
 * Frees caps->mlo_payload (the only heap allocation) and zeroes the struct.
 */
void util_free_assocreq_phy_mlo_caps(struct wlan_assocreq_phy_caps *caps);

/**
 * util_assocreq_build_mlo_ie() - Re-fragment a parsed Multi-Link element back
 * into wire-format bytes
 * @caps: Caps previously filled in by util_parse_assocreq_phy_mlo_caps_body();
 * caps->mlo_ie/mlo_payload must be non-NULL (i.e. a Multi-Link element must
 * have been found)
 * @outbuf: Buffer to receive the rebuilt Multi-Link element, including the
 * lead element header and any Fragment IEs/subelements required
 * @outbuf_maxsize: Maximum size of outbuf
 * @outlen: Pointer to location where the length of the rebuilt bytes written
 * to outbuf should be updated. Ignored on failure.
 *
 * Rebuilds, bottom-up, a wire-format Multi-Link element: each Per-STA
 * Profile is re-fragmented (if its payload_len requires it) using the
 * lengths recorded during parsing, then the resulting Link Info plus the
 * unchanged Common Info and mlcontrol are re-fragmented at the element
 * level. Uses the existing wlan_create_elem_fragseq()/
 * wlan_create_subelem_fragseq() primitives rather than new byte-splitting
 * logic.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure
 */
QDF_STATUS
util_assocreq_build_mlo_ie(struct wlan_assocreq_phy_caps *caps,
			   uint8_t *outbuf, qdf_size_t outbuf_maxsize,
			   qdf_size_t *outlen);
#else
static inline QDF_STATUS
util_assocreq_parse_mlo_phy_caps_from_body(uint8_t *ies, qdf_size_t ies_len,
					   struct wlan_assocreq_phy_caps *caps)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline void
util_free_assocreq_phy_mlo_caps(struct wlan_assocreq_phy_caps *caps)
{
}

static inline QDF_STATUS
util_assocreq_build_mlo_ie(struct wlan_assocreq_phy_caps *caps,
			   uint8_t *outbuf, qdf_size_t outbuf_maxsize,
			   qdf_size_t *outlen)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline QDF_STATUS
util_gen_link_assoc_req(uint8_t *frame, qdf_size_t frame_len, bool isreassoc,
			uint8_t link_id,
			struct qdf_mac_addr link_addr,
			uint8_t *link_frame,
			qdf_size_t link_frame_maxsize,
			qdf_size_t *link_frame_len)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline QDF_STATUS
util_gen_link_assoc_rsp(uint8_t *frame, qdf_size_t frame_len, bool isreassoc,
			uint8_t link_id,
			struct qdf_mac_addr link_addr,
			uint8_t *link_frame,
			qdf_size_t link_frame_maxsize,
			qdf_size_t *link_frame_len)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline QDF_STATUS
util_find_mlie(uint8_t *buf, qdf_size_t buflen, uint8_t **mlieseq,
	       qdf_size_t *mlieseqlen)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline QDF_STATUS
util_find_mlie_by_variant(uint8_t *buf, qdf_size_t buflen, uint8_t **mlieseq,
			  qdf_size_t *mlieseqlen)
{
	return QDF_STATUS_E_FAILURE;
}

static inline QDF_STATUS
util_get_mlie_variant(uint8_t *mlieseq, qdf_size_t mlieseqlen,
		      int *variant)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline QDF_STATUS
util_get_mlie_common_info_len(uint8_t *mlieseq, qdf_size_t mlieseqlen,
			      uint8_t *commoninfo_len)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline QDF_STATUS
util_get_bvmlie_bssparamchangecnt(uint8_t *mlieseq, qdf_size_t mlieseqlen,
				  bool *bssparamchangecntfound,
				  uint8_t *bssparamchangecnt)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline QDF_STATUS
util_get_bvmlie_mldmacaddr(uint8_t *mlieseq, qdf_size_t mlieseqlen,
			   struct qdf_mac_addr *mldmacaddr)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline QDF_STATUS
util_get_bvmlie_eml_cap(uint8_t *mlieseq, qdf_size_t mlieseqlen,
			bool *eml_cap_found,
			uint16_t *eml_cap)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline QDF_STATUS
util_get_bvmlie_msd_cap(uint8_t *mlieseq, qdf_size_t mlieseqlen,
			bool *msd_cap_found,
			uint16_t *msd_cap)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline QDF_STATUS
util_get_bvmlie_primary_linkid(uint8_t *mlieseq, qdf_size_t mlieseqlen,
			       bool *linkidfound, uint8_t *linkid)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline QDF_STATUS
util_get_bvmlie_persta_partner_info(uint8_t *mlieseq,
				    qdf_size_t mlieseqlen,
				    struct mlo_partner_info *partner_info,
				    uint8_t subtype)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline QDF_STATUS
util_get_prvmlie_persta_link_id(uint8_t *mlieseq,
				qdf_size_t mlieseqlen,
				struct mlo_probereq_info *probereq_info)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline QDF_STATUS
util_get_prvmlie_mldid(uint8_t *mlieseq, qdf_size_t mlieseqlen,
		       bool *mldcapfound, uint8_t *mldcap)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline QDF_STATUS
util_get_rvmlie_mldmacaddr(uint8_t *mlieseq, qdf_size_t mlieseqlen,
			   struct qdf_mac_addr *mldmacaddr,
			   bool *is_mldmacaddr_found)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline QDF_STATUS
util_get_rvmlie_persta_link_info(uint8_t *mlieseq,
				 qdf_size_t mlieseqlen,
				 struct ml_rv_info *reconfig_info)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline
QDF_STATUS util_get_pav_mlie_link_info(uint8_t *mlieseq,
				       qdf_size_t mlieseqlen,
				       struct ml_pa_info *pa_info)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline
uint8_t *util_find_extn_eid(uint8_t eid, uint8_t extn_eid,
			    uint8_t *frame, qdf_size_t len)
{
	return NULL;
}
#endif /* WLAN_FEATURE_11BE_MLO */

#ifdef WLAN_FEATURE_11BN_ECU
/**
 * util_get_bvmlie_ecu_param_change_count() - Get the Enhanced BSS Parameter
 * Change Count from a Basic variant Multi-Link element
 * @mlieseq: Starting address of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @mlieseqlen: Total length of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @ecu_param_change_count_present: Pointer to the location where a boolean
 * status should be updated indicating whether the Enhanced BSS Parameter
 * Change Count was found or not. This should be ignored by the caller if the
 * function returns error.
 * @ecu_param_change_count: Pointer to the location where the 4-bit Enhanced
 * BSS Parameter Change Count value should be updated. This should be ignored
 * by the caller if the function returns error, or if the function indicates
 * that the field was not found.
 * @ecu_type: Pointer to the location where the 3-bit Critical Update Type
 * value should be updated. This should be ignored by the caller if the
 * function returns error, or if the function indicates that the field was
 * not found.
 *
 * Get the Enhanced BSS Parameter Change Count (EBPCC) and Critical Update
 * Type from the Common Info field of a Basic variant Multi-Link element or
 * element fragment sequence, per IEEE P802.11bn/D1.4 S9.4.2.323.2.3.
 * The EBPCC is present only when the Enhanced Critical Update Information
 * Present bit (bit 7) is set in the ML Control Presence Bitmap.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure
 */
QDF_STATUS
util_get_bvmlie_ecu_param_change_count(uint8_t *mlieseq, qdf_size_t mlieseqlen,
				       bool *ecu_param_change_count_present,
				       uint8_t *ecu_param_change_count,
				       uint8_t *ecu_type);

/**
 * util_get_bvmlie_persta_ecu_info() - Get per-STA ECU info from Basic variant
 * Multi-Link element Per-STA Profile subelements
 * @mlieseq: Starting address of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @mlieseqlen: Total length of the Multi-Link element or Multi-Link element
 * fragment sequence
 * @persta_ecu_info: Pointer to array where per-STA ECU info should be stored.
 * This should be ignored by the caller if the function returns error.
 * @num_persta_ecu_info: Pointer to location where the number of valid entries
 * in persta_ecu_info should be updated. This should be ignored by the caller
 * if the function returns error.
 *
 * Get per-STA Enhanced BSS Parameter Change Count (EBPCC) from Per-STA Profile
 * subelements in a Basic variant Multi-Link element or element fragment
 * sequence.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure
 */
QDF_STATUS
util_get_bvmlie_persta_ecu_info(uint8_t *mlieseq, qdf_size_t mlieseqlen,
				struct mlo_persta_ecu_info *persta_ecu_info,
				uint8_t *num_persta_ecu_info);

/**
 * util_gen_link_beacon() - Generate link specific beacon
 * @frame: Pointer to original beacon frame body (after 802.11 header),
 * starting from the fixed fields (Timestamp, Beacon Interval, Capability).
 * @frame_len: Length of original beacon frame body
 * @link_id: Link ID for the secondary link
 * @link_addr: Secondary link's MAC address
 * @link_frame: Buffer for the generated link-specific beacon. This will
 * include the 802.11 header. Should be ignored on failure.
 * @link_frame_maxsize: Maximum size of the generated link-specific beacon
 * @link_frame_len: Pointer to location where the populated length of the
 * generated link-specific beacon should be written. Should be ignored on
 * failure.
 *
 * Generate a link-specific logically equivalent beacon for the secondary link
 * from the original beacon containing a Basic variant Multi-Link element.
 *
 * Return: QDF_STATUS_SUCCESS in the case of success, QDF_STATUS value giving
 * the reason for error in the case of failure.
 */
QDF_STATUS
util_gen_link_beacon(uint8_t *frame, qdf_size_t frame_len,
		     uint8_t link_id,
		     struct qdf_mac_addr link_addr,
		     uint8_t *link_frame,
		     qdf_size_t link_frame_maxsize,
		     qdf_size_t *link_frame_len);
#else
static inline QDF_STATUS
util_get_bvmlie_ecu_param_change_count(uint8_t *mlieseq, qdf_size_t mlieseqlen,
				       bool *ecu_param_change_count_present,
				       uint8_t *ecu_param_change_count,
				       uint8_t *ecu_type)
{
	return QDF_STATUS_E_NOSUPPORT;
}

static inline QDF_STATUS
util_gen_link_beacon(uint8_t *frame, qdf_size_t frame_len,
		     uint8_t link_id,
		     struct qdf_mac_addr link_addr,
		     uint8_t *link_frame,
		     qdf_size_t link_frame_maxsize,
		     qdf_size_t *link_frame_len)
{
	return QDF_STATUS_E_NOSUPPORT;
}
#endif /* WLAN_FEATURE_11BN_ECU */
#endif /* _WLAN_UTILS_MLO_H_ */
