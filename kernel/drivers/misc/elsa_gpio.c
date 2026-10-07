// SPDX-License-Identifier: GPL-2.0

#include <linux/err.h>
#include <linux/fs.h>
#include <linux/gpio/consumer.h>
#include <linux/kernel.h>
#include <linux/of.h>
#include <linux/device.h>
#include <linux/kdev_t.h>
#include <linux/cdev.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <uapi/linux/elsa_gpio.h>

struct elsa_gpio {
	struct device *dev;
	struct gpio_desc *gpin;

	/* Protects state and GPIO operations. */
	struct mutex lock;
	bool state;

	dev_t devt;
	struct cdev cdev;
	struct class *class;
	struct device *device;
};

static int elsa_gpio_open(struct inode *inode, struct file *file)
{
	struct elsa_gpio *eg;

	eg = container_of(inode->i_cdev, struct elsa_gpio, cdev);
	file->private_data = eg;

	return 0;
}

static ssize_t elsa_gpio_read(struct file *file, char __user *buf,
			      size_t count, loff_t *ppos)
{
	struct elsa_gpio *eg = file->private_data;
	char state[3];
	int len;

	mutex_lock(&eg->lock);

	len = scnprintf(state, sizeof(state), "%d\n", eg->state);

	mutex_unlock(&eg->lock);

	return simple_read_from_buffer(buf, count, ppos, state, len);
}

static ssize_t elsa_gpio_write(struct file *file, const char __user *buf,
			       size_t count, loff_t *ppos)
{
	struct elsa_gpio *eg = file->private_data;
	char command[8];
	char *cmd;

	if (count == 0 || count >= sizeof(command))
		return -EINVAL;

	if (copy_from_user(command, buf, count))
		return -EFAULT;

	command[count] = '\0';

	cmd = strim(command);

	mutex_lock(&eg->lock);

	if (!strcmp(cmd, "0")) {
		gpiod_set_value_cansleep(eg->gpin, 0);
		eg->state = false;
	} else if (!strcmp(cmd, "1")) {
		gpiod_set_value_cansleep(eg->gpin, 1);
		eg->state = true;
	} else if (!strcmp(cmd, "t") || !strcmp(cmd, "T")) {
		eg->state = !eg->state;
		gpiod_set_value_cansleep(eg->gpin, eg->state);
	} else {
		mutex_unlock(&eg->lock);
		return -EINVAL;
	}

	mutex_unlock(&eg->lock);

	return count;
}

static long elsa_gpio_ioctl(struct file *file, unsigned int cmd,
			    unsigned long arg)
{
	struct elsa_gpio *eg = file->private_data;
	__u32 value;

	switch (cmd) {
	case ELSA_GPIO_SET:
		if (get_user(value, (__u32 __user *)arg))
			return -EFAULT;

		if (value > 1)
			return -EINVAL;

		mutex_lock(&eg->lock);
		gpiod_set_value_cansleep(eg->gpin, value);
		eg->state = value;
		mutex_unlock(&eg->lock);

		return 0;

	case ELSA_GPIO_GET:
		mutex_lock(&eg->lock);
		value = eg->state;
		mutex_unlock(&eg->lock);

		return put_user(value, (__u32 __user *)arg);

	case ELSA_GPIO_TOGGLE:
		mutex_lock(&eg->lock);
		value = !eg->state;
		gpiod_set_value_cansleep(eg->gpin, value);
		eg->state = value;
		mutex_unlock(&eg->lock);

		return 0;

	default:
		return -ENOTTY;
	}
}

static const struct file_operations elsa_gpio_fops = {
	.owner = THIS_MODULE,
	.open = elsa_gpio_open,
	.read = elsa_gpio_read,
	.write = elsa_gpio_write,
	.unlocked_ioctl = elsa_gpio_ioctl,
};

static int elsa_gpio_probe(struct platform_device *pdev)
{
	struct elsa_gpio *eg;
	int ret;

	eg = devm_kzalloc(&pdev->dev, sizeof(*eg), GFP_KERNEL);
	if (!eg)
		return -ENOMEM;

	mutex_init(&eg->lock);

	eg->dev = &pdev->dev;

	eg->gpin = devm_gpiod_get(&pdev->dev, "gpin", GPIOD_OUT_HIGH);
	if (IS_ERR(eg->gpin))
		return dev_err_probe(&pdev->dev, PTR_ERR(eg->gpin),
				     "failed to get GPIO\n");
	eg->state = true;

	ret = alloc_chrdev_region(&eg->devt, 0, 1, "elsa_gpio");
	if (ret) {
		dev_err(&pdev->dev,
			"failed to allocate character device number: %d\n",
			ret);

		return ret;
	}

	cdev_init(&eg->cdev, &elsa_gpio_fops);
	eg->cdev.owner = THIS_MODULE;

	cdev_set_parent(&eg->cdev, &pdev->dev.kobj);

	ret = cdev_add(&eg->cdev, eg->devt, 1);
	if (ret) {
		dev_err(&pdev->dev,
			"failed to add character device: %d\n", ret);

		goto err_unregister_chrdev;
	}

	eg->class = class_create("elsa_gpio");
	if (IS_ERR(eg->class)) {
		ret = PTR_ERR(eg->class);
		dev_err(&pdev->dev,
			"failed to create device class: %d\n", ret);
		goto err_cdev_del;
	}

	eg->device = device_create(eg->class, &pdev->dev, eg->devt, eg,
				   "elsa_gpio");
	if (IS_ERR(eg->device)) {
		ret = PTR_ERR(eg->device);
		dev_err(&pdev->dev,
			"failed to create device: %d\n", ret);
		goto err_class_destroy;
	}

	platform_set_drvdata(pdev, eg);

	dev_info(&pdev->dev,
		 "ELSA GPIO registered as /dev/elsa_gpio (major %u, minor %u)\n",
		  MAJOR(eg->devt), MINOR(eg->devt));

	dev_info(&pdev->dev, "GPIO is ON\n");

	return 0;

err_class_destroy:
	class_destroy(eg->class);

err_cdev_del:
	cdev_del(&eg->cdev);

err_unregister_chrdev:
	unregister_chrdev_region(eg->devt, 1);

	return ret;
}

static void elsa_gpio_remove(struct platform_device *pdev)
{
	struct elsa_gpio *eg = platform_get_drvdata(pdev);

	device_destroy(eg->class, eg->devt);
	class_destroy(eg->class);
	cdev_del(&eg->cdev);
	unregister_chrdev_region(eg->devt, 1);

	dev_info(&pdev->dev, "ELSA GPIO removed\n");
}

static const struct of_device_id elsa_gpio_of_match[] = {
	{ .compatible = "elsa,my-gpio"},
	{},
};

MODULE_DEVICE_TABLE(of, elsa_gpio_of_match);

static struct platform_driver elsa_gpio_driver = {
	.probe = elsa_gpio_probe,
	.remove = elsa_gpio_remove,
	.driver = {
		.name = "elsa-gpio",
		.of_match_table = elsa_gpio_of_match,
	},
};

module_platform_driver(elsa_gpio_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sunday");
MODULE_DESCRIPTION("ELSA GPIO character-device learning driver");
