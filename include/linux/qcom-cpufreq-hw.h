/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _LINUX_QCOM_CPUFREQ_HW_H
#define _LINUX_QCOM_CPUFREQ_HW_H
#include <linux/types.h>
static inline u64 qcom_cpufreq_get_cpu_cycle_counter(int cpu)
{
	return U64_MAX;
}
#endif
