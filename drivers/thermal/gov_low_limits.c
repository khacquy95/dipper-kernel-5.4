// SPDX-License-Identifier: GPL-2.0-only
/*
 * low_limits_floor / low_limits_cap thermal governors, ported from the
 * Qualcomm beryllium 4.19 kernel.
 *
 * For "tracks-low" (cold mitigation) zones: mitigate while the sensor is
 * at or below the trip, release above trip + hysteresis. Their targets are
 * floors for low_limits_floor (thermal_cdev_update -> set_min_state) and
 * caps for low_limits_cap. Without these governors the sdm845 *-lowf zones
 * fell back to step_wise, read "40 C >= 5 C" as hot and capped the CPUs and
 * GPU at their cold-floor states forever (little 1.42, big 2.25 GHz).
 */
#include <linux/thermal.h>

#include "thermal_core.h"

static void low_limits_trip_update(struct thermal_zone_device *tz, int trip)
{
	int trip_temp, trip_hyst = 0;
	struct thermal_instance *instance;
	unsigned long old_target;
	bool throttle;

	tz->ops->get_trip_temp(tz, trip, &trip_temp);
	if (tz->ops->get_trip_hyst)
		tz->ops->get_trip_hyst(tz, trip, &trip_hyst);
	trip_hyst += trip_temp;

	mutex_lock(&tz->lock);
	list_for_each_entry(instance, &tz->thermal_instances, tz_node) {
		if (instance->trip != trip)
			continue;

		throttle = tz->temperature <= trip_temp ||
			   (instance->target != THERMAL_NO_TARGET &&
			    tz->temperature < trip_hyst);

		old_target = instance->target;
		instance->target = throttle ? instance->upper :
					      THERMAL_NO_TARGET;
		dev_dbg(&tz->device, "trip%d temp=%d hyst=%d throttle=%d\n",
			trip, trip_temp, trip_hyst, throttle);

		if (instance->initialized && old_target == instance->target)
			continue;

		if (old_target == THERMAL_NO_TARGET &&
		    instance->target != THERMAL_NO_TARGET)
			tz->passive++;
		else if (old_target != THERMAL_NO_TARGET &&
			 instance->target == THERMAL_NO_TARGET)
			tz->passive--;

		instance->initialized = true;
		mutex_lock(&instance->cdev->lock);
		instance->cdev->updated = false; /* cdev needs update */
		mutex_unlock(&instance->cdev->lock);
	}
	mutex_unlock(&tz->lock);
}

static int low_limits_throttle(struct thermal_zone_device *tz, int trip)
{
	struct thermal_instance *instance;

	low_limits_trip_update(tz, trip);

	mutex_lock(&tz->lock);
	list_for_each_entry(instance, &tz->thermal_instances, tz_node)
		thermal_cdev_update(instance->cdev);
	mutex_unlock(&tz->lock);

	return 0;
}

static struct thermal_governor thermal_gov_low_limits_floor = {
	.name			= "low_limits_floor",
	.throttle		= low_limits_throttle,
	.min_state_throttle	= true,
};
THERMAL_GOVERNOR_DECLARE(thermal_gov_low_limits_floor);

static struct thermal_governor thermal_gov_low_limits_cap = {
	.name			= "low_limits_cap",
	.throttle		= low_limits_throttle,
};
THERMAL_GOVERNOR_DECLARE(thermal_gov_low_limits_cap);
