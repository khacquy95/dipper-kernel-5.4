// SPDX-License-Identifier: GPL-2.0
/*
 * 4.19 Xiaomi drm_register_client() API on top of the 5.4 drm_panel
 * notifier, so the beryllium touch/fingerprint drivers keep their
 * blank/unblank handling unchanged.
 */
#define pr_fmt(fmt) "xiaomi_drm_notifier: " fmt

#include <linux/err.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/workqueue.h>
#include <drm/drm_panel.h>
#include <drm/drm_notifier.h>

static BLOCKING_NOTIFIER_HEAD(drm_notifier_list);

int drm_register_client(struct notifier_block *nb)
{
	return blocking_notifier_chain_register(&drm_notifier_list, nb);
}
EXPORT_SYMBOL(drm_register_client);

int drm_unregister_client(struct notifier_block *nb)
{
	return blocking_notifier_chain_unregister(&drm_notifier_list, nb);
}
EXPORT_SYMBOL(drm_unregister_client);

int drm_notifier_call_chain(unsigned long val, void *v)
{
	return blocking_notifier_call_chain(&drm_notifier_list, val, v);
}
EXPORT_SYMBOL(drm_notifier_call_chain);

/*
 * 4.19 Xiaomi display hooks used by the touch drivers. Stock 5.4
 * techpack/display has neither; a display port that adds them overrides
 * these weak no-ops.
 * dsi_panel_doubleclick_enable: keep panel rails/reset up while a TDDI
 * double-tap gesture is armed (without it DT2W cannot wake the panel).
 * dsi_get_display_name: only used when DT sets
 * focaltech,check-display-name (not on beryllium).
 */
void __weak dsi_panel_doubleclick_enable(bool on)
{
}

const char * __weak dsi_get_display_name(void)
{
	return NULL;
}

static int panel_event(struct notifier_block *nb, unsigned long event,
		       void *data)
{
	struct drm_panel_notifier *evdata = data;
	struct drm_notify_data nd;
	int blank;

	if (!evdata || !evdata->data)
		return NOTIFY_DONE;

	switch (*(int *)evdata->data) {
	case DRM_PANEL_BLANK_UNBLANK:
		blank = DRM_BLANK_UNBLANK;
		break;
	case DRM_PANEL_BLANK_POWERDOWN:
		blank = DRM_BLANK_POWERDOWN;
		break;
	case DRM_PANEL_BLANK_LP:
		blank = DRM_BLANK_LP1;
		break;
	default: /* DRM_PANEL_BLANK_FPS_CHANGE */
		return NOTIFY_DONE;
	}
	nd.data = &blank;

	if (event == DRM_PANEL_EARLY_EVENT_BLANK)
		return drm_notifier_call_chain(DRM_EARLY_EVENT_BLANK, &nd);
	if (event == DRM_PANEL_EVENT_BLANK)
		return drm_notifier_call_chain(DRM_EVENT_BLANK, &nd);
	return NOTIFY_DONE;
}

static struct notifier_block panel_nb = { .notifier_call = panel_event };

static void find_panel(struct work_struct *work);
static DECLARE_DELAYED_WORK(find_work, find_panel);

/*
 * The DSI panel registers only when the display binds, usually after the
 * touch/fp drivers probed, and the beryllium DT touch nodes carry no
 * "panel" phandle, so take whichever DSI panel node got a drm_panel.
 * ponytail: polls every 500 ms for 60 s; switch to a panel-add hook if
 * the display port ever exports one.
 */
static void find_panel(struct work_struct *work)
{
	static int tries;
	struct device_node *np;
	struct drm_panel *panel;

	for_each_node_with_property(np, "qcom,mdss-dsi-panel-name") {
		panel = of_drm_find_panel(np);
		if (IS_ERR(panel))
			continue;
		if (drm_panel_notifier_register(panel, &panel_nb))
			pr_err("register on %pOFn failed\n", np);
		else
			pr_info("forwarding blank events of %pOFn\n", np);
		of_node_put(np);
		return;
	}

	if (++tries < 120)
		schedule_delayed_work(&find_work, msecs_to_jiffies(500));
	else
		pr_err("no DSI drm_panel found, blank events disabled\n");
}

static int __init xiaomi_drm_notifier_init(void)
{
	schedule_delayed_work(&find_work, 0);
	return 0;
}
late_initcall(xiaomi_drm_notifier_init);
