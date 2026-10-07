/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
#ifndef _UAPI_LINUX_ELSA_GPIO_H
#define _UAPI_LINUX_ELSA_GPIO_H

#include <linux/ioctl.h>
#include <linux/types.h>

#define ELSA_GPIO_IOC_MAGIC	0xE1

#define ELSA_GPIO_SET		_IOW(ELSA_GPIO_IOC_MAGIC, 1, __u32)
#define ELSA_GPIO_GET		_IOR(ELSA_GPIO_IOC_MAGIC, 2, __u32)
#define ELSA_GPIO_TOGGLE	_IO(ELSA_GPIO_IOC_MAGIC, 3)

#endif /* _UAPI_LINUX_ELSA_GPIO_H */
