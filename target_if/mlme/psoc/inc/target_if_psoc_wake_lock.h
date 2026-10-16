/*
 * Copyright (c) 2013-2021 The Linux Foundation. All rights reserved.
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
 * DOC: target_if_psoc_wake_lock.h
 *
 * This file provides declaration for wakelock APIs
 */

#ifndef __TARGET_IF_PSOC_WAKE_LOCK_H__
#define __TARGET_IF_PSOC_WAKE_LOCK_H__

#include <wlan_objmgr_psoc_obj.h>
#include <qdf_lock.h>

#ifdef FEATURE_VDEV_OPS_WAKELOCK
/**
 *  struct psoc_mlme_wakelock - psoc wake lock sub structure
 *  @start_wakelock: wakelock for vdev start
 *  @stop_wakelock: wakelock for vdev stop
 *  @delete_wakelock: wakelock for vdev delete
 *  @prevent_runtime_lock: run time lock
 *  @roam_sync_runtime_lock: roam sync runtime lock
 *  @roam_auth_status_wakelock: wakelock to hold off APPS suspend during the
 *				roam auth-status handshake with userspace
 *  @roam_auth_status_runtime_lock: runtime PM lock for the roam auth-status
 *				    handshake
 *  @is_link_up: flag to check link status
 *  @is_roam_lock_acquired: flag to check if roam lock is taken
 *  @is_auth_status_lock_acquired: flag to check if roam auth-status lock
 *				   is taken
 */
struct psoc_mlme_wakelock {
	qdf_wake_lock_t start_wakelock;
	qdf_wake_lock_t stop_wakelock;
	qdf_wake_lock_t delete_wakelock;
	qdf_runtime_lock_t prevent_runtime_lock;
	qdf_runtime_lock_t roam_sync_runtime_lock;
	qdf_wake_lock_t roam_auth_status_wakelock;
	qdf_runtime_lock_t roam_auth_status_runtime_lock;
	bool is_link_up;
	bool is_roam_lock_acquired;
	bool is_auth_status_lock_acquired;
};
#endif

enum wakelock_mode {
	START_WAKELOCK,
	STOP_WAKELOCK,
	DELETE_WAKELOCK
};

#ifdef FEATURE_VDEV_OPS_WAKELOCK

/**
 * target_if_wake_lock_init() - API to initialize wakelocks:
 *                              start, stop and delete.
 * @psoc: pointer to psoc
 *
 * This also initialize the runtime lock
 *
 * Return: None
 */
void target_if_wake_lock_init(struct wlan_objmgr_psoc *psoc);

/**
 * target_if_wake_lock_deinit() - API to destroy wakelocks:
 *                                start, stop and delete.
 * @psoc: pointer to psoc
 *
 * This also destroy the runtime lock
 *
 * Return: None
 */
void target_if_wake_lock_deinit(struct wlan_objmgr_psoc *psoc);

/**
 * target_if_wake_lock_timeout_acquire() - acquire the start wakelock
 * @psoc: pointer to psoc
 * @mode: wakelock mode
 *
 * This also acquires the target_if runtime pm lock.
 *
 * Return: Success/Failure
 */
QDF_STATUS target_if_wake_lock_timeout_acquire(struct wlan_objmgr_psoc *psoc,
					       enum wakelock_mode mode);
/**
 * target_if_wake_lock_timeout_release() - release the start wakelock
 * @psoc: pointer to psoc
 * @mode: wakelock mode
 *
 * This also release the target_if runtime pm lock.
 *
 * Return: Success/Failure
 */
QDF_STATUS target_if_wake_lock_timeout_release(struct wlan_objmgr_psoc *psoc,
					       enum wakelock_mode mode);

/**
 * target_if_vdev_start_link_handler() - check for SAP mode and DFS freq
 *						to handle link up/down
 * @vdev: pointer to vdev
 * @is_restart: flag to check if it is vdev restart
 *
 * Return: None
 */
void target_if_vdev_start_link_handler(struct wlan_objmgr_vdev *vdev,
				       bool is_restart);

/**
 * target_if_vdev_stop_link_handler() - check for SAP mode to handle link
 * @vdev: pointer to vdev
 *
 * Return: None
 */
void target_if_vdev_stop_link_handler(struct wlan_objmgr_vdev *vdev);

/**
 * target_if_prevent_pm_during_roam() - prevent runtime PM during roam
 * @psoc: pointer to psoc
 *
 * Return: None
 */
void
target_if_prevent_pm_during_roam(struct wlan_objmgr_psoc *psoc);

/**
 * target_if_allow_pm_after_roam() - allow runtime PM after roam
 * sync complete or roam abort/ho-failure
 * @psoc: pointer to psoc
 *
 * Return: None
 */
void
target_if_allow_pm_after_roam(struct wlan_objmgr_psoc *psoc);

/**
 * target_if_prevent_pm_during_auth_status() - hold a wakelock and prevent
 * runtime PM for the duration of the roam auth-status handshake with
 * userspace. Called when the roam auth-done notification is received from
 * firmware. The lock is held until the auth-status ack is sent to firmware,
 * the roam fails / is aborted, or the vdev is disconnected.
 * @psoc: pointer to psoc
 *
 * Return: None
 */
void
target_if_prevent_pm_during_auth_status(struct wlan_objmgr_psoc *psoc);

/**
 * target_if_allow_pm_after_auth_status() - release the roam auth-status
 * wakelock and allow runtime PM. Called when the auth-status ack is sent to
 * firmware, on roam abort / auth fail / ho-failure, or when the vdev is
 * disconnected while the handshake is still pending.
 * @psoc: pointer to psoc
 *
 * Return: None
 */
void
target_if_allow_pm_after_auth_status(struct wlan_objmgr_psoc *psoc);

#else
static inline void target_if_wake_lock_init(struct wlan_objmgr_psoc *psoc)
{
}

static inline void target_if_wake_lock_deinit(struct wlan_objmgr_psoc *psoc)
{
}

static inline QDF_STATUS target_if_wake_lock_timeout_acquire(
					struct wlan_objmgr_psoc *psoc,
					enum wakelock_mode mode)
{
	return QDF_STATUS_SUCCESS;
}

static inline QDF_STATUS target_if_wake_lock_timeout_release(
				struct wlan_objmgr_psoc *psoc,
				enum wakelock_mode mode)
{
	return QDF_STATUS_SUCCESS;
}

static inline void
target_if_vdev_start_link_handler(struct wlan_objmgr_vdev *vdev,
				  bool is_restart)
{
}

static inline void
target_if_vdev_stop_link_handler(struct wlan_objmgr_vdev *vdev)
{
}

static inline void
target_if_prevent_pm_during_roam(struct wlan_objmgr_psoc *psoc)
{
}

static inline void
target_if_allow_pm_after_roam(struct wlan_objmgr_psoc *psoc)
{
}

static inline void
target_if_prevent_pm_during_auth_status(struct wlan_objmgr_psoc *psoc)
{
}

static inline void
target_if_allow_pm_after_auth_status(struct wlan_objmgr_psoc *psoc)
{
}
#endif
#endif
