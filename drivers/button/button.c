#include <linux/device.h>
#include <linux/err.h>
#include <linux/fs.h>
#include <linux/gpio.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/kfifo.h>
#include <linux/ktime.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/uaccess.h>
#include <linux/version.h>
#include <linux/wait.h>
#include <linux/workqueue.h>

#define DEVICE_NAME    "button"
#define BUTTON_BCM     19
#define DEBOUNCE_MS    30
#define EVENT_CAPACITY 64

/* 현재 Pi 4B의 pinctrl-bcm2711 base: 512. BCM19의 전역 번호: 531. */
static int gpio_base = 512;
module_param(gpio_base, int, 0444);
MODULE_PARM_DESC(gpio_base, "Legacy GPIO base for pinctrl-bcm2711");

static int button_gpio;
static int button_irq;
static int major;
static int stable_level;
static struct class *button_class;
static struct delayed_work button_work;

static DEFINE_KFIFO(button_events, u64, EVENT_CAPACITY);
static DECLARE_WAIT_QUEUE_HEAD(button_wait);
static DEFINE_MUTEX(reader_lock);

static void button_debounce_work(struct work_struct *work)
{
    int level = gpio_get_value(button_gpio);

    if (level < 0 || level == stable_level)
        return;

    stable_level = level;

    /*
     * 외부 풀업 사용:
     * HIGH는 버튼을 뗀 상태이므로 입력으로 기록하지 않는다.
     * LOW로 안정적으로 바뀐 경우에만 누름을 기록한다.
     */
    if (level != 0)
        return;

    if (kfifo_put(&button_events, ktime_get_ns()))
        wake_up_interruptible(&button_wait);
}

static irqreturn_t button_irq_handler(int irq, void *dev_id)
{
    /* 에지가 들어올 때마다 상태 확인을 30 ms 뒤로 미룬다. */
    mod_delayed_work(system_wq, &button_work,
                     msecs_to_jiffies(DEBOUNCE_MS));

    return IRQ_HANDLED;
}

static ssize_t button_read(struct file *file, char __user *buf,
                           size_t count, loff_t *pos)
{
    char line[32];
    u64 timestamp;
    int len;
    int ret;

    if (!count)
        return 0;

    ret = mutex_lock_interruptible(&reader_lock);
    if (ret)
        return ret;

    while (!kfifo_peek(&button_events, &timestamp)) {
        if (file->f_flags & O_NONBLOCK) {
            ret = -EAGAIN;
            goto out;
        }

        ret = wait_event_interruptible(
            button_wait, !kfifo_is_empty(&button_events));
        if (ret)
            goto out;
    }

    len = scnprintf(line, sizeof(line), "%llu\n",
                    (unsigned long long)timestamp);

    if (count < (size_t)len) {
        ret = -EMSGSIZE;
        goto out;
    }

    if (copy_to_user(buf, line, len)) {
        ret = -EFAULT;
        goto out;
    }

    kfifo_skip(&button_events);
    ret = len;

out:
    mutex_unlock(&reader_lock);
    return ret;
}

static const struct file_operations button_fops = {
    .owner = THIS_MODULE,
    .open  = nonseekable_open,
    .read  = button_read,
};

static int __init button_init(void)
{
    struct device *dev;
    int ret;

    button_gpio = gpio_base + BUTTON_BCM;

    ret = gpio_request_one(button_gpio, GPIOF_IN, DEVICE_NAME);
    if (ret) {
        pr_err("button: gpio_request_one(%d) failed: %d\n",
               button_gpio, ret);
        return ret;
    }

    button_irq = gpio_to_irq(button_gpio);
    if (button_irq < 0) {
        ret = button_irq;
        pr_err("button: gpio_to_irq(%d) failed: %d\n",
               button_gpio, ret);
        goto err_gpio;
    }

    stable_level = gpio_get_value(button_gpio);
    if (stable_level < 0) {
        ret = stable_level;
        pr_err("button: initial GPIO read failed: %d\n", ret);
        goto err_gpio;
    }

    INIT_DELAYED_WORK(&button_work, button_debounce_work);

    ret = request_irq(button_irq, button_irq_handler,
                      IRQF_TRIGGER_FALLING | IRQF_TRIGGER_RISING,
                      DEVICE_NAME, &button_events);
    if (ret) {
        pr_err("button: request_irq(%d) failed: %d\n",
               button_irq, ret);
        goto err_gpio;
    }

    major = register_chrdev(0, DEVICE_NAME, &button_fops);
    if (major < 0) {
        ret = major;
        goto err_irq;
    }

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 4, 0)
    button_class = class_create(DEVICE_NAME);
#else
    button_class = class_create(THIS_MODULE, DEVICE_NAME);
#endif
    if (IS_ERR(button_class)) {
        ret = PTR_ERR(button_class);
        goto err_chrdev;
    }

    dev = device_create(button_class, NULL, MKDEV(major, 0),
                        NULL, DEVICE_NAME);
    if (IS_ERR(dev)) {
        ret = PTR_ERR(dev);
        goto err_class;
    }

    pr_info("button: /dev/button ready (BCM%d, GPIO %d, IRQ %d)\n",
            BUTTON_BCM, button_gpio, button_irq);
    return 0;

err_class:
    class_destroy(button_class);
err_chrdev:
    unregister_chrdev(major, DEVICE_NAME);
err_irq:
    free_irq(button_irq, &button_events);
    cancel_delayed_work_sync(&button_work);
err_gpio:
    gpio_free(button_gpio);
    return ret;
}

static void __exit button_exit(void)
{
    device_destroy(button_class, MKDEV(major, 0));
    class_destroy(button_class);
    unregister_chrdev(major, DEVICE_NAME);

    free_irq(button_irq, &button_events);
    cancel_delayed_work_sync(&button_work);
    gpio_free(button_gpio);
}

module_init(button_init);
module_exit(button_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Debounced GPIO19 rhythm button driver for Raspberry Pi 4B");

