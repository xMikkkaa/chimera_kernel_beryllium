// SPDX-License-Identifier: GPL-2.0-only
/*
 * Storage for the direct-call WALT hook callbacks.  The call-site
 * wrappers and register macros live in include/trace/hooks/sched.h;
 * this file only provides the callback tables.
 */

#include <trace/hooks/sched.h>

bool walt_hooks_armed;

#define WALT_HOOK_DEF(name)						\
	walt_hook_##name##_t walt_hook_##name##_cb[WALT_HOOK_MAX];	\
	int walt_hook_##name##_nr;

WALT_HOOK_DEF(enqueue_task)
WALT_HOOK_DEF(dequeue_task)
WALT_HOOK_DEF(tick_entry)
WALT_HOOK_DEF(scheduler_tick)
WALT_HOOK_DEF(select_task_rq_fair)
WALT_HOOK_DEF(sched_newidle_balance)
WALT_HOOK_DEF(can_migrate_task)
WALT_HOOK_DEF(find_busiest_queue)
WALT_HOOK_DEF(sched_nohz_balancer_kick)
WALT_HOOK_DEF(find_lowest_rq)
WALT_HOOK_DEF(wake_up_new_task)
WALT_HOOK_DEF(new_task_stats)
WALT_HOOK_DEF(sched_fork)
WALT_HOOK_DEF(sched_fork_init)
WALT_HOOK_DEF(set_task_cpu)
WALT_HOOK_DEF(update_misfit_status)
WALT_HOOK_DEF(sched_cpu_starting)
WALT_HOOK_DEF(sched_cpu_dying)
WALT_HOOK_DEF(account_irq)
WALT_HOOK_DEF(flush_task)
WALT_HOOK_DEF(update_cpu_capacity)
WALT_HOOK_DEF(schedule)
WALT_HOOK_DEF(migrate_queued_task)
