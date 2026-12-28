// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright 2019-2022 Google LLC
 */

#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/module.h>
#include <linux/kref.h>
#include <linux/mutex.h>
#include <linux/rtc.h>
#include <linux/sched/clock.h>
#include <linux/seq_file.h>
#include <linux/suspend.h>
#include <linux/slab.h>
#include <linux/syscore_ops.h>
#include <linux/vmalloc.h>
#include <linux/miscdevice.h>
#include "logbuffer.h"

#include <uapi/linux/time.h>

#define LOGBUFFER_ENTRY_SHIFT_MAX	20
#define LOGBUFFER_ENTRY_SHIFT_MIN	3
#define LOGBUFFER_ENTRY_SHIFT_DEFAULT	10
#define LOGBUFFER_ENTRY_SIZE		256
#define LOGBUFFER_ID_LENGTH		50

struct logbuffer {
	uint logbuffer_head;
	uint logbuffer_tail;
	u64 write_seq;
	spinlock_t logbuffer_lock;	/* protect from multiple _log() */
	u8 *buffer;
	char id[LOGBUFFER_ID_LENGTH];

	struct kref ref;
	struct miscdevice misc;
	char name[50];
	uint suspend_count;
};

/* Driver suspended count. */
static uint driver_suspended_count;
/* Log index for logbuffer_logk */
static atomic_t log_index = ATOMIC_INIT(0);
/* Number of logbuffer entries */
static uint buffer_entries;
static uint buffer_entry_mask;
static uint buffer_entry_shift = LOGBUFFER_ENTRY_SHIFT_DEFAULT;

module_param_named(buffer_entry_shift, buffer_entry_shift, uint, 0400);
MODULE_PARM_DESC(buffer_entry_shift, "number of logbuffer buffer entries as a power of 2");

static void __logbuffer_log_utc(struct logbuffer *instance)
{
	u64 ts_nsec = local_clock();
	unsigned long rem_nsec = do_div(ts_nsec, 1000000000);
	struct timespec64 ts;
	struct rtc_time tm;
	char *slot = (char *)instance->buffer +
		     (instance->logbuffer_head * LOGBUFFER_ENTRY_SIZE);

	ktime_get_real_ts64(&ts);
	rtc_time64_to_tm(ts.tv_sec, &tm);
	scnprintf(slot, LOGBUFFER_ENTRY_SIZE,
		  "[%5lu.%06lu] %d-%02d-%02d %02d:%02d:%02d.%09lu UTC",
		  (unsigned long)ts_nsec, rem_nsec / 1000,
		  tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
		  tm.tm_hour, tm.tm_min, tm.tm_sec, ts.tv_nsec);

	instance->logbuffer_head = (instance->logbuffer_head + 1) & buffer_entry_mask;
	if (instance->logbuffer_head == instance->logbuffer_tail)
		instance->logbuffer_tail = (instance->logbuffer_tail + 1) & buffer_entry_mask;
	instance->write_seq++;
}

void logbuffer_vlog(struct logbuffer *instance, const char *fmt,
		    va_list args)
{
	unsigned long flags;
	char *slot;
	int len;
	u64 ts_nsec;
	unsigned long rem_nsec;

	if (!instance)
		return;

	spin_lock_irqsave(&instance->logbuffer_lock, flags);

	/* Print UTC at the start of the buffer */
	if (instance->logbuffer_head == instance->logbuffer_tail ||
	    instance->logbuffer_head == buffer_entries - 1) {
		__logbuffer_log_utc(instance);
	/* Print UTC when logging after suspend */
	} else if (driver_suspended_count != instance->suspend_count) {
		__logbuffer_log_utc(instance);
		instance->suspend_count = driver_suspended_count;
	}

	/*
	 * Empty log msgs are passed from TCPM to log RTC. The RTC is printed
	 * if thats the first message printed after resume.
	 */
	if (!fmt)
		goto abort;

	slot = (char *)instance->buffer +
	       (instance->logbuffer_head * LOGBUFFER_ENTRY_SIZE);
	ts_nsec = local_clock();
	rem_nsec = do_div(ts_nsec, 1000000000);
	len = scnprintf(slot, LOGBUFFER_ENTRY_SIZE, "[%5lu.%06lu] ",
			(unsigned long)ts_nsec, rem_nsec / 1000);
	if (len < LOGBUFFER_ENTRY_SIZE)
		vscnprintf(slot + len, LOGBUFFER_ENTRY_SIZE - len, fmt, args);

	instance->logbuffer_head = (instance->logbuffer_head + 1) & buffer_entry_mask;
	if (instance->logbuffer_head == instance->logbuffer_tail)
		instance->logbuffer_tail = (instance->logbuffer_tail + 1) & buffer_entry_mask;
	instance->write_seq++;

abort:
	spin_unlock_irqrestore(&instance->logbuffer_lock, flags);
}
EXPORT_SYMBOL_GPL(logbuffer_vlog);

void logbuffer_log(struct logbuffer *instance, const char *fmt, ...)
{
	va_list args;

	va_start(args, fmt);
	logbuffer_vlog(instance, fmt, args);
	va_end(args);
}
EXPORT_SYMBOL_GPL(logbuffer_log);

static unsigned int logbuffer_indexed_vlog(struct logbuffer *instance, int loglevel,
					   const char *fmt, va_list args)
{
	char msg[LOGBUFFER_ENTRY_SIZE];
	unsigned int index;

	index = atomic_inc_return(&log_index);

	vscnprintf(msg, sizeof(msg), fmt, args);
	logbuffer_log(instance, "[%5u] %s", index, msg);

	return index;
}

static void logbuffer_printk_emit(int loglevel, const char *fmt, ...)
{
	va_list args;

	va_start(args, fmt);
	vprintk_emit(0, loglevel, NULL, fmt, args);
	va_end(args);
}

void logbuffer_logk(struct logbuffer *instance, int loglevel, const char *fmt, ...)
{
	char log[LOGBUFFER_ENTRY_SIZE];
	unsigned int index;
	va_list args, args_copy;

	if (!fmt || !instance)
		return;

	va_start(args, fmt);
	va_copy(args_copy, args);
	index = logbuffer_indexed_vlog(instance, loglevel, fmt, args_copy);
	va_end(args_copy);
	if (IS_ENABLED(CONFIG_PRINTK)) {
		vscnprintf(log, sizeof(log), fmt, args);
		logbuffer_printk_emit(loglevel, "%s: [%5u] %s\n",
				      instance->name, index, log);
	}
	va_end(args);
}
EXPORT_SYMBOL_GPL(logbuffer_logk);

int dev_logbuffer_logk(struct device *dev, struct logbuffer *instance, int loglevel,
		       const char *fmt, ...)
{
	char log[LOGBUFFER_ENTRY_SIZE];
	unsigned int index;
	va_list args, args_copy;
	int ret = 0;

	if (!dev || !instance)
		return -ENODEV;

	if (!fmt)
		return 0;

	va_start(args, fmt);
	va_copy(args_copy, args);
	index = logbuffer_indexed_vlog(instance, loglevel, fmt, args_copy);
	va_end(args_copy);
	if (IS_ENABLED(CONFIG_PRINTK)) {
		vscnprintf(log, sizeof(log), fmt, args);
		ret = dev_printk_emit(loglevel, dev, "%s %s: [%5u] %s\n",
				      dev_driver_string(dev), dev_name(dev), index, log);
	}
	va_end(args);

	return ret;
}
EXPORT_SYMBOL_GPL(dev_logbuffer_logk);

static void logbuffer_release(struct kref *ref)
{
	struct logbuffer *instance = container_of(ref, struct logbuffer, ref);

	vfree(instance->buffer);
	pr_info("id:%s unregistered\n", instance->id);
	kfree(instance);
}

static int logbuffer_seq_show(struct seq_file *s, void *v)
{
	struct logbuffer *instance = (struct logbuffer *)s->private;
	char entry[LOGBUFFER_ENTRY_SIZE];
	u64 next_seq, cur_seq, oldest_seq;
	uint count;

	spin_lock_irq(&instance->logbuffer_lock);
	count = (instance->logbuffer_head - instance->logbuffer_tail) & buffer_entry_mask;
	next_seq = instance->write_seq - count;
	spin_unlock_irq(&instance->logbuffer_lock);

	while (count > 0) {
		spin_lock_irq(&instance->logbuffer_lock);
		cur_seq = instance->write_seq;
		oldest_seq = (cur_seq > buffer_entries - 1) ?
			     (cur_seq - (buffer_entries - 1)) : 0;
		if (next_seq < oldest_seq)
			next_seq = oldest_seq;
		if (next_seq >= cur_seq) {
			spin_unlock_irq(&instance->logbuffer_lock);
			break;
		}
		memcpy(entry,
		       instance->buffer + ((next_seq & buffer_entry_mask) * LOGBUFFER_ENTRY_SIZE),
		       LOGBUFFER_ENTRY_SIZE);
		entry[LOGBUFFER_ENTRY_SIZE - 1] = '\0';
		next_seq++;
		spin_unlock_irq(&instance->logbuffer_lock);

		seq_printf(s, "%s\n", entry);
		count--;
	}

	return 0;
}

static int logbuffer_dev_open(struct inode *inode, struct file *file)
{
	struct logbuffer *instance =
		container_of(file->private_data, struct logbuffer, misc);
	int ret;

	if (!kref_get_unless_zero(&instance->ref))
		return -ENODEV;

	file->private_data = NULL;
	ret = single_open(file, logbuffer_seq_show, instance);
	if (ret)
		kref_put(&instance->ref, logbuffer_release);
	return ret;
}

static int logbuffer_dev_release(struct inode *inode, struct file *file)
{
	struct seq_file *s = file->private_data;
	struct logbuffer *instance = s->private;
	int ret;

	ret = single_release(inode, file);
	kref_put(&instance->ref, logbuffer_release);
	return ret;
}

static const struct file_operations logbuffer_dev_operations = {
	.owner = THIS_MODULE,
	.open = logbuffer_dev_open,
	.read = seq_read,
	.release = logbuffer_dev_release,
};

struct logbuffer *logbuffer_register(const char *name)
{
	struct logbuffer *instance;
	int ret;

	instance = kzalloc(sizeof(*instance), GFP_KERNEL);
	if (!instance)
		return ERR_PTR(-ENOMEM);

	instance->buffer = vzalloc(buffer_entries * LOGBUFFER_ENTRY_SIZE);
	if (!instance->buffer) {
		goto free_instance;
	}

	kref_init(&instance->ref);
	spin_lock_init(&instance->logbuffer_lock);
	strscpy(instance->id, name, sizeof(instance->id));
	strscpy(instance->name, "logbuffer_", sizeof(instance->name));
	strlcat(instance->name, name, sizeof(instance->name));
	instance->misc.minor = MISC_DYNAMIC_MINOR;
	instance->misc.name = instance->name;
	instance->misc.fops = &logbuffer_dev_operations;

	ret = misc_register(&instance->misc);
	if (ret) {
		pr_err("Logbuffer error while doing misc_register ret=%d\n", ret);
		goto free_buffer;
	}

	pr_info("id:%s registered, buffer entries: %u\n", name, buffer_entries);
	return instance;

free_buffer:
	vfree(instance->buffer);
free_instance:
	kfree(instance);

	return ERR_PTR(-ENOMEM);
}
EXPORT_SYMBOL_GPL(logbuffer_register);

void logbuffer_unregister(struct logbuffer *instance)
{
	if (IS_ERR_OR_NULL(instance))
		return;

	misc_deregister(&instance->misc);
	kref_put(&instance->ref, logbuffer_release);
}
EXPORT_SYMBOL_GPL(logbuffer_unregister);

static int logbuffer_suspend(void *data)
{
	driver_suspended_count += 1;
	return 0;
}

static const struct syscore_ops logbuffer_ops = {
	.suspend        = logbuffer_suspend,
};

static struct syscore logbuffer_syscore = { .ops = &logbuffer_ops };

static int __init logbuffer_dev_init(void)
{
	register_syscore(&logbuffer_syscore);

	/* Limit the entry count of each logbuffer instance to maximum 2^20  */
	if (buffer_entry_shift > LOGBUFFER_ENTRY_SHIFT_MAX)
		buffer_entry_shift = LOGBUFFER_ENTRY_SHIFT_MAX;

	/* Minimum logbuffer entries 2^3 */
	if (buffer_entry_shift < LOGBUFFER_ENTRY_SHIFT_MIN)
		buffer_entry_shift = LOGBUFFER_ENTRY_SHIFT_MIN;

	buffer_entries = 1 << buffer_entry_shift;
	buffer_entry_mask = GENMASK(buffer_entry_shift - 1, 0);

	driver_suspended_count = 0;
	return 0;
}

static void logbuffer_dev_exit(void)
{
	unregister_syscore(&logbuffer_syscore);
}
early_initcall(logbuffer_dev_init);
module_exit(logbuffer_dev_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Google BMS logbuffer");
