/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _DRM_NOTIFIER_H_
#define _DRM_NOTIFIER_H_

/*
 * Xiaomi 4.19 style display blank notifier for touch/fingerprint drivers.
 * On 5.4 it is provided by drivers/input/xiaomi_drm_notifier.c, which
 * forwards the drm_panel notifier events (sde_kms) to this chain.
 */
#include <linux/notifier.h>

#define	DRM_EARLY_EVENT_BLANK	0x01
#define	DRM_EVENT_BLANK		0x02
#define	DRM_R_EARLY_EVENT_BLANK 0x03

enum {
	DRM_BLANK_UNBLANK = 0,
	DRM_BLANK_LP1,
	DRM_BLANK_LP2,
	DRM_BLANK_STANDBY,
	DRM_BLANK_SUSPEND,
	DRM_BLANK_POWERDOWN,
};

struct drm_notify_data {
	void *data;
};

extern int drm_register_client(struct notifier_block *nb);
extern int drm_unregister_client(struct notifier_block *nb);
extern int drm_notifier_call_chain(unsigned long val, void *v);
#endif
