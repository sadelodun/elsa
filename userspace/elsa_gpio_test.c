#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <linux/elsa_gpio.h>

#define DEVICE_PATH "/dev/elsa_gpio"

static void die(const char *operation)
{
	perror(operation);
	exit(EXIT_FAILURE);
}

static void get_state(int fd)
{
	__u32 value;

	if (ioctl(fd, ELSA_GPIO_GET, &value) < 0)
		die("ELSA_GPIO_GET");

	printf("GET: state=%u\n", value);
}

static void set_state(int fd, __u32 value)
{
	if (ioctl(fd, ELSA_GPIO_SET, &value) < 0)
		die("ELSA_GPIO_SET");

	printf("SET: state=%u\n", value);
}

static void toggle_state(int fd)
{
	if (ioctl(fd, ELSA_GPIO_TOGGLE) < 0)
		die("ELSA_GPIO_TOGGLE");

	printf("TOGGLE: success\n");
}

static void test_invalid_value(int fd)
{
	__u32 value = 2;

	if (ioctl(fd, ELSA_GPIO_SET, &value) == 0) {
		fprintf(stderr, "ERROR: invalid SET value was accepted\n");
		exit(EXIT_FAILURE);
	}

	if (errno != EINVAL) {
		fprintf(stderr,
			"ERROR: invalid SET returned errno=%d (%s), expected EINVAL\n",
			errno, strerror(errno));
		exit(EXIT_FAILURE);
	}

	printf("INVALID SET: correctly rejected with EINVAL\n");
}

static void test_invalid_ioctl(int fd)
{
	unsigned long bad_cmd = _IO(ELSA_GPIO_IOC_MAGIC, 0x7f);

	if (ioctl(fd, bad_cmd) == 0) {
		fprintf(stderr, "ERROR: invalid ioctl was accepted\n");
		exit(EXIT_FAILURE);
	}

	if (errno != ENOTTY) {
		fprintf(stderr,
			"ERROR: invalid ioctl returned errno=%d (%s), expected ENOTTY\n",
			errno, strerror(errno));
		exit(EXIT_FAILURE);
	}

	printf("INVALID IOCTL: correctly rejected with ENOTTY\n");
}

int main(void)
{
	int fd;

	fd = open(DEVICE_PATH, O_RDWR);
	if (fd < 0)
		die("open");

	printf("Opened %s\n", DEVICE_PATH);

	get_state(fd);

	set_state(fd, 0);
	get_state(fd);

	set_state(fd, 1);
	get_state(fd);

	toggle_state(fd);
	get_state(fd);

	toggle_state(fd);
	get_state(fd);

	test_invalid_value(fd);
	test_invalid_ioctl(fd);

	close(fd);

	printf("All Stage-C ioctl tests passed.\n");

	return EXIT_SUCCESS;
}
