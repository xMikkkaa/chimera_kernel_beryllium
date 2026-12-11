/* SPDX-License-Identifier: GPL-2.0-only */
/* binder hooks used by WALT; shared direct-call registry in hooks/sched.h. */
#ifndef _TRACE_HOOKS_BINDER_H
#define _TRACE_HOOKS_BINDER_H

#include <trace/hooks/sched.h>

#define register_trace_android_vh_binder_wakeup_ilocked(cb, data) __walt_hook_noop(cb, data)
#define register_trace_binder_transaction_received(cb, data) __walt_hook_noop(cb, data)

#endif /* _TRACE_HOOKS_BINDER_H */
