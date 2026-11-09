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

#if  !defined(_I_QDF_PAGE_POOL_H)
#define _I_QDF_PAGE_POOL_H

#include <linux/version.h>
#include <linux/skbuff.h>
#include "qdf_types.h"
#include "i_qdf_trace.h"

#if defined(DP_FEATURE_RX_BUFFER_RECYCLE) || defined(DP_FEATURE_TX_PAGE_POOL)

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 6, 0)
#include <net/page_pool/helpers.h>
#include <net/page_pool/types.h>
#else
#include <net/page_pool.h>
#endif

typedef struct page_pool *__qdf_page_pool_t;

/**
 * __qdf_is_pp_nbuf: Check if SKB memory is from page pool
 *
 * @skb: SKB reference
 *
 * Return: True/False
 */
bool __qdf_is_pp_nbuf(struct sk_buff *skb);

/**
 * __qdf_page_pool_alloc_page: Allocate full page from page pool
 *
 * @pp: Page Pool reference
 *
 * Return: Page reference
 */
struct page *__qdf_page_pool_alloc_page(__qdf_page_pool_t pp);

/**
 * __qdf_page_pool_get_dma_addr: Get DMA address of the page pool page
 *
 * @page: Reference to the page
 *
 * Return: DMA address of the page
 */
dma_addr_t __qdf_page_pool_get_dma_addr(struct page *page);

/**
 * __qdf_page_pool_empty() - Check page pool empty condition
 *
 * @pp: Page Pool Reference
 *
 * Return: true/false
 */
static inline bool __qdf_page_pool_empty(__qdf_page_pool_t pp)
{
	return !pp->alloc.count && ptr_ring_empty(&pp->ring);
}

/**
 * __qdf_page_pool_has_frag() - Check if frag_page can satisfy allocation size
 *
 * @pp: Page Pool Reference
 * @size: Requested buffer size
 * @align: Requested alignment
 *
 * Return: true if current frag_page has enough remaining space, false otherwise
 */
static inline bool __qdf_page_pool_has_frag(__qdf_page_pool_t pp, size_t size,
					    int align)
{
	if (!pp->frag_page)
		return false;

	if (align)
		size += (align - 1);

	size = SKB_DATA_ALIGN(size) +
	       SKB_DATA_ALIGN(sizeof(struct skb_shared_info));

	return pp->frag_offset + size <= (PAGE_SIZE << pp->p.order);
}

/**
 * __qdf_page_pool_alloc_frag() - Allocate frag buffer from page pool
 *
 * @pp: Page Pool Reference
 * @offset: Buffer offset reference within the page
 * @size: Buffer size
 *
 * Return: Allocated page reference
 */
struct page *__qdf_page_pool_alloc_frag(__qdf_page_pool_t pp, uint32_t *offset,
					size_t size);

/**
 * __qdf_page_pool_put_page() - Decrement frag reference count of page pool page
 *
 * @pp: Page Pool reference
 * @page: Page reference
 * @direct_recycle: Direct recycle to lockless cache in page pool
 *
 * Return: None
 */
void __qdf_page_pool_put_page(__qdf_page_pool_t pp, struct page *page,
			      bool direct_recycle);

/**
 * __qdf_page_pool_create() - Create page_pool
 *
 * @osdev: Device handle
 * @pool_size: Pool Size
 * @pp_page_size: Page pool page size
 * @dir: DMA direction
 * @rx_pp_track_id: Pointer to store the track id assigned by tracker
 *
 * Return: Page Pool Reference
 */
__qdf_page_pool_t
__qdf_page_pool_create(qdf_device_t osdev, size_t pool_size,
		       size_t pp_page_size, qdf_dma_dir_t dir,
		       int *rx_pp_track_id);

/**
 * __qdf_page_pool_destroy() - Destroy page_pool
 * @pp: Page Pool Reference
 *
 * Return: None
 */
void __qdf_page_pool_destroy(__qdf_page_pool_t pp);

/**
 * __qdf_page_pool_get_page_hold_cnt() - Get total pages ever allocated
 *
 * @pp: Page Pool reference
 *
 * Return: pages_state_hold_cnt (monotonically increasing)
 */
uint32_t __qdf_page_pool_get_page_hold_cnt(__qdf_page_pool_t pp);

/**
 * __qdf_page_pool_get_inflight_cnt() - Get number of inflight pages
 *
 * @pp: Page Pool reference
 *
 * Returns the number of pages currently held by consumers
 * (pages_state_hold_cnt - pages_state_release_cnt).  This matches the
 * value printed by the kernel's page_pool_release_retry() warning.
 *
 * Return: Number of inflight pages
 */
uint32_t __qdf_page_pool_get_inflight_cnt(__qdf_page_pool_t pp);

/**
 * __qdf_page_pool_inc_buf_count() - Increment page count for a pool
 * @nbuf: Network buffer
 *
 * Return: None
 */
void __qdf_page_pool_inc_buf_count(struct sk_buff *nbuf);

/**
 * __qdf_page_pool_dec_buf_count() - Decrement page count for a pool
 * @nbuf: Network buffer
 *
 * Return: None
 */
void __qdf_page_pool_dec_buf_count(struct sk_buff *nbuf);

/**
 * __qdf_page_pool_check_inflight_buffers() - Check if page pool has in-flight
 *					      buffers
 * @pp: Page pool pointer
 * @rx_pp_idx: Page pool tracker index for rx page pool
 *
 * Return: true if there are inflight buffers, false otherwise
 */
bool __qdf_page_pool_check_inflight_buffers(__qdf_page_pool_t pp,
					    int rx_pp_idx);

/**
 * __qdf_page_pool_get_buf_count() - Read raw in-flight buffer counter
 * @pp: Page pool pointer
 * @rx_pp_idx: Page pool tracker index
 *
 * Return: buff_count value, or -1 if pp/idx invalid or mismatched
 */
int __qdf_page_pool_get_buf_count(__qdf_page_pool_t pp, int rx_pp_idx);

/**
 * __qdf_page_pool_get_alloc_cache_count() - Get per-CPU alloc cache count
 * @pp: Page pool pointer
 *
 * Returns pp->alloc.count: number of pages currently sitting in the
 * per-CPU lockless alloc cache (i.e. already recycled back to the pool
 * but not yet re-handed to a consumer).  When buff_count==0 and this
 * value is less than pool_size, pages are still in transit between
 * kfree_skb and the cache — the pool must not be destroyed yet.
 *
 * Return: alloc cache count
 */
u32 __qdf_page_pool_get_alloc_cache_count(__qdf_page_pool_t pp);

#else

typedef void *__qdf_page_pool_t;

/**
 * __qdf_is_pp_nbuf: Check if SKB memory is from page pool
 *
 * @skb: SKB reference
 *
 * Return: True/False
 */
static inline bool __qdf_is_pp_nbuf(struct sk_buff *skb)
{
	return false;
}

/**
 * __qdf_page_pool_alloc_page: Allocate full page from page pool
 *
 * @pp: Page Pool reference
 *
 * Return: Page reference
 */
static inline struct page *__qdf_page_pool_alloc_page(__qdf_page_pool_t pp)
{
	return NULL;
}

/**
 * __qdf_page_pool_get_dma_addr: Get DMA address of the page pool page
 *
 * @page: Reference to the page
 *
 * Return: DMA address of the page
 */
static inline dma_addr_t __qdf_page_pool_get_dma_addr(struct page *page)
{
	return 0;
}

/**
 * __qdf_page_pool_empty() - Check page pool empty condition
 *
 * @pp: Page Pool Reference
 *
 * Return: true/false
 */
static inline bool __qdf_page_pool_empty(__qdf_page_pool_t pp)
{
	return false;
}

/**
 * __qdf_page_pool_has_frag() - Check if frag_page can satisfy allocation size
 *
 * @pp: Page Pool Reference
 * @size: Requested buffer size
 * @align: Requested alignment
 *
 * Return: true if current frag_page has enough remaining space, false otherwise
 */
static inline bool __qdf_page_pool_has_frag(__qdf_page_pool_t pp, size_t size,
					    int align)
{
	return false;
}

/**
 * __qdf_page_pool_alloc_frag() - Allocate frag buffer from page pool
 *
 * @pp: Page Pool Reference
 * @offset: Buffer offset reference within the page
 * @size: Buffer size
 *
 * Return: Allocated page reference
 */
static inline struct page *
__qdf_page_pool_alloc_frag(__qdf_page_pool_t pp, uint32_t *offset, size_t size)
{
	return NULL;
}

/**
 * __qdf_page_pool_put_page() - Decrement frag reference count of page pool page
 *
 * @pp: Page Pool reference
 * @page: Page reference
 * @direct_recycle: Direct recycle to lockless cache in page pool
 *
 * Return: None
 */
static inline void
__qdf_page_pool_put_page(__qdf_page_pool_t pp, struct page *page,
			 bool direct_recycle)
{
}

/**
 * __qdf_page_pool_create() - Create page_pool
 *
 * @osdev: Device handle
 * @pool_size: Pool Size
 * @pp_page_size: Page pool page size
 * @dir: DMA direction
 * @rx_pp_track_id: Pointer to store the track id assigned by tracker
 *
 * Return: Page Pool Reference
 */
static inline __qdf_page_pool_t
__qdf_page_pool_create(qdf_device_t osdev, size_t pool_size,
		       size_t pp_page_size, qdf_dma_dir_t dir,
		       int *rx_pp_track_id)
{
	return NULL;
}

/**
 * __qdf_page_pool_destroy() - Destroy page_pool
 * @pp: Page Pool Reference
 *
 * Return: None
 */
static inline void __qdf_page_pool_destroy(__qdf_page_pool_t pp)
{
}

/**
 * __qdf_page_pool_get_page_hold_cnt() - Get total pages ever allocated
 *
 * @pp: Page Pool reference
 *
 * Return: 0 (stub)
 */
static inline uint32_t
__qdf_page_pool_get_page_hold_cnt(__qdf_page_pool_t pp)
{
	return 0;
}

/**
 * __qdf_page_pool_get_inflight_cnt() - Get number of inflight pages
 *
 * @pp: Page Pool reference
 *
 * Return: 0 (stub)
 */
static inline uint32_t
__qdf_page_pool_get_inflight_cnt(__qdf_page_pool_t pp)
{
	return 0;
}

/**
 * __qdf_page_pool_inc_buf_count() - Increment page count for a pool
 * @nbuf: Network buffer
 *
 * Return: None
 */
static inline void __qdf_page_pool_inc_buf_count(struct sk_buff *nbuf)
{
}

/**
 * __qdf_page_pool_dec_buf_count() - Decrement page count for a pool
 * @nbuf: Network buffer
 *
 * Return: None
 */
static inline void __qdf_page_pool_dec_buf_count(struct sk_buff *nbuf)
{
}

/**
 * __qdf_page_pool_check_inflight_buffers() - Check if page pool has in-flight
 *					      buffers
 * @pp: Page pool pointer
 * @rx_pp_idx: Page pool tracker index for rx page pool
 *
 * Return: true if there are inflight buffers, false otherwise
 */
static inline bool
__qdf_page_pool_check_inflight_buffers(__qdf_page_pool_t pp, int rx_pp_idx)
{
	return false;
}

/**
 * __qdf_page_pool_get_buf_count() - Read raw in-flight buffer counter
 * @pp: Page pool pointer
 * @rx_pp_idx: Page pool tracker index
 *
 * Return: buff_count value, or -1 if pp/idx invalid or mismatched
 */
static inline int
__qdf_page_pool_get_buf_count(__qdf_page_pool_t pp, int rx_pp_idx)
{
	return -QDF_STATUS_E_FAILURE;
}

/**
 * __qdf_page_pool_get_alloc_cache_count() - Get per-CPU alloc cache count
 * @pp: Page pool pointer
 *
 * Return: 0 (stub)
 */
static inline u32 __qdf_page_pool_get_alloc_cache_count(__qdf_page_pool_t pp)
{
	return 0;
}

#endif /* DP_FEATURE_RX_BUFFER_RECYCLE  || DP_FEATURE_TX_PAGE_POOL */
#endif /* _I_QDF_PAGE_POOL_H */
