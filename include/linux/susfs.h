// SPDX-License-Identifier: GPL-2.0
/*
 * Minimal SUSFS subset, derived from SUSFS (susfs4ksu) by simonpunk.
 */
#ifndef _LINUX_SUSFS_H
#define _LINUX_SUSFS_H

#include <linux/types.h>

#define SUSFS_MAX_LEN_PATHNAME		256
#define SUSFS_SHELL_TMP_INO		2056
#define SUSFS_MAX_MNT_ID_MAP		256

#define SUSFS_TIF_UID_CHECKED		36
#define SUSFS_TIF_UID_HIDE		37

struct file;
struct kstat;
struct path;
struct vfsmount;
struct vm_area_struct;

/* Per-open mapping that turns namespace mount IDs into a gap-free sequence. */
struct susfs_mnt_id_map {
	int base;
	int count;
	struct {
		int old_id;
		int new_id;
	} entries[SUSFS_MAX_MNT_ID_MAP];
};

bool susfs_uid_gated(void);
const char *susfs_get_spoofed_mount_source(struct vfsmount *mnt,
					   const char *devname);
void susfs_spoof_sus_kstat(const struct path *path, struct kstat *stat);
bool susfs_skip_hidden_vma(struct vm_area_struct *vma);
bool susfs_spoof_read(struct file *file, char __user *buf, size_t count,
		      loff_t *pos, ssize_t *ret);
int susfs_spoof_mnt_id(struct susfs_mnt_id_map *map, int id);
int susfs_lookup_mnt_id(struct susfs_mnt_id_map *map, int id);

#endif /* _LINUX_SUSFS_H */
