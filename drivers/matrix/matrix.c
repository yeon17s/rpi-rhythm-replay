#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/io.h>
#include <linux/uaccess.h>
#include <linux/hrtimer.h>
#include <linux/bitops.h>

#define GPIO_BASE 0xFE200000
#define GPIO_SIZE 0x1000

#define GPSET0 0x1C
#define GPCLR0 0x28

#define SCAN_INTERVAL 500000

static void __iomem *gpio_base;

static const unsigned int row_pins[8] = {
    4, 17, 27, 22, 10, 9, 11, 5
};

static const unsigned int col_pins[8] = {
    18, 23, 24, 25, 8, 7, 12, 16
};

static const unsigned char patterns[5][8] = {
    {
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00
    },
    {
        0x00, 0x00, 0x3C, 0x3C,
        0x3C, 0x3C, 0x00, 0x00
    },
    {
        0x10, 0x18, 0x1C, 0x1E,
        0x1E, 0x1C, 0x18, 0x10
    },
    {
        0x00, 0x3C, 0x42, 0x42,
        0x42, 0x42, 0x3C, 0x00
    },
    {
        0x81, 0x42, 0x24, 0x18,
        0x18, 0x24, 0x42, 0x81
    }
};

static struct hrtimer matrix_timer;

static unsigned int current_pattern = 0;
static unsigned int frame_pattern = 0;
static unsigned int current_row = 0;
static unsigned int scan_phase = 0;

static u32 row_mask;
static u32 col_mask;

static void gpio_mode(unsigned int pin,
                      unsigned int mode)
{
    unsigned int reg = (pin / 10) * 4;
    unsigned int shift = (pin % 10) * 3;
    u32 value;

    value = readl(gpio_base + reg);

    value &= ~(7U << shift);
    value |= mode << shift;

    writel(value, gpio_base + reg);
}

static void matrix_clear(void)
{
    writel(row_mask, gpio_base + GPCLR0);
    writel(col_mask, gpio_base + GPSET0);
}

static void matrix_gpio_init(void)
{
    int i;

    row_mask = 0;
    col_mask = 0;

    for (i = 0; i < 8; i++) {
        row_mask |= 1U << row_pins[i];
        col_mask |= 1U << col_pins[i];
    }

    matrix_clear();

    for (i = 0; i < 8; i++) {
        gpio_mode(row_pins[i], 1);
        gpio_mode(col_pins[i], 1);
    }

    matrix_clear();
}

static void matrix_gpio_exit(void)
{
    int i;

    matrix_clear();

    for (i = 0; i < 8; i++) {
        gpio_mode(row_pins[i], 0);
        gpio_mode(col_pins[i], 0);
    }
}

static enum hrtimer_restart matrix_scan(
    struct hrtimer *timer)
{
    unsigned char data;
    unsigned int total;
    unsigned int index = 0;
    unsigned int selected = 0;
    u32 active_cols = 0;
    int col;

    matrix_clear();

    if (current_row == 0 && scan_phase == 0)
        frame_pattern = READ_ONCE(current_pattern);

    data = patterns[frame_pattern][current_row];
    total = hweight8(data);

    for (col = 0; col < 8; col++) {
        if (!(data & (0x80 >> col)))
            continue;

        if (total <= 2 || index / 2 == scan_phase) {
            if (selected < 2) {
                active_cols |= 1U << col_pins[col];
                selected++;
            }
        }

        index++;
    }

    if (active_cols != 0) {
        writel(active_cols, gpio_base + GPCLR0);

        writel(1U << row_pins[current_row],
               gpio_base + GPSET0);
    }

    scan_phase++;

    if (scan_phase >= 2) {
        scan_phase = 0;
        current_row = (current_row + 1) % 8;
    }

    hrtimer_forward_now(
        timer, ns_to_ktime(SCAN_INTERVAL));

    return HRTIMER_RESTART;
}

static ssize_t matrix_write(
    struct file *file,
    const char __user *buf,
    size_t count,
    loff_t *ppos)
{
    char data[2];

    if (count == 0)
        return 0;

    if (count > sizeof(data))
        return -EINVAL;

    if (copy_from_user(data, buf, count))
        return -EFAULT;

    if (data[0] < '0' || data[0] > '4')
        return -EINVAL;

    if (count == 2 && data[1] != '\n')
        return -EINVAL;

    WRITE_ONCE(current_pattern, data[0] - '0');

    return count;
}

static const struct file_operations matrix_fops = {
    .owner = THIS_MODULE,
    .write = matrix_write
};

static struct miscdevice matrix_device = {
    .minor = MISC_DYNAMIC_MINOR,
    .name = "matrix",
    .fops = &matrix_fops,
    .mode = 0660
};

static int __init matrix_init(void)
{
    int ret;

    gpio_base = ioremap(GPIO_BASE, GPIO_SIZE);

    if (!gpio_base)
        return -ENOMEM;

    current_pattern = 0;
    frame_pattern = 0;
    current_row = 0;
    scan_phase = 0;

    matrix_gpio_init();

    ret = misc_register(&matrix_device);

    if (ret) {
        matrix_gpio_exit();
        iounmap(gpio_base);
        return ret;
    }

    hrtimer_setup(
        &matrix_timer,
        matrix_scan,
        CLOCK_MONOTONIC,
        HRTIMER_MODE_REL
    );

    hrtimer_start(
        &matrix_timer,
        ns_to_ktime(SCAN_INTERVAL),
        HRTIMER_MODE_REL
    );

    pr_info("matrix: driver loaded\n");

    return 0;
}

static void __exit matrix_exit(void)
{
    hrtimer_cancel(&matrix_timer);

    misc_deregister(&matrix_device);

    matrix_gpio_exit();

    iounmap(gpio_base);

    pr_info("matrix: driver unloaded\n");
}

module_init(matrix_init);
module_exit(matrix_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("788BS LED Matrix Rhythm Game Driver");
MODULE_VERSION("1.0");
