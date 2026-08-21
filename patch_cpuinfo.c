#include <linux/module.h>
#include <linux/string.h>
#include <linux/version.h>

static struct kobject *patch_cpuinfo_kobj;

/*
 * strncpy() was removed in Linux 7.2 (merge tag strncpy-removal-v7.2-rc1,
 * commit 079a028d6327 "string: Remove strncpy() from the kernel").
 * Prefer strscpy() on 7.2+; keep strncpy() + explicit NUL for older kernels.
 */
static inline void patch_strscpy(char *dst, const char *src, size_t size)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(7, 2, 0)
    strscpy(dst, src, size);
#else
    strncpy(dst, src, size);
    if (size)
        dst[size - 1] = '\0';
#endif
}

static void patch_model_name(const char *model_name) {
    int cpu;

    for_each_possible_cpu(cpu) {
        struct cpuinfo_x86 *cpuinfo = &cpu_data(cpu);

        patch_strscpy(cpuinfo->x86_model_id, model_name, sizeof(cpuinfo->x86_model_id));

        printk(KERN_INFO "patch_cpuinfo: CPU %d model name -> %s\n", cpu, cpuinfo->x86_model_id);
    }
}

static ssize_t write_model_name(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count) {
    char model_name[64];

    patch_strscpy(model_name, buf, sizeof(model_name));

    // breakline in string, put end sign
    int breakline_pos = strcspn(model_name, "\n");
    if (breakline_pos < sizeof(model_name))
        model_name[breakline_pos] = '\0';

    patch_model_name(model_name);

    return count;
}

static struct kobj_attribute model_name_attr = __ATTR(model_name, 0200, NULL, write_model_name);

static int __init patch_cpuinfo_init(void) {
    int err;

    patch_cpuinfo_kobj = kobject_create_and_add("patch_cpuinfo", kernel_kobj);
    if (!patch_cpuinfo_kobj)
        return -ENOMEM;

    err = sysfs_create_file(patch_cpuinfo_kobj, &model_name_attr.attr);
    if (err) {
        kobject_put(patch_cpuinfo_kobj);
        return err;
    }

    return 0;
}

static void __exit patch_cpuinfo_exit(void) {
    kobject_put(patch_cpuinfo_kobj);
    printk(KERN_INFO "patch_cpuinfo: exited.\n");
}

module_init(patch_cpuinfo_init);
module_exit(patch_cpuinfo_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("patch cpuinfo_x86");
MODULE_AUTHOR("kmou424");
