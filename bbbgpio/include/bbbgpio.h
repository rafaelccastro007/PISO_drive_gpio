
#ifndef BBBGPIO_H
#define BBBGPIO_H

#include <linux/ioctl.h>
#include <linux/types.h>

#define DEVICE_PATH "/dev/bbbgpio"

#define GET_BUTTON _IOR('G', 1, __u32)
#define GET_TIME   _IOR('G', 2, __u64)

#endif
