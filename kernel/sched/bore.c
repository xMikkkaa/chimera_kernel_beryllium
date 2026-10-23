// SPDX-License-Identifier: GPL-2.0
/*
 * Burst-Oriented Response Enhancer (BORE) CPU Scheduler
 * Copyright (C) 2021-2025 Masahito Suzuki <firelzrd@gmail.com>
 */
#include <linux/math64.h>
#include <linux/rculist.h>
#include <linux/sysctl.h>
#include <linux/sched/bore.h>
#include "sched.h"

#ifdef CONFIG_SCHED_BORE
int __read_mostly sched_bore                   = 1;
int __read_mostly sched_burst_inherit_type     = 2;
int __read_mostly sched_burst_protect_slice_lv = 1;
int __read_mostly sched_burst_smoothness       = 1;
int __read_mostly sched_burst_penalty_offset   = 24;
int __read_mostly sched_burst_penalty_scale    = 1536;
uint __read_mostly sched_burst_cache_lifetime  = 75000000;
int __read_mostly sched_credit_cap_us          = 16000;

#define MAX_BURST_PENALTY ((40U << 8) - 1)
#define BURST_CACHE_SAMPLE_LIMIT 63
#define BURST_CACHE_SCAN_LIMIT (BURST_CACHE_SAMPLE_LIMIT * 2)

#define BORE_BC_PENALTY_MASK 0xffffULL
#define BORE_BC_TIMESTAMP_MASK ((1ULL << 48) - 1)

static u32 bore_reciprocal_lut[BURST_CACHE_SAMPLE_LIMIT + 1];

static inline u16 bore_bc_penalty(struct bore_bc *bc)
{
	return READ_ONCE(bc->value) & BORE_BC_PENALTY_MASK;
}

static inline void bore_bc_store(struct bore_bc *bc, u16 penalty, u64 now)
{
	u64 timestamp = (now >> BORE_BC_TIMESTAMP_SHIFT) & BORE_BC_TIMESTAMP_MASK;

	WRITE_ONCE(bc->value,
		   timestamp << BORE_BC_TIMESTAMP_SHIFT | penalty);
}

static inline u32 log2p1_u64_u32fp(u64 v, u8 fp)
{
	int clz, exponent;
	u32 mantissa;

	if (unlikely(!v))
		return 0;

	clz = __builtin_clzll(v);
	exponent = 64 - clz;
	mantissa = (u32)((v << clz) << 1 >> (64 - fp));

	return exponent << fp | mantissa;
}

static inline u32 calc_burst_penalty(u64 burst_time)
{
	u32 greed = log2p1_u64_u32fp(burst_time, 8);
	u32 tolerance = sched_burst_penalty_offset << 8;
	s32 diff = (s32)(greed - tolerance);
	u32 penalty = diff & ~(diff >> 31);
	u32 scaled_penalty = penalty * sched_burst_penalty_scale >> 10;
	s32 overflow = scaled_penalty - MAX_BURST_PENALTY;

	return scaled_penalty - (overflow & ~(overflow >> 31));
}

static inline u32 binary_smooth(u32 new, u32 old)
{
	u32 is_growing = (new > old);
	u32 increment = (new - old) * is_growing;
	u32 shift = sched_burst_smoothness;
	u32 smoothed = old + ((increment + (1U << shift) - 1) >> shift);

	return (new & ~(-is_growing)) | (smoothed & (-is_growing));
}

static void reweight_task_by_prio(struct task_struct *p, int prio)
{
	struct sched_entity *se = &p->se;
	unsigned long weight;

	if (idle_policy(p->policy))
		return;

	weight = scale_load(sched_prio_to_weight[prio]);

	if (se->on_rq) {
		p->bore.stop_update = true;
		reweight_entity(se->cfs_rq, se, weight);
		p->bore.stop_update = false;
	} else {
		se->load.weight = weight;
	}
	se->load.inv_weight = sched_prio_to_wmult[prio];
}

u8 effective_prio_bore(struct task_struct *p)
{
	int prio = p->static_prio - MAX_RT_PRIO;

	if (likely(sched_bore))
		prio += bore_score(p);

	if (prio < 0)
		prio = 0;
	if (prio > 39)
		prio = 39;

	return (u8)prio;
}

static void update_penalty(struct task_struct *p)
{
	struct bore_ctx *ctx = &p->bore;
	u8 prev_prio = effective_prio_bore(p);
	u16 max_val;

	max_val = max(ctx->curr_penalty, ctx->prev_penalty);
	if (unlikely(p->flags & PF_KTHREAD))
		max_val = 0;
	ctx->penalty = max_val;

	if (effective_prio_bore(p) != prev_prio)
		reweight_task_by_prio(p, effective_prio_bore(p));
}

void update_curr_bore(struct task_struct *p, u64 delta_exec)
{
	struct bore_ctx *ctx = &p->bore;
	u32 curr_penalty;

	if (!sched_bore || ctx->stop_update)
		return;

	ctx->burst_time += delta_exec;
	curr_penalty = ctx->curr_penalty = calc_burst_penalty(ctx->burst_time);

	if (curr_penalty <= ctx->prev_penalty)
		return;
	update_penalty(p);
}

void restart_burst_bore(struct task_struct *p)
{
	struct bore_ctx *ctx = &p->bore;

	ctx->prev_penalty = binary_smooth(ctx->curr_penalty, ctx->prev_penalty);
	ctx->curr_penalty = 0;
	ctx->burst_time = 0;
	update_penalty(p);
}

void bore_note_sleep(struct task_struct *p, u64 now)
{
	p->bore.credit_sleep = now;
}

u64 bore_credit_ns(struct task_struct *p)
{
	u64 cap = (u64)sched_credit_cap_us * 1000ULL;
	u64 slept, credit = 0;

	if (!p->bore.credit_sleep)
		return 0;

	slept = rq_clock(task_rq(p)) - p->bore.credit_sleep;
	if ((s64)slept > 0) {
		p->bore.credit_sleep = 0;
		credit = slept < cap ? slept : cap;
	}

	return credit;
}

static inline bool task_is_bore_eligible(struct task_struct *p)
{
	return p && p->sched_class == &fair_sched_class && !p->exit_state;
}

#ifndef for_each_child_task
#define for_each_child_task(p, t) \
	list_for_each_entry_rcu(t, &(p)->children, sibling)
#endif

static inline u32 count_children_upto2(struct task_struct *p)
{
	struct list_head *head = &p->children;
	struct list_head *first = READ_ONCE(head->next);
	struct list_head *second = READ_ONCE(first->next);

	return (first != head) + (second != head);
}

static inline bool burst_cache_expired(struct bore_bc *bc, u64 now)
{
	u64 timestamp;

	timestamp = READ_ONCE(bc->value) >> BORE_BC_TIMESTAMP_SHIFT;
	timestamp <<= BORE_BC_TIMESTAMP_SHIFT;

	return now - timestamp > (u64)sched_burst_cache_lifetime;
}

static void update_burst_cache(struct bore_bc *bc, struct task_struct *p,
			       u32 count, u32 total, u64 now)
{
	u32 average = (count == 1) ? total :
		(u32)(((u64)total * bore_reciprocal_lut[count]) >> 32);
	u16 penalty = max_t(u32, average, p->bore.penalty);

	bore_bc_store(bc, penalty, now);
}

static u32 inherit_from_parent(struct task_struct *parent,
			       u64 clone_flags, u64 now)
{
	struct bore_bc *bc;
	struct task_struct *child;
	u32 count = 0, total = 0, scan_count = 0;

	if (clone_flags & CLONE_PARENT)
		parent = rcu_dereference(parent->real_parent);

	bc = &parent->bore.subtree;

	if (burst_cache_expired(bc, now)) {
		for_each_child_task(parent, child) {
			if (count >= BURST_CACHE_SAMPLE_LIMIT) break;
			if (scan_count++ >= BURST_CACHE_SCAN_LIMIT) break;

			if (!task_is_bore_eligible(child)) continue;
			count++;
			total += child->bore.penalty;
		}

		update_burst_cache(bc, parent, count, total, now);
	}

	return bore_bc_penalty(bc);
}

static u32 inherit_from_ancestor_hub(struct task_struct *parent,
				     u64 clone_flags, u64 now)
{
	struct bore_bc *bc;
	struct task_struct *ancestor = parent;
	struct task_struct *next, *direct_child, *descendant, *next_descendant;
	u32 sole_child_count = 0;
	u32 count = 0, total = 0, scan_count = 0;

	if (clone_flags & CLONE_PARENT) {
		ancestor = rcu_dereference(ancestor->real_parent);
		sole_child_count = 1;
	}

	for (next = rcu_dereference(ancestor->real_parent);
	     next != ancestor &&
	     count_children_upto2(ancestor) <= sole_child_count;
	     ancestor = next, sole_child_count = 1)
		next = rcu_dereference(next->real_parent);

	bc = &ancestor->bore.subtree;

	if (burst_cache_expired(bc, now)) {
		for_each_child_task(ancestor, direct_child) {
			if (count >= BURST_CACHE_SAMPLE_LIMIT) break;
			if (scan_count++ >= BURST_CACHE_SCAN_LIMIT) break;

			descendant = direct_child;
			while (count_children_upto2(descendant) == 1) {
				next_descendant = list_first_or_null_rcu(
					&descendant->children,
					struct task_struct, sibling);
				if (!next_descendant) break;
				descendant = next_descendant;
			}

			if (!task_is_bore_eligible(descendant)) continue;
			count++;
			total += descendant->bore.penalty;
		}

		update_burst_cache(bc, ancestor, count, total, now);
	}

	return bore_bc_penalty(bc);
}

static u32 inherit_from_thread_group(struct task_struct *p, u64 now)
{
	struct bore_bc *bc;
	struct task_struct *leader = p->group_leader;
	struct task_struct *sibling;
	u32 count = 0, total = 0, scan_count = 0;

	bc = &leader->bore.group;

	if (burst_cache_expired(bc, now)) {
		for_each_thread(leader, sibling) {
			if (count >= BURST_CACHE_SAMPLE_LIMIT) break;
			if (scan_count++ >= BURST_CACHE_SCAN_LIMIT) break;

			if (!task_is_bore_eligible(sibling)) continue;
			count++;
			total += sibling->bore.penalty;
		}

		update_burst_cache(bc, leader, count, total, now);
	}

	return bore_bc_penalty(bc);
}

void task_fork_bore(struct task_struct *p, struct task_struct *parent,
		    u64 clone_flags, u64 now)
{
	struct bore_ctx *ctx = &p->bore;
	u32 inherited_penalty = 0;

	if (!task_is_bore_eligible(p))
		return;

	memset(ctx, 0, sizeof(struct bore_ctx));
	if (!sched_bore)
		return;

	rcu_read_lock();
	if (clone_flags & CLONE_THREAD)
		inherited_penalty = inherit_from_thread_group(p, now);
	else if (sched_burst_inherit_type > 0)
		inherited_penalty = sched_burst_inherit_type > 1 ?
			inherit_from_ancestor_hub(parent, clone_flags, now) :
			inherit_from_parent(parent, clone_flags, now);

	if (ctx->prev_penalty < inherited_penalty)
		ctx->prev_penalty = inherited_penalty;
	update_penalty(p);
	rcu_read_unlock();
}

void reset_task_bore(struct task_struct *p)
{
	memset(&p->bore, 0, sizeof(struct bore_ctx));

	if (sched_bore)
		reweight_task_by_prio(p, p->static_prio - MAX_RT_PRIO);
}

static void readjust_all_task_weights(void)
{
	struct task_struct *task;
	struct rq *rq;
	struct rq_flags rf;

	write_lock_irq(&tasklist_lock);
	for_each_process(task) {
		if (!task_is_bore_eligible(task))
			continue;
		rq = task_rq_lock(task, &rf);
		update_rq_clock(rq);
		reweight_task_by_prio(task, effective_prio_bore(task));
		task_rq_unlock(rq, task, &rf);
	}
	write_unlock_irq(&tasklist_lock);
}

int sched_bore_update_handler(struct ctl_table *table, int write,
		void __user *buffer, size_t *lenp, loff_t *ppos)
{
	int ret = proc_dointvec_minmax(table, write, buffer, lenp, ppos);

	if (ret || !write)
		return ret;

	readjust_all_task_weights();

	return 0;
}

void __init sched_init_bore(void)
{
	int i;

	printk(KERN_INFO "%s %s by %s\n",
		SCHED_BORE_PROGNAME, SCHED_BORE_VERSION, SCHED_BORE_AUTHOR);

	for (i = 1; i <= BURST_CACHE_SAMPLE_LIMIT; i++)
		bore_reciprocal_lut[i] = (u32)div64_u64(0xffffffffULL + i, i);

	reset_task_bore(&init_task);
}
#endif /* CONFIG_SCHED_BORE */
