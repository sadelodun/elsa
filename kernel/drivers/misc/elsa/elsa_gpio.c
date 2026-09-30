// SPDX-License-Identifier: GPL-2.0

#include <linux/err.h>
#include <linux/fs.h>
#include <linux/gpio/consumer.h>
#include <linux/kernel.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>

struct elsa_gpio {
	struct device *dev;
	struct gpio_desc *gpin;
	struct miscdevice miscdev;
	struct mutex lock;
	bool state;
};

static struct elsa_gpio *elsa_gpio_from_file(struct file *file)
{
	struct miscdevice *miscdev = file->private_data;

	return container_of(miscdev, struct elsa_gpio, miscdev);
};

static ssize_t elsa_gpio_read(struct file *file, char __user *buf,
		size_t count, loff_t *ppos)
{
	struct elsa_gpio *eg;
	char state[3];
	int value;
	int len;

	eg = elsa_gpio_from_file(file);

	mutex_lock(&eg->lock);

	value = gpiod_get_value_cansleep(eg->gpin);
	if (value < 0) {
		mutex_unlock(&eg->lock);
		return value;
	}

	len = scnprintf(state, sizeof(state), "%d\n", value);

	mutex_unlock(&eg->lock);

	return simple_read_from_buffer(buf, count, ppos, state, len);
}

static ssize_t elsa_gpio_write(struct file *file, const char __user *buf,
		size_t count, loff_t *ppos)
{
	struct elsa_gpio *eg = elsa_gpio_from_file(file);
	char command[8];
	char *cmd;

	if (count == 0 || count >= sizeof(command))
		return -EINVAL;

	if (copy_from_user(command, buf, count))
		return -EFAULT;

	command[count] = '\0';

	cmd = strim(command);

	if (!strcmp(cmd, "0")) {
		mutex_lock(&eg->lock);
		gpiod_set_value_cansleep(eg->gpin, 0);
		eg->state = false;
		mutex_unlock(&eg->lock);
	} else if (!strcmp(cmd, "1")) {
		mutex_lock(&eg->lock);
		gpiod_set_value_cansleep(eg->gpin, 1);
		eg->state = true;
		mutex_unlock(&eg->lock);
	} else if (!strcmp(cmd, "t") || !strcmp(cmd, "T")) {
		mutex_lock(&eg->lock);
		eg->state = !eg->state;
		gpiod_set_value_cansleep(eg->gpin, eg->state);

		mutex_unlock(&eg->lock);
	} else {
		return -EINVAL;
	}

	return count;
}


static const struct file_operations elsa_gpio_fops = {
	.owner = THIS_MODULE,
	.read = elsa_gpio_read,
	.write = elsa_gpio_write,
};

static int elsa_gpio_probe(struct platform_device *pdev)
{
	struct elsa_gpio *eg;
	int ret;

	eg = devm_kzalloc(&pdev->dev, sizeof(*eg), GFP_KERNEL);
	if (!eg)
		return - ENOMEM;

	mutex_init(&eg->lock);

	eg->dev = &pdev->dev;

	eg->gpin = devm_gpiod_get(&pdev->dev, "gpin", GPIOD_OUT_LOW);
	if(IS_ERR(eg->gpin))
		return dev_err_probe(&pdev->dev, PTR_ERR(eg->gpin),
				"failed to get GPIO\n");

	gpiod_set_value_cansleep(eg->gpin, 1);
	eg->state = true;

	eg->miscdev.minor = MISC_DYNAMIC_MINOR;
	eg->miscdev.name = "elsa_gpio";
	eg->miscdev.fops = &elsa_gpio_fops;
	eg->miscdev.parent = &pdev->dev;

	ret = misc_register(&eg->miscdev);
	if (ret) {
		dev_err(&pdev->dev,
			"failed to register /dev/elsa_gpio: %d\n", ret);
		return ret;
	}

	platform_set_drvdata(pdev, eg);

	dev_info(&pdev->dev, "ELSA GPIO registered as /dev/elsa_gpio\n");
	dev_info(&pdev->dev, "GPIO is ON\n");

	return 0;
}

static void elsa_gpio_remove(struct platform_device *pdev)
{
	struct elsa_gpio *eg = platform_get_drvdata(pdev);

	misc_deregister(&eg->miscdev);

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

