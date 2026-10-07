# Stage C — IOCTL Interface

## Objective

Extend the ELSA GPIO character device with an `ioctl()` interface for controlling and querying GPIO state from userspace.

This stage introduces a small userspace ABI and provides practical experience with Linux ioctl design, UAPI headers, userspace/kernel data transfer, command validation, and ABI considerations.

## Implementation

The GPIO driver exposes three ioctl commands:

| Command            | Direction | Argument | Purpose                         |
| ------------------ | --------- | -------- | ------------------------------- |
| `ELSA_GPIO_SET`    | `_IOW`    | `__u32`  | Set GPIO state to 0 or 1        |
| `ELSA_GPIO_GET`    | `_IOR`    | `__u32`  | Return the current driver state |
| `ELSA_GPIO_TOGGLE` | `_IO`     | none     | Toggle the current GPIO state   |

The ioctl definitions are placed in:

```text
include/uapi/linux/elsa_gpio.h
```

The header uses fixed-width `__u32` types for the SET and GET interfaces so that the ABI does not depend on the size of C types such as `int`.

The ioctl magic is:

```c
#define ELSA_GPIO_IOC_MAGIC 0xE1
```

The commands are defined using the standard Linux ioctl macros:

```c
#define ELSA_GPIO_SET    _IOW(ELSA_GPIO_IOC_MAGIC, 1, __u32)
#define ELSA_GPIO_GET    _IOR(ELSA_GPIO_IOC_MAGIC, 2, __u32)
#define ELSA_GPIO_TOGGLE _IO(ELSA_GPIO_IOC_MAGIC, 3)
```

## Kernel Interface

The driver's `file_operations` now provides:

```c
.unlocked_ioctl = elsa_gpio_ioctl,
```

The ioctl handler protects GPIO operations and the driver-maintained state with the existing mutex.

For scalar userspace transfers, the driver uses:

```c
get_user()
put_user()
```

rather than treating the scalar value as a general buffer.

The SET operation validates the requested state before modifying the GPIO:

```text
0 → GPIO low
1 → GPIO high
```

Any other value is rejected with:

```text
-EINVAL
```

Unknown ioctl commands are rejected with:

```text
-ENOTTY
```

The driver maintains its own logical GPIO state rather than attempting to infer the output state by reading the GPIO descriptor.

## Userspace Interface

A test program was added at:

```text
userspace/elsa_gpio_test.c
```

The program opens:

```text
/dev/elsa_gpio
```

and exercises the complete ioctl interface.

It verifies:

1. Initial state can be read with `ELSA_GPIO_GET`.
2. GPIO can be set low with `ELSA_GPIO_SET`.
3. GPIO can be set high with `ELSA_GPIO_SET`.
4. GPIO can be toggled with `ELSA_GPIO_TOGGLE`.
5. Invalid SET values are rejected with `EINVAL`.
6. Unknown ioctl commands are rejected with `ENOTTY`.

The userspace program includes the installed UAPI header:

```c
#include <linux/elsa_gpio.h>
```

Userspace headers are generated from the kernel source with the kernel's `headers_install` mechanism rather than compiling directly against the kernel source tree's raw UAPI headers.

## Hardware Validation

The implementation was built into the custom ELSA Linux kernel and tested on the BeagleBone Black using the experimental SD-card root filesystem.

The device node was:

```text
/dev/elsa_gpio
```

The Stage-C test completed successfully:

```text
Opened /dev/elsa_gpio
GET: state=1
SET: state=0
GET: state=0
SET: state=1
GET: state=1
TOGGLE: success
GET: state=0
TOGGLE: success
GET: state=1
INVALID SET: correctly rejected with EINVAL
INVALID IOCTL: correctly rejected with ENOTTY
All Stage-C ioctl tests passed.
```

The ioctl commands observed during testing included:

```text
ELSA_GPIO_SET    0x4004e101
ELSA_GPIO_GET    0x8004e102
ELSA_GPIO_TOGGLE 0xe103
```

These values demonstrate the encoded ioctl direction, argument size, magic value, and command number.

## Key Concepts Learned

This milestone covers:

* Linux ioctl architecture
* `_IO`, `_IOR`, `_IOW`, and `_IOWR`
* ioctl command-number design
* UAPI versus internal kernel headers
* Fixed-width ABI types
* Kernel/userspace data transfer
* `get_user()` and `put_user()`
* ioctl argument validation
* `-EINVAL` and `-ENOTTY`
* Character-device ioctl dispatch through `file_operations`
* Userspace ABI stability considerations
* Testing both successful and error paths

## Result

Stage C establishes a functional ioctl-based control interface on top of the ELSA character device.

The driver can now be controlled through:

```text
open()
read()
write()
ioctl()
```

with the ioctl interface providing structured commands in addition to the simple text-based read/write interface introduced in the earlier stages.

The next milestone will move from synchronous state control toward event-driven character-device behavior using GPIO interrupts, wait queues, and blocking/non-blocking reads.

