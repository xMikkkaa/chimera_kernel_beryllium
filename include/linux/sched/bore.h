/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _LINUX_SCHED_BORE_H
#define _LINUX_SCHED_BORE_H

#include <linux/sched.h>

#define SCHED_BORE_AUTHOR   "Masahito Suzuki"
#define SCHED_BORE_PROGNAME "BORE CPU Scheduler modification"
#define SCHED_BORE_VERSION  "7.0.0"

struct cfs_rq;
struct ctl_table;

#ifdef CONFIG_SCHED_BORE
extern int __read_mostly sched_bore;
extern int __read_mostly sched_burst_inherit_type;
extern int __read_mostly sched_burst_protect_slice_lv;
extern int __read_mostly sched_burst_smoothness;
extern int __read_mostly sched_burst_penalty_offset;
extern int __read_mostly sched_burst_penalty_scale;
extern uint __read_mostly sched_burst_cache_lifetime;
extern int __read_mostly sched_credit_cap_us;

static inline u8 bore_score(struct task_struct *p)
{
	return p->bore.penalty >> 8;
}

static inline unsigned long bore_util(struct task_struct *p)
{
	if (!sched_bore)
		return 0;
	return (unsigned long)bore_score(p) * 1024 / 40;
}

extern void bore_note_sleep(struct task_struct *p, u64 now);
extern u64 bore_credit_ns(struct task_struct *p);
extern u8 effective_prio_bore(struct task_struct *p);
extern void update_curr_bore(struct task_struct *p, u64 delta_exec);
extern void restart_burst_bore(struct task_struct *p);
extern void task_fork_bore(struct task_struct *p, struct task_struct *parent,
			   u64 clone_flags, u64 now);
extern void reset_task_bore(struct task_struct *p);
extern void sched_init_bore(void);

extern int sched_bore_update_handler(struct ctl_table *table, int write,
	void __user *buffer, size_t *lenp, loff_t *ppos);

extern void reweight_entity(
	struct cfs_rq *cfs_rq, struct sched_entity *se, unsigned long weight);
#endif /* CONFIG_SCHED_BORE */
#endif /* _LINUX_SCHED_BORE_H */
