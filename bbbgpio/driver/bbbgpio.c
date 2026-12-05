
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/gpio.h>
#include <linux/interrupt.h>
#include <linux/uaccess.h>
#include <linux/poll.h>
#include <linux/wait.h>
#include <linux/jiffies.h>
#include <linux/atomic.h>
#include <linux/timekeeping.h>

#include "bbbgpio.h"

#define LED     44
#define BUTTON  46

static int irq;
static bool irq_mode = true;
static unsigned long last_irq;
static atomic_t event = ATOMIC_INIT(0);
static atomic64_t timestamp = ATOMIC64_INIT(0);

static DECLARE_WAIT_QUEUE_HEAD(queue);

module_param(irq_mode, bool, 0444);

static struct gpio pins[] = {
    {LED, GPIOF_OUT_INIT_LOW, "led"},
    {BUTTON, GPIOF_IN, "button"}
};

/** @brief Trata a interrupcao com debounce de 20 ms. */
static irqreturn_t button_handler(int irq, void *data)
{
    if (time_before(jiffies, last_irq + msecs_to_jiffies(50)))
        return IRQ_HANDLED;

    last_irq = jiffies;
    atomic_set(&event, 1);
    wake_up_interruptible(&queue);

    return IRQ_HANDLED;
}

/** @brief Liga ou desliga o LED. */
static ssize_t bbb_write(struct file *file, const char __user *buf,
                         size_t count, loff_t *pos)
{
    char value;

    if (!count)
        return 0;
    if (get_user(value, buf))
        return -EFAULT;
    if (value != '0' && value != '1')
        return -EINVAL;

    if (value == '1')
        atomic64_set(&timestamp, ktime_get_ns());

    gpio_set_value(LED, value == '1');
    return count;
}

/** @brief Bloqueia ate o acionamento do botao. */
static ssize_t bbb_read(struct file *file, char __user *buf,
                        size_t count, loff_t *pos)
{
    if (!count)
        return 0;
    if (!irq_mode)
        return -EOPNOTSUPP;

    while (!atomic_xchg(&event, 0)) {
        if (file->f_flags & O_NONBLOCK)
            return -EAGAIN;
        if (wait_event_interruptible(queue, atomic_read(&event)))
            return -ERESTARTSYS;
    }

    return put_user('0', buf) ? -EFAULT : 1;
}

/** @brief Notifica a existencia de um evento. */
static __poll_t bbb_poll(struct file *file, poll_table *wait)
{
    if (!irq_mode)
        return POLLERR;

    poll_wait(file, &queue, wait);
    return atomic_read(&event) ? POLLIN | POLLRDNORM : 0;
}

/** @brief Consulta o botao ou o timestamp. */
static long bbb_ioctl(struct file *file, unsigned int cmd,
                      unsigned long arg)
{
    switch (cmd) {
    case GET_BUTTON:
        return put_user((__u32)gpio_get_value(BUTTON),
                        (__u32 __user *)arg);
    case GET_TIME:
        return put_user((__u64)atomic64_read(&timestamp),
                        (__u64 __user *)arg);
    default:
        return -ENOTTY;
    }
}

static const struct file_operations fops = {
    .owner = THIS_MODULE,
    .read = bbb_read,
    .write = bbb_write,
    .poll = bbb_poll,
    .unlocked_ioctl = bbb_ioctl
};

static struct miscdevice device = {
    .minor = MISC_DYNAMIC_MINOR,
    .name = "bbbgpio",
    .fops = &fops,
    .mode = 0600
};

/** @brief Carrega o modulo. */
static int __init bbb_init(void)
{
    int ret = gpio_request_array(pins, ARRAY_SIZE(pins));

    if (ret)
        return ret;

    if (irq_mode) {
        irq = gpio_to_irq(BUTTON);
        if (irq < 0) {
            ret = irq;
            goto error;
        }

        last_irq = jiffies - msecs_to_jiffies(20);
        ret = request_irq(irq, button_handler,
                          IRQF_TRIGGER_RISING, "bbbgpio", NULL);
        if (ret)
            goto error;
    }

    ret = misc_register(&device);
    if (!ret)
        return 0;

    if (irq_mode)
        free_irq(irq, NULL);

error:
    gpio_free_array(pins, ARRAY_SIZE(pins));
    return ret;
}

/** @brief Descarrega o modulo. */
static void __exit bbb_exit(void)
{
    misc_deregister(&device);

    if (irq_mode)
        free_irq(irq, NULL);

    gpio_set_value(LED, 0);
    gpio_free_array(pins, ARRAY_SIZE(pins));
}

module_init(bbb_init);
module_exit(bbb_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Driver GPIO para BBB");
