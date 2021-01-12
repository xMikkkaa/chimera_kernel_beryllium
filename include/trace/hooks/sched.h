/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Direct-call WALT hooks.  This tree has no CONFIG_ANDROID_VENDOR_HOOKS
 * framework, so the hooks WALT registers are backed by a tiny callback
 * table instead of tracepoints.  Handlers are only invoked once WALT
 * registered them (i.e. after walt_module_init has initialised the
 * per-rq/per-task vendor data), matching the 5.10 registration model.
 */
#ifndef _TRACE_HOOKS_SCHED_H
#define _TRACE_HOOKS_SCHED_H

#include <linux/types.h>
#include <linux/compiler.h>

struct rq;
struct rq_flags;
struct task_struct;
struct sched_group;
struct cpumask;

#define WALT_HOOK_MAX	4

extern bool walt_hooks_armed;

#ifdef CONFIG_SCHED_WALT

#define WALT_HOOK_DECL(name, ...)					\
	typedef void (*walt_hook_##name##_t)(void *, ##__VA_ARGS__);	\
	extern walt_hook_##name##_t walt_hook_##name##_cb[];		\
	extern int walt_hook_##name##_nr;				\
	static inline void walt_hook_##name##_add(walt_hook_##name##_t cb)\
	{								\
		int _i = READ_ONCE(walt_hook_##name##_nr);		\
		if (_i < WALT_HOOK_MAX) {				\
			walt_hook_##name##_cb[_i] = cb;			\
			WRITE_ONCE(walt_hook_##name##_nr, _i + 1);	\
		}							\
	}

WALT_HOOK_DECL(enqueue_task, struct rq *, struct task_struct *, int)
WALT_HOOK_DECL(dequeue_task, struct rq *, struct task_struct *, int)
WALT_HOOK_DECL(tick_entry, struct rq *)
WALT_HOOK_DECL(scheduler_tick, struct rq *)
WALT_HOOK_DECL(select_task_rq_fair, struct task_struct *, int, int, int, int *)
WALT_HOOK_DECL(sched_newidle_balance, struct rq *, struct rq_flags *, int *, int *)
WALT_HOOK_DECL(can_migrate_task, struct task_struct *, int, int *)
WALT_HOOK_DECL(find_busiest_queue, int, struct sched_group *, struct cpumask *, struct rq **, int *)
WALT_HOOK_DECL(sched_nohz_balancer_kick, struct rq *, unsigned int *, int *)
WALT_HOOK_DECL(find_lowest_rq, struct task_struct *, struct cpumask *, int, int *)
WALT_HOOK_DECL(wake_up_new_task, struct task_struct *)
WALT_HOOK_DECL(new_task_stats, struct task_struct *)
WALT_HOOK_DECL(sched_fork, struct task_struct *)
WALT_HOOK_DECL(sched_fork_init, struct task_struct *)
WALT_HOOK_DECL(set_task_cpu, struct task_struct *, unsigned int)
WALT_HOOK_DECL(update_misfit_status, struct task_struct *, struct rq *, bool *)
WALT_HOOK_DECL(sched_cpu_starting, int)
WALT_HOOK_DECL(sched_cpu_dying, int)
WALT_HOOK_DECL(account_irq, struct task_struct *, int, s64)
WALT_HOOK_DECL(flush_task, struct task_struct *)
WALT_HOOK_DECL(update_cpu_capacity, int, unsigned long *)
WALT_HOOK_DECL(schedule, struct task_struct *, struct task_struct *, struct rq *)
WALT_HOOK_DECL(migrate_queued_task, struct rq *, struct rq_flags *, struct task_struct *, int, int *)

#define register_trace_android_rvh_enqueue_task(cb, data) \
	do { (void)(data); walt_hook_enqueue_task_add(cb); } while (0)
#define register_trace_android_rvh_dequeue_task(cb, data) \
	do { (void)(data); walt_hook_dequeue_task_add(cb); } while (0)
#define register_trace_android_rvh_tick_entry(cb, data) \
	do { (void)(data); walt_hook_tick_entry_add(cb); } while (0)
#define register_trace_android_vh_scheduler_tick(cb, data) \
	do { (void)(data); walt_hook_scheduler_tick_add(cb); } while (0)
#define register_trace_android_rvh_select_task_rq_fair(cb, data) \
	do { (void)(data); walt_hook_select_task_rq_fair_add(cb); } while (0)
#define register_trace_android_rvh_sched_newidle_balance(cb, data) \
	do { (void)(data); walt_hook_sched_newidle_balance_add(cb); } while (0)
#define register_trace_android_rvh_can_migrate_task(cb, data) \
	do { (void)(data); walt_hook_can_migrate_task_add(cb); } while (0)
#define register_trace_android_rvh_find_busiest_queue(cb, data) \
	do { (void)(data); walt_hook_find_busiest_queue_add(cb); } while (0)
#define register_trace_android_rvh_sched_nohz_balancer_kick(cb, data) \
	do { (void)(data); walt_hook_sched_nohz_balancer_kick_add(cb); } while (0)
#define register_trace_android_rvh_find_lowest_rq(cb, data) \
	do { (void)(data); walt_hook_find_lowest_rq_add(cb); } while (0)
#define register_trace_android_rvh_wake_up_new_task(cb, data) \
	do { (void)(data); walt_hook_wake_up_new_task_add(cb); } while (0)
#define register_trace_android_rvh_new_task_stats(cb, data) \
	do { (void)(data); walt_hook_new_task_stats_add(cb); } while (0)
#define register_trace_android_rvh_sched_fork(cb, data) \
	do { (void)(data); walt_hook_sched_fork_add(cb); } while (0)
#define register_trace_android_rvh_sched_fork_init(cb, data) \
	do { (void)(data); walt_hook_sched_fork_init_add(cb); } while (0)
#define register_trace_android_rvh_set_task_cpu(cb, data) \
	do { (void)(data); walt_hook_set_task_cpu_add(cb); } while (0)
#define register_trace_android_rvh_update_misfit_status(cb, data) \
	do { (void)(data); walt_hook_update_misfit_status_add(cb); } while (0)
#define register_trace_android_rvh_sched_cpu_starting(cb, data) \
	do { (void)(data); walt_hook_sched_cpu_starting_add(cb); } while (0)
#define register_trace_android_rvh_sched_cpu_dying(cb, data) \
	do { (void)(data); walt_hook_sched_cpu_dying_add(cb); } while (0)
#define register_trace_android_rvh_account_irq(cb, data) \
	do { (void)(data); walt_hook_account_irq_add(cb); } while (0)
#define register_trace_android_rvh_flush_task(cb, data) \
	do { (void)(data); walt_hook_flush_task_add(cb); } while (0)
#define register_trace_android_rvh_update_cpu_capacity(cb, data) \
	do { (void)(data); walt_hook_update_cpu_capacity_add(cb); } while (0)
#define register_trace_android_rvh_schedule(cb, data) \
	do { (void)(data); walt_hook_schedule_add(cb); } while (0)
#define register_trace_android_rvh_migrate_queued_task(cb, data) \
	do { (void)(data); walt_hook_migrate_queued_task_add(cb); } while (0)

/* Hooks not wired to a call site yet: keep the registration harmless. */
#define __walt_hook_noop(cb, data) do { (void)(cb); (void)(data); } while (0)
#define register_trace_android_rvh_try_to_wake_up(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_try_to_wake_up_success(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_resume_cpus(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_cpu_cgroup_attach(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_update_cpus_allowed(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_ttwu_cond(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_sched_exec(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_build_perf_domains(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_place_entity(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_schedule_bug(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_vh_dump_throttled_rt_tasks(cb, data) __walt_hook_noop(cb, data)

/* ---- call sites ---- */

static inline void trace_android_rvh_enqueue_task(struct rq *rq,
		struct task_struct *p, int flags)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_enqueue_task_nr);
	for (i = 0; i < nr; i++)
		walt_hook_enqueue_task_cb[i](NULL, rq, p, flags);
}

static inline void trace_android_rvh_dequeue_task(struct rq *rq,
		struct task_struct *p, int flags)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_dequeue_task_nr);
	for (i = 0; i < nr; i++)
		walt_hook_dequeue_task_cb[i](NULL, rq, p, flags);
}

static inline void trace_android_rvh_tick_entry(struct rq *rq)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_tick_entry_nr);
	for (i = 0; i < nr; i++)
		walt_hook_tick_entry_cb[i](NULL, rq);
}

static inline void trace_android_vh_scheduler_tick(struct rq *rq)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_scheduler_tick_nr);
	for (i = 0; i < nr; i++)
		walt_hook_scheduler_tick_cb[i](NULL, rq);
}

static inline void trace_android_rvh_select_task_rq_fair(struct task_struct *p,
		int prev_cpu, int sd_flag, int wake_flags, int *target_cpu)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_select_task_rq_fair_nr);
	for (i = 0; i < nr; i++)
		walt_hook_select_task_rq_fair_cb[i](NULL, p, prev_cpu,
						    sd_flag, wake_flags,
						    target_cpu);
}

static inline void trace_android_rvh_sched_newidle_balance(struct rq *rq,
		struct rq_flags *rf, int *pulled_task, int *done)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_sched_newidle_balance_nr);
	for (i = 0; i < nr; i++)
		walt_hook_sched_newidle_balance_cb[i](NULL, rq, rf,
						      pulled_task, done);
}

static inline void trace_android_rvh_can_migrate_task(struct task_struct *p,
		int dst_cpu, int *can_migrate)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_can_migrate_task_nr);
	for (i = 0; i < nr; i++)
		walt_hook_can_migrate_task_cb[i](NULL, p, dst_cpu, can_migrate);
}

static inline void trace_android_rvh_find_busiest_queue(int dst_cpu,
		struct sched_group *group, struct cpumask *cpus,
		struct rq **busiest, int *done)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_find_busiest_queue_nr);
	for (i = 0; i < nr; i++)
		walt_hook_find_busiest_queue_cb[i](NULL, dst_cpu, group, cpus,
						   busiest, done);
}

static inline void trace_android_rvh_sched_nohz_balancer_kick(struct rq *rq,
		unsigned int *flags, int *done)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_sched_nohz_balancer_kick_nr);
	for (i = 0; i < nr; i++)
		walt_hook_sched_nohz_balancer_kick_cb[i](NULL, rq, flags, done);
}

static inline void trace_android_rvh_find_lowest_rq(struct task_struct *p,
		struct cpumask *lowest_mask, int ret, int *cpu)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_find_lowest_rq_nr);
	for (i = 0; i < nr; i++)
		walt_hook_find_lowest_rq_cb[i](NULL, p, lowest_mask, ret, cpu);
}

static inline void trace_android_rvh_wake_up_new_task(struct task_struct *p)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_wake_up_new_task_nr);
	for (i = 0; i < nr; i++)
		walt_hook_wake_up_new_task_cb[i](NULL, p);
}

static inline void trace_android_rvh_new_task_stats(struct task_struct *p)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_new_task_stats_nr);
	for (i = 0; i < nr; i++)
		walt_hook_new_task_stats_cb[i](NULL, p);
}

static inline void trace_android_rvh_sched_fork(struct task_struct *p)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_sched_fork_nr);
	for (i = 0; i < nr; i++)
		walt_hook_sched_fork_cb[i](NULL, p);
}

static inline void trace_android_rvh_sched_fork_init(struct task_struct *p)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_sched_fork_init_nr);
	for (i = 0; i < nr; i++)
		walt_hook_sched_fork_init_cb[i](NULL, p);
}

static inline void trace_android_rvh_set_task_cpu(struct task_struct *p,
		unsigned int new_cpu)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_set_task_cpu_nr);
	for (i = 0; i < nr; i++)
		walt_hook_set_task_cpu_cb[i](NULL, p, new_cpu);
}

static inline void trace_android_rvh_update_misfit_status(struct task_struct *p,
		struct rq *rq, bool *need_update)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_update_misfit_status_nr);
	for (i = 0; i < nr; i++)
		walt_hook_update_misfit_status_cb[i](NULL, p, rq, need_update);
}

static inline void trace_android_rvh_sched_cpu_starting(int cpu)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_sched_cpu_starting_nr);
	for (i = 0; i < nr; i++)
		walt_hook_sched_cpu_starting_cb[i](NULL, cpu);
}

static inline void trace_android_rvh_sched_cpu_dying(int cpu)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_sched_cpu_dying_nr);
	for (i = 0; i < nr; i++)
		walt_hook_sched_cpu_dying_cb[i](NULL, cpu);
}

static inline void trace_android_rvh_account_irq(struct task_struct *curr,
		int cpu, s64 delta)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_account_irq_nr);
	for (i = 0; i < nr; i++)
		walt_hook_account_irq_cb[i](NULL, curr, cpu, delta);
}

static inline void trace_android_rvh_flush_task(struct task_struct *p)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_flush_task_nr);
	for (i = 0; i < nr; i++)
		walt_hook_flush_task_cb[i](NULL, p);
}

static inline void trace_android_rvh_update_cpu_capacity(int cpu,
		unsigned long *capacity)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_update_cpu_capacity_nr);
	for (i = 0; i < nr; i++)
		walt_hook_update_cpu_capacity_cb[i](NULL, cpu, capacity);
}

static inline void trace_android_rvh_schedule(struct task_struct *prev,
		struct task_struct *next, struct rq *rq)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_schedule_nr);
	for (i = 0; i < nr; i++)
		walt_hook_schedule_cb[i](NULL, prev, next, rq);
}

static inline void trace_android_rvh_migrate_queued_task(struct rq *rq,
		struct rq_flags *rf, struct task_struct *p, int new_cpu,
		int *detached)
{
	int i, nr;

	if (unlikely(!READ_ONCE(walt_hooks_armed)))
		return;
	nr = READ_ONCE(walt_hook_migrate_queued_task_nr);
	for (i = 0; i < nr; i++)
		walt_hook_migrate_queued_task_cb[i](NULL, rq, rf, p, new_cpu,
						    detached);
}

#else /* !CONFIG_SCHED_WALT */

#define __walt_hook_noop(cb, data) do { (void)(cb); (void)(data); } while (0)

#define register_trace_android_rvh_enqueue_task(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_dequeue_task(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_tick_entry(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_vh_scheduler_tick(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_select_task_rq_fair(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_sched_newidle_balance(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_can_migrate_task(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_find_busiest_queue(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_sched_nohz_balancer_kick(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_find_lowest_rq(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_wake_up_new_task(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_new_task_stats(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_sched_fork(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_sched_fork_init(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_set_task_cpu(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_update_misfit_status(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_sched_cpu_starting(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_sched_cpu_dying(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_account_irq(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_flush_task(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_update_cpu_capacity(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_schedule(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_migrate_queued_task(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_try_to_wake_up(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_try_to_wake_up_success(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_resume_cpus(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_cpu_cgroup_attach(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_update_cpus_allowed(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_ttwu_cond(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_sched_exec(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_build_perf_domains(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_place_entity(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_rvh_schedule_bug(cb, data) __walt_hook_noop(cb, data)
#define register_trace_android_vh_dump_throttled_rt_tasks(cb, data) __walt_hook_noop(cb, data)

static inline void trace_android_rvh_enqueue_task(struct rq *rq, struct task_struct *p, int flags) { }
static inline void trace_android_rvh_dequeue_task(struct rq *rq, struct task_struct *p, int flags) { }
static inline void trace_android_rvh_tick_entry(struct rq *rq) { }
static inline void trace_android_vh_scheduler_tick(struct rq *rq) { }
static inline void trace_android_rvh_select_task_rq_fair(struct task_struct *p, int prev_cpu, int sd_flag, int wake_flags, int *target_cpu) { }
static inline void trace_android_rvh_sched_newidle_balance(struct rq *rq, struct rq_flags *rf, int *pulled_task, int *done) { }
static inline void trace_android_rvh_can_migrate_task(struct task_struct *p, int dst_cpu, int *can_migrate) { }
static inline void trace_android_rvh_find_busiest_queue(int dst_cpu, struct sched_group *group, struct cpumask *cpus, struct rq **busiest, int *done) { }
static inline void trace_android_rvh_sched_nohz_balancer_kick(struct rq *rq, unsigned int *flags, int *done) { }
static inline void trace_android_rvh_find_lowest_rq(struct task_struct *p, struct cpumask *lowest_mask, int ret, int *cpu) { }
static inline void trace_android_rvh_wake_up_new_task(struct task_struct *p) { }
static inline void trace_android_rvh_new_task_stats(struct task_struct *p) { }
static inline void trace_android_rvh_sched_fork(struct task_struct *p) { }
static inline void trace_android_rvh_sched_fork_init(struct task_struct *p) { }
static inline void trace_android_rvh_set_task_cpu(struct task_struct *p, unsigned int new_cpu) { }
static inline void trace_android_rvh_update_misfit_status(struct task_struct *p, struct rq *rq, bool *need_update) { }
static inline void trace_android_rvh_sched_cpu_starting(int cpu) { }
static inline void trace_android_rvh_sched_cpu_dying(int cpu) { }
static inline void trace_android_rvh_account_irq(struct task_struct *curr, int cpu, s64 delta) { }
static inline void trace_android_rvh_flush_task(struct task_struct *p) { }
static inline void trace_android_rvh_update_cpu_capacity(int cpu, unsigned long *capacity) { }
static inline void trace_android_rvh_schedule(struct task_struct *prev, struct task_struct *next, struct rq *rq) { }
static inline void trace_android_rvh_migrate_queued_task(struct rq *rq, struct rq_flags *rf, struct task_struct *p, int new_cpu, int *detached) { }

#endif /* CONFIG_SCHED_WALT */

#endif /* _TRACE_HOOKS_SCHED_H */
