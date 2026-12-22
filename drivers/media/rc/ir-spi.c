 /*
 * Copyright (c) 2016 Samsung Electronics Co., Ltd.
 * Author: Andi Shyti <andi.shyti@samsung.it>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * SPI driven IR LED device driver
 */
#include <linux/init.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/list.h>
#include <linux/errno.h>
#include <linux/compat.h>
#include <linux/delay.h>
#include <linux/kthread.h>

#include <linux/mm.h>
#include <linux/slab.h>
#include <linux/types.h>

#ifdef CONFIG_OF
#include <linux/of_device.h>
#include <linux/of.h>
#endif
#include <linux/gpio.h>

#include <asm/delay.h>
#include <linux/fs.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of_gpio.h>
#include <linux/regulator/consumer.h>
#include <linux/spi/spi.h>
#include <linux/miscdevice.h>
#include "media/lirc_dev.h"
#include <uapi/linux/lirc.h>
#include <asm/uaccess.h>

#define IR_SPI_DRIVER_NAME		"ir-spi"

#define IR_SPI_DEFAULT_FREQUENCY	1920000
#define IR_SPI_BIT_PER_WORD		    32
#define IR_SPI_DATA_BUFFER		    150000

struct ir_spi_data *ir_spi_data_g;

struct ir_spi_data {
	u16 nusers;
	int power_gpio;
	int buffer_size;

	u8 *buffer;

	dev_t devt;
	struct spi_device *spi;
	struct spi_transfer xfer;
	struct mutex mutex;
	struct regulator *regulator;
};

/*
 * Make sure the send buffer holds at least @size bytes. The buffer only
 * grows and stays allocated until the driver is removed. Called with
 * idata->mutex held.
 */
static int ir_spi_grow_buffer(struct ir_spi_data *idata, size_t size)
{
	u8 *new;

	if (size <= idata->buffer_size)
		return 0;

	new = kmalloc(size, GFP_KERNEL | GFP_DMA | __GFP_NOWARN);
	if (!new)
		return -ENOMEM;

	kfree(idata->buffer);
	idata->buffer = new;
	idata->buffer_size = size;

	return 0;
}

static ssize_t ir_spi_chardev_write(struct file *file,
					const char __user *buffer,
					size_t length, loff_t *offset)
{
	struct ir_spi_data *idata = file->private_data;
	bool reset_len = false;
	int ret;

	mutex_lock(&idata->mutex);

	if (idata->xfer.len && (idata->xfer.len != length)) {
		ret = -EINVAL;
		goto out_unlock;
	}

	if (!length) {
		ret = 0;
		goto out_unlock;
	}

	ret = ir_spi_grow_buffer(idata, length);
	if (ret)
		goto out_unlock;

	if (copy_from_user(idata->buffer, buffer, length)) {
		ret = -EFAULT;
		goto out_unlock;
	}

	/* no length set with the ioctl, use the one of this write */
	if (!idata->xfer.len) {
		idata->xfer.len = length;
		reset_len = true;
	}

	idata->xfer.tx_buf = idata->buffer;
	dev_warn(&idata->spi->dev, "xfer.len%d buffer_size %d\n",(int)idata->xfer.len,idata->buffer_size);
	ret = spi_sync_transfer(idata->spi, &idata->xfer, 1);
	if (ret)
		dev_err(&idata->spi->dev, "unable to deliver the signal\n");

	if (reset_len)
		idata->xfer.len = 0;

out_unlock:
	mutex_unlock(&idata->mutex);

	return ret ? ret : length;
}

static int ir_spi_chardev_open(struct inode *inode, struct file *file)
{
	struct ir_spi_data *idata;
	idata = ir_spi_data_g;

	if (unlikely(idata->nusers >= SHRT_MAX)) {
		dev_err(&idata->spi->dev, "device busy\n");
		return -EBUSY;
	}

	file->private_data = idata;

	mutex_lock(&idata->mutex);
	idata->nusers++;
	mutex_unlock(&idata->mutex);

	return 0;
}

static int ir_spi_chardev_close(struct inode *inode, struct file *file)
{
	struct ir_spi_data *idata;
	idata = ir_spi_data_g;

	mutex_lock(&idata->mutex);
	idata->nusers--;

	/*
	 * check if someone else is using the driver,
	 * if not, then:
	 *
	 *  - reset length and frequency values to default
	 *  - shut down the LED
	 */
	if (!idata->nusers) {
		idata->xfer.len = 0;
		idata->xfer.speed_hz = IR_SPI_DEFAULT_FREQUENCY;
	}

	mutex_unlock(&idata->mutex);

	return 0;
}

static long ir_spi_chardev_ioctl(struct file *file, unsigned int cmd,
						unsigned long arg)
{
	__u32 p;
	s32 ret;
	struct ir_spi_data *idata = file->private_data;

	switch (cmd) {
		case LIRC_SET_SEND_MODE: {
			ret = get_user(p, (__u32 __user *) arg);
			if (ret)
				return ret;

			mutex_lock(&idata->mutex);

			/*
			 * Nothing to do if the user sets the current length
			 * again. With more than one user the length can't be
			 * changed.
			 */
			if (idata->xfer.len == p)
				ret = 0;
			else if (idata->nusers > 1)
				ret = -EPERM;
			else
				ret = ir_spi_grow_buffer(idata, p);

			if (!ret)
				idata->xfer.len = p;

			mutex_unlock(&idata->mutex);

			return ret;
		}
	}

	return -EINVAL;
}

static const struct file_operations ir_spi_fops = {
	.owner   = THIS_MODULE,
	.write   = ir_spi_chardev_write,
	.open    = ir_spi_chardev_open,
	.release = ir_spi_chardev_close,
	.llseek  = noop_llseek,
	.unlocked_ioctl = ir_spi_chardev_ioctl,
	.compat_ioctl   = ir_spi_chardev_ioctl,
};

static struct miscdevice ir_spi_dev_drv = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "ir_spi",
	.fops = &ir_spi_fops,
	.nodename = "ir_spi",
	.mode = 0666,
};

static int ir_spi_probe(struct spi_device *spi)
{
	struct ir_spi_data *idata;
	int ret;

	idata = devm_kzalloc(&spi->dev, sizeof(*idata), GFP_KERNEL);
	if (!idata)
		return -ENOMEM;

	mutex_init(&idata->mutex);

	idata->spi = spi;
	spi_set_drvdata(spi, idata);
	ir_spi_data_g = idata;

	idata->xfer.bits_per_word = IR_SPI_BIT_PER_WORD;
	idata->xfer.speed_hz = IR_SPI_DEFAULT_FREQUENCY;

	ret = ir_spi_grow_buffer(idata, IR_SPI_DATA_BUFFER);
	if (ret)
		return ret;

	ret = misc_register(&ir_spi_dev_drv);
	if (ret) {
		kfree(idata->buffer);
		return ret;
	}

	return 0;
}

static int ir_spi_remove(struct spi_device *spi)
{
	struct ir_spi_data *idata = spi_get_drvdata(spi);

	misc_deregister(&ir_spi_dev_drv);
	kfree(idata->buffer);

	return 0;
}

static const struct of_device_id ir_spi_of_match[] = {
	{ .compatible = "ir-spi" },
	{},
};
MODULE_DEVICE_TABLE(of, ir_spi_of_match);

static struct spi_driver ir_spi_driver = {
	.probe = ir_spi_probe,
	.remove = ir_spi_remove,
	.driver = {
		.name = IR_SPI_DRIVER_NAME,
		.of_match_table = ir_spi_of_match,
	},
};

module_spi_driver(ir_spi_driver);

MODULE_AUTHOR("Andi Shyti <andi.shyti@samsung.com>");
MODULE_DESCRIPTION("SPI IR LED");
MODULE_LICENSE("GPL v2");
