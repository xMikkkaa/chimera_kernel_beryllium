// SPDX-License-Identifier: GPL-2.0
/*
 * Extreme thermal variant: pin the thermal sysfs surface to a cold reading.
 */

#include <linux/thermal.h>

#include "thermal_core.h"

bool thermal_dummy_temp(int *temp)
{
	*temp = 25000;
	return true;
}

bool thermal_dummy_blocked(void)
{
	return true;
}
