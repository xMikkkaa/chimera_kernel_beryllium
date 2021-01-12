/* SPDX-License-Identifier: GPL-2.0-only */
/* cpufreq hooks used by WALT; shared direct-call registry in hooks/sched.h. */
#ifndef _TRACE_HOOKS_CPUFREQ_H
#define _TRACE_HOOKS_CPUFREQ_H

#include <trace/hooks/sched.h>

#define register_trace_android_vh_show_max_freq(cb, data) __walt_hook_noop(cb, data)

#endif /* _TRACE_HOOKS_CPUFREQ_H */
