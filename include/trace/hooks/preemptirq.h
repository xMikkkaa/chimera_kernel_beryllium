/* SPDX-License-Identifier: GPL-2.0-only */
/* preemptirq hooks used by WALT debug; no call site in this tree. */
#ifndef _TRACE_HOOKS_PREEMPTIRQ_H
#define _TRACE_HOOKS_PREEMPTIRQ_H

#include <trace/hooks/sched.h>

#define register_trace_android_rvh_irqs_disable(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_irqs_enable(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_preempt_disable(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_preempt_enable(cb, data) __walt_hook_noop(cb, data)

#endif /* _TRACE_HOOKS_PREEMPTIRQ_H */
