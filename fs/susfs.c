// SPDX-License-Identifier: GPL-2.0
/*
 * Minimal SUSFS subset, derived from SUSFS (susfs4ksu) by simonpunk.
 */
#include <linux/cred.h>
#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/mount.h>
#include <linux/mutex.h>
#include <linux/namei.h>
#include <linux/sched.h>
#include <linux/stat.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/uio.h>
#include <linux/vmalloc.h>
#include <linux/susfs.h>

#define SUSFS_MAX_SCRUB_SIZE	(2 * 1024 * 1024)
#define SUSFS_SCRUB_TOKEN	"lineage"
#define SUSFS_SCRUB_REPLACE	"sandbox"
#define SUSFS_SCRUB_TOKEN_LEN	7

struct susfs_mount_source {
	const char *target;
	const char *source;
	struct dentry *dentry;
};

static struct susfs_mount_source susfs_mount_sources[] = {
	{ "/system",		"/dev/block/dm-0", NULL },
	{ "/system_root",	"/dev/block/dm-0", NULL },
	{ "/vendor",		"/dev/block/dm-1", NULL },
	{ "/product",		"/dev/block/dm-2", NULL },
	{ "/system_ext",	"/dev/block/dm-3", NULL },
	{ "/odm",		"/dev/block/dm-4", NULL },
};

struct susfs_scrub_file {
	const char *path;
	struct inode *inode;
	char *data;
	size_t size;
	bool no_scrub;
};

static struct susfs_scrub_file susfs_scrub_files[] = {
	{ "/vendor/etc/selinux/vendor_sepolicy.cil", NULL, NULL, 0 },
	{ "/vendor/etc/selinux/vendor_file_contexts", NULL, NULL, 0 },
	{ "/system_ext/etc/selinux/system_ext_sepolicy.cil", NULL, NULL, 0 },
};

static struct inode *susfs_shell_tmp_inode;
static struct inode *susfs_stagefright_inode;

static DEFINE_MUTEX(susfs_resolve_lock);
static DEFINE_MUTEX(susfs_scrub_lock);
static bool susfs_resolved;

#ifdef CONFIG_KSU
extern bool ksu_uid_should_umount(uid_t uid);
#endif

bool susfs_uid_gated(void)
{
	uid_t uid = current_uid().val;

	if (likely(uid < 10000))
		return false;

	if (likely(test_thread_flag(SUSFS_TIF_UID_CHECKED)))
		return test_thread_flag(SUSFS_TIF_UID_HIDE);

#ifdef CONFIG_KSU
	if (ksu_uid_should_umount(uid))
		set_thread_flag(SUSFS_TIF_UID_HIDE);
#else
	set_thread_flag(SUSFS_TIF_UID_HIDE);
#endif
	set_thread_flag(SUSFS_TIF_UID_CHECKED);

	return test_thread_flag(SUSFS_TIF_UID_HIDE);
}

static struct inode *susfs_path_inode(const char *path)
{
	struct path p;
	struct inode *inode;

	if (kern_path(path, LOOKUP_FOLLOW, &p))
		return NULL;
	inode = igrab(d_backing_inode(p.dentry));
	path_put(&p);
	return inode;
}

static void susfs_resolve(void)
{
	int i;

	if (smp_load_acquire(&susfs_resolved))
		return;

	mutex_lock(&susfs_resolve_lock);
	if (READ_ONCE(susfs_resolved))
		goto out;

	for (i = 0; i < ARRAY_SIZE(susfs_mount_sources); i++) {
		struct susfs_mount_source *s = &susfs_mount_sources[i];
		struct path p;

		if (s->dentry || kern_path(s->target, LOOKUP_FOLLOW, &p))
			continue;
		s->dentry = dget(p.dentry);
		path_put(&p);
	}

	for (i = 0; i < ARRAY_SIZE(susfs_scrub_files); i++) {
		if (!susfs_scrub_files[i].inode)
			susfs_scrub_files[i].inode =
				susfs_path_inode(susfs_scrub_files[i].path);
	}

	if (!susfs_shell_tmp_inode)
		susfs_shell_tmp_inode = susfs_path_inode("/data/local/tmp");
	if (!susfs_stagefright_inode)
		susfs_stagefright_inode =
			susfs_path_inode("/system/lib64/libstagefright.so");

	smp_store_release(&susfs_resolved, true);
out:
	mutex_unlock(&susfs_resolve_lock);
}

const char *susfs_get_spoofed_mount_source(struct vfsmount *mnt,
					   const char *devname)
{
	int i;

	if (!devname || !susfs_uid_gated())
		return NULL;
	if (strstr(devname, "/dev/block/dm-") || strstr(devname, "/dev/mapper/"))
		return NULL;

	susfs_resolve();

	for (i = 0; i < ARRAY_SIZE(susfs_mount_sources); i++) {
		if (susfs_mount_sources[i].dentry == mnt->mnt_root)
			return susfs_mount_sources[i].source;
	}
	return NULL;
}

int susfs_lookup_mnt_id(struct susfs_mnt_id_map *map, int id)
{
	int i;

	for (i = 0; i < map->count; i++) {
		if (map->entries[i].old_id == id)
			return map->entries[i].new_id;
	}
	return id;
}

int susfs_spoof_mnt_id(struct susfs_mnt_id_map *map, int id)
{
	int new_id;

	if (!susfs_uid_gated())
		return id;

	new_id = susfs_lookup_mnt_id(map, id);
	if (new_id != id || map->count >= SUSFS_MAX_MNT_ID_MAP)
		return new_id;

	if (!map->count)
		map->base = id;

	map->entries[map->count].old_id = id;
	map->entries[map->count].new_id = map->base + map->count;

	return map->entries[map->count++].new_id;
}

void susfs_spoof_sus_kstat(const struct path *path, struct kstat *stat)
{
	if (!susfs_uid_gated())
		return;

	susfs_resolve();

	if (susfs_shell_tmp_inode &&
	    d_backing_inode(path->dentry) == susfs_shell_tmp_inode)
		stat->ino = SUSFS_SHELL_TMP_INO;
}

bool susfs_skip_hidden_vma(struct vm_area_struct *vma)
{
	if (!vma->vm_file || !susfs_uid_gated())
		return false;

	susfs_resolve();

	return susfs_stagefright_inode &&
	       file_inode(vma->vm_file) == susfs_stagefright_inode;
}

static struct susfs_scrub_file *susfs_scrub_match(struct inode *inode)
{
	int i;

	if (!inode)
		return NULL;

	for (i = 0; i < ARRAY_SIZE(susfs_scrub_files); i++) {
		if (susfs_scrub_files[i].inode == inode)
			return &susfs_scrub_files[i];
	}
	return NULL;
}

static bool susfs_scrub_text(char *buf, size_t size)
{
	size_t i;
	bool changed = false;

	for (i = 0; i + SUSFS_SCRUB_TOKEN_LEN <= size; i++) {
		if (!strncasecmp(buf + i, SUSFS_SCRUB_TOKEN,
				 SUSFS_SCRUB_TOKEN_LEN)) {
			memcpy(buf + i, SUSFS_SCRUB_REPLACE,
			       SUSFS_SCRUB_TOKEN_LEN);
			i += SUSFS_SCRUB_TOKEN_LEN - 1;
			changed = true;
		}
	}
	return changed;
}

static ssize_t susfs_kernel_read(struct file *file, char *buf, size_t count,
				 loff_t *pos)
{
	struct kvec kvec = { .iov_base = buf, .iov_len = count };
	struct iov_iter iter;
	struct kiocb kiocb;
	ssize_t ret;

	if (!file->f_op->read_iter)
		return -EINVAL;

	init_sync_kiocb(&kiocb, file);
	kiocb.ki_pos = *pos;
	iov_iter_kvec(&iter, READ | ITER_KVEC, &kvec, 1, count);
	ret = file->f_op->read_iter(&kiocb, &iter);
	if (ret == -EIOCBQUEUED)
		ret = -EIO;
	*pos = kiocb.ki_pos;
	return ret;
}

static void susfs_scrub_fill(struct susfs_scrub_file *sf, struct file *file)
{
	loff_t size = i_size_read(file_inode(file));
	loff_t pos = 0;
	char *data;
	size_t done = 0;

	if (size <= 0 || size > SUSFS_MAX_SCRUB_SIZE)
		return;

	data = vmalloc(size);
	if (!data)
		return;

	while (done < size) {
		ssize_t n = susfs_kernel_read(file, data + done, size - done,
					      &pos);

		if (n < 0) {
			vfree(data);
			return;
		}
		if (!n)
			break;
		done += n;
	}

	if (!susfs_scrub_text(data, done)) {
		vfree(data);
		WRITE_ONCE(sf->no_scrub, true);
		return;
	}

	sf->size = done;
	smp_store_release(&sf->data, data);
}

bool susfs_spoof_read(struct file *file, char __user *buf, size_t count,
		      loff_t *pos, ssize_t *ret)
{
	struct susfs_scrub_file *sf;
	char *data;
	size_t size, offset, n;

	if (!count || !susfs_uid_gated())
		return false;

	susfs_resolve();

	sf = susfs_scrub_match(file_inode(file));
	if (!sf || READ_ONCE(sf->no_scrub))
		return false;

	data = smp_load_acquire(&sf->data);
	if (!data) {
		mutex_lock(&susfs_scrub_lock);
		if (!sf->data)
			susfs_scrub_fill(sf, file);
		data = smp_load_acquire(&sf->data);
		mutex_unlock(&susfs_scrub_lock);
	}
	if (!data)
		return false;

	size = sf->size;
	offset = *pos;
	if (offset >= size) {
		*ret = 0;
		return true;
	}

	n = min(count, size - offset);
	if (copy_to_user(buf, data + offset, n)) {
		*ret = -EFAULT;
		return true;
	}

	*pos += n;
	*ret = n;
	return true;
}
