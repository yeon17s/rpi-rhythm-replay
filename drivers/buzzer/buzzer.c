#include <linux/atomic.h>
#include <linux/io.h>
#include <linux/cdev.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/printk.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/ktime.h>
#include <linux/hrtimer.h>

#include <asm/uaccess.h>
#include <asm/errno.h>

#define DEVICE_NAME "buzzer"
#define SUCCESS 0
#define GPIO_BASE_ADDR 0xFE200000
#define BUZZER_PIN 13
#define BUZZER_FSEL_SHIFT 9     //(13 - 10) * 3 = 9 
#define BEEP_MAX_MS 5000
#define BUZZER_MAGIC 0xBD

static volatile uint32_t *gpfsel1;
static volatile uint32_t *gpset0;
static volatile uint32_t *gpclr0;

static int major;
static struct class *cls;

#define BUZZER_BEEP _IO(BUZZER_MAGIC, 0)
#define BUZZER_OFF _IO(BUZZER_MAGIC, 1)

static struct hrtimer beep_timer;

static int buzzer_open(struct inode *, struct file *);
static int buzzer_release(struct inode *, struct file *);
static long buzzer_ioctl(struct file *, unsigned int, unsigned long);
static ssize_t buzzer_write(struct file *, const char __user *, size_t, loff_t *);

enum {
    CDEV_NOT_USED = 0,
    CDEV_EXCLUSIVE_OPEN = 1,
};

static struct file_operations chardev_fops = {
    .open = buzzer_open,
    .release = buzzer_release,
    .write = buzzer_write,
    .unlocked_ioctl = buzzer_ioctl,
};

static atomic_t already_open = ATOMIC_INIT(CDEV_NOT_USED);

//high -> 트랜지스터 on
static void buzzer_on(void)
{
    *gpset0 = (1 << BUZZER_PIN);
}
//low -> 트랜지스터 off 
static void buzzer_off(void){
    *gpclr0 = (1 << BUZZER_PIN);
}
//타이머 끝나면 버저 끄기
static enum hrtimer_restart beep_timer_cb(struct hrtimer *timer)
{
    buzzer_off();
    return HRTIMER_NORESTART;
}

static int __init buzzer_init(void)
{
    major = register_chrdev(0, DEVICE_NAME, &chardev_fops);
    if(major < 0){
        pr_alert("Registering char device failed with %d\n", major);
        return major;
    }
    pr_info("I was assingned major numer %d.\n", major);

    cls = class_create(DEVICE_NAME);
    device_create(cls, NULL, MKDEV(major, 0), NULL, DEVICE_NAME);
    pr_info("Device created on /dev/%s\n", DEVICE_NAME);

    gpfsel1 = (uint32_t*)ioremap(GPIO_BASE_ADDR | 0x04, 4);
    gpset0 = (uint32_t*)ioremap(GPIO_BASE_ADDR | 0x1C, 4);
    gpclr0 = (uint32_t*)ioremap(GPIO_BASE_ADDR | 0x28, 4);


    *gpfsel1 = (*gpfsel1 & ~(0x7 << BUZZER_FSEL_SHIFT)) | (0x1 << BUZZER_FSEL_SHIFT);
    buzzer_off();
    
    hrtimer_setup(&beep_timer, beep_timer_cb, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
    return SUCCESS;
}

static int buzzer_open(struct inode *inode, struct file *file)
{
    if (atomic_cmpxchg(&already_open, CDEV_NOT_USED, CDEV_EXCLUSIVE_OPEN))
        return -EBUSY;

    try_module_get(THIS_MODULE);
    return SUCCESS;
}


static int buzzer_release(struct inode *inode, struct file *file)
{
    hrtimer_cancel(&beep_timer);
    buzzer_off();

    atomic_set(&already_open, CDEV_NOT_USED);
    module_put(THIS_MODULE);
    return SUCCESS;
}

static ssize_t buzzer_write(struct file *flip, const char __user *buff,
size_t len ,loff_t *off){
    uint8_t val;

    if(len < 1)
        return -EINVAL;
    if(copy_from_user(&val ,buff, 1))
        return -EFAULT;

    hrtimer_cancel(&beep_timer);
    if(val)
        buzzer_on();
    else
        buzzer_off();

    return len;
}
static long buzzer_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    unsigned int ms;

    switch(cmd){
        case BUZZER_BEEP:
        ms = (unsigned int) arg;
        if(ms == 0 || ms > BEEP_MAX_MS)
            return -EINVAL;
        hrtimer_cancel(&beep_timer);
        buzzer_on();
        hrtimer_start(&beep_timer, ms_to_ktime(ms), HRTIMER_MODE_REL);
        break;
        
        case BUZZER_OFF:
            hrtimer_cancel(&beep_timer);
            buzzer_off();
            break;
        default:
            return -ENOTTY;
    }
    return SUCCESS;

}

static void __exit buzzer_exit(void)
{
    hrtimer_cancel(&beep_timer);
    buzzer_off();
    *gpfsel1 &= ~(0x7 << BUZZER_FSEL_SHIFT);   

    iounmap(gpfsel1);
    iounmap(gpset0);
    iounmap(gpclr0);

    device_destroy(cls, MKDEV(major, 0));
    class_destroy(cls);
    unregister_chrdev(major, DEVICE_NAME);
    pr_info("buzzer module removed\n");
}
module_init(buzzer_init);
module_exit(buzzer_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Active buzzer driver");
