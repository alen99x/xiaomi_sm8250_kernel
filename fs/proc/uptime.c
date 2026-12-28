// SPDX-License-Identifier: GPL-2.0
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/sched.h>
#include <linux/seq_file.h>
#include <linux/time.h>
#include <linux/kernel_stat.h>
#include <linux/uaccess.h>

static struct timespec64 uptime_offset = {0, 0};

static int uptime_proc_show(struct seq_file *m, void *v)
{
	struct timespec64 uptime;
	struct timespec64 idle;
	u64 nsec;
	u32 rem;
	int i;

	nsec = 0;
	for_each_possible_cpu(i)
		nsec += (__force u64) kcpustat_cpu(i).cpustat[CPUTIME_IDLE];

	ktime_get_boottime_ts64(&uptime);
	uptime = timespec64_add(uptime, uptime_offset);

	idle.tv_sec = div_u64_rem(nsec, NSEC_PER_SEC, &rem);
	idle.tv_nsec = rem;
	seq_printf(m, "%lu.%02lu %lu.%02lu\n",
			(unsigned long) uptime.tv_sec,
			(uptime.tv_nsec / (NSEC_PER_SEC / 100)),
			(unsigned long) idle.tv_sec,
			(idle.tv_nsec / (NSEC_PER_SEC / 100)));
	return 0;
}

static int uptime_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, uptime_proc_show, NULL);
}

static ssize_t uptime_proc_write(struct file *file, const char __user *buf,
				 size_t count, loff_t *ppos)
{
	char kbuf[32];
	long new_uptime;
	struct timespec64 current_uptime;

	if (count >= sizeof(kbuf))
		return -EINVAL;

	if (copy_from_user(kbuf, buf, count))
		return -EFAULT;

	kbuf[count] = '\0';

	if (kstrtol(kbuf, 10, &new_uptime) < 0)
		return -EINVAL;

	ktime_get_boottime_ts64(&current_uptime);
	uptime_offset.tv_sec = new_uptime - current_uptime.tv_sec;
	uptime_offset.tv_nsec = 0;

	return count;
}

static const struct proc_ops uptime_proc_ops = {
	.proc_open	= uptime_proc_open,
	.proc_read	= seq_read,
	.proc_write	= uptime_proc_write,
	.proc_lseek	= seq_lseek,
	.proc_release	= single_release,
};

static int __init proc_uptime_init(void)
{
	proc_create("uptime", 0644, NULL, &uptime_proc_ops);
	return 0;
}
fs_initcall(proc_uptime_init);
