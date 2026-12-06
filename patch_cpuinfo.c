// SPDX-License-Identifier: GPL-2.0
#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/string.h>
#include <linux/sysfs.h>
#include <linux/version.h>

#ifndef CONFIG_X86
#error "patch_cpuinfo only supports x86/x86_64 architectures"
#endif

#include <asm/processor.h>

#if defined(__has_include)
#if __has_include("default_model_name.h")
#include "default_model_name.h"
#endif
#endif

#ifndef DEFAULT_MODEL_NAME
#define DEFAULT_MODEL_NAME ""
#endif

static char *model_name = DEFAULT_MODEL_NAME;
module_param(model_name, charp, 0444);
MODULE_PARM_DESC(model_name, "Initial CPU model name applied on module load");

static struct kobject *patch_cpuinfo_kobj;

/*
 * strncpy() was removed in Linux 7.2 (commit 079a028d6327).
 * strscpy() has been available since Linux 4.3.
 */
static inline void patch_strscpy(char *dst, const char *src, size_t size)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 3, 0)
	strscpy(dst, src, size);
#else
	strncpy(dst, src, size);
	if (size)
		dst[size - 1] = '\0';
#endif
}

static void patch_model_name(const char *name)
{
	int cpu;

	for_each_possible_cpu(cpu) {
		struct cpuinfo_x86 *cpuinfo = &cpu_data(cpu);

		patch_strscpy(cpuinfo->x86_model_id, name,
			      sizeof(cpuinfo->x86_model_id));
	}

	pr_info("CPU model name set to \"%s\"\n", name);
}

static ssize_t model_name_show(struct kobject *kobj,
			       struct kobj_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%s\n", boot_cpu_data.x86_model_id);
}

static ssize_t model_name_store(struct kobject *kobj,
				struct kobj_attribute *attr,
				const char *buf, size_t count)
{
	char next_name[sizeof(boot_cpu_data.x86_model_id)];
	size_t len = min_t(size_t, count, sizeof(next_name) - 1);

	memcpy(next_name, buf, len);
	next_name[len] = '\0';

	while (len > 0 && (next_name[len - 1] == '\n' ||
			   next_name[len - 1] == '\r'))
		next_name[--len] = '\0';

	patch_model_name(next_name);

	return count;
}

static struct kobj_attribute model_name_attr =
	__ATTR(model_name, 0644, model_name_show, model_name_store);

static int __init patch_cpuinfo_init(void)
{
	int err;

	patch_cpuinfo_kobj = kobject_create_and_add("patch_cpuinfo", kernel_kobj);
	if (!patch_cpuinfo_kobj)
		return -ENOMEM;

	err = sysfs_create_file(patch_cpuinfo_kobj, &model_name_attr.attr);
	if (err) {
		kobject_put(patch_cpuinfo_kobj);
		return err;
	}

	if (model_name && model_name[0] != '\0')
		patch_model_name(model_name);

	return 0;
}

static void __exit patch_cpuinfo_exit(void)
{
	sysfs_remove_file(patch_cpuinfo_kobj, &model_name_attr.attr);
	kobject_put(patch_cpuinfo_kobj);
	pr_info("unloaded\n");
}

module_init(patch_cpuinfo_init);
module_exit(patch_cpuinfo_exit);

MODULE_LICENSE("GPL");
MODULE_VERSION("1.0.0");
MODULE_DESCRIPTION("Patch x86 cpuinfo model name via sysfs or built-in default");
MODULE_AUTHOR("kmou424");
