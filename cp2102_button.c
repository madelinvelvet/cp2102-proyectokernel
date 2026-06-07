#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/uaccess.h>

#define DEVICE_NAME "cp2102_button"

static ssize_t dev_read(struct file *file,
                        char __user *buf,
                        size_t len,
                        loff_t *offset)
{
    char msg[] = "button led\n";

    if (*offset > 0)
        return 0;

    if (copy_to_user(buf, msg, sizeof(msg)))
        return -EFAULT;

    *offset = sizeof(msg);

    return sizeof(msg);
}

static const struct file_operations fops = {
    .owner = THIS_MODULE,
    .read = dev_read,
};

static struct miscdevice mydev = {
    .minor = MISC_DYNAMIC_MINOR,
    .name = DEVICE_NAME,
    .fops = &fops,
    .mode = 0666
};

static int __init my_init(void)
{
    printk(KERN_INFO "cp2102_button cargado\n");
    return misc_register(&mydev);
}

static void __exit my_exit(void)
{
    misc_deregister(&mydev);
    printk(KERN_INFO "cp2102_button descargado\n");
}

module_init(my_init);
module_exit(my_exit);

MODULE_LICENSE("GPL");
