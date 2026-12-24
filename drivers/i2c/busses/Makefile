# SPDX-License-Identifier: GPL-2.0
#
# Makefile for the i2c bus drivers.
#

# Embedded system I2C/SMBus host controller drivers
obj-$(CONFIG_I2C_QCOM_GENI)     += i2c-qcom-geni.o

# External I2C/SMBus adapter drivers
obj-$(CONFIG_I2C_DIOLAN_U2C)	+= i2c-diolan-u2c.o
obj-$(CONFIG_I2C_DLN2)		+= i2c-dln2.o
obj-$(CONFIG_I2C_ROBOTFUZZ_OSIF)	+= i2c-robotfuzz-osif.o
obj-$(CONFIG_I2C_TINY_USB)	+= i2c-tiny-usb.o
obj-$(CONFIG_I2C_VIPERBOARD)	+= i2c-viperboard.o

ccflags-$(CONFIG_I2C_DEBUG_BUS) := -DDEBUG
