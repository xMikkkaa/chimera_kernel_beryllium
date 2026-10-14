/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _SDM845_COMPAT_H
#define _SDM845_COMPAT_H

#include <linux/sched.h>

/* 4.9 predates PF_MEMALLOC_NOFS (split from NOIO in 4.10);
 * NOIO covers both here.
 */
#ifndef PF_MEMALLOC_NOFS
#define PF_MEMALLOC_NOFS PF_MEMALLOC_NOIO
#endif

#endif /* _SDM845_COMPAT_H */
