# SPDX-License-Identifier: GPL-2.0
#
# Makefile for RTC class/drivers.
#

ccflags-$(CONFIG_RTC_DEBUG)	:= -DDEBUG

obj-$(CONFIG_RTC_LIB)		+= rtc-lib.o
obj-$(CONFIG_RTC_HCTOSYS)	+= hctosys.o
obj-$(CONFIG_RTC_SYSTOHC)	+= systohc.o
obj-$(CONFIG_RTC_CLASS)		+= rtc-core.o
rtc-core-y			:= class.o interface.o

rtc-core-$(CONFIG_RTC_NVMEM)		+= nvmem.o
rtc-core-$(CONFIG_RTC_INTF_DEV)		+= rtc-dev.o
rtc-core-$(CONFIG_RTC_INTF_PROC)	+= rtc-proc.o
rtc-core-$(CONFIG_RTC_INTF_SYSFS)	+= rtc-sysfs.o

# Keep the list ordered.

obj-$(CONFIG_RTC_DRV_HID_SENSOR_TIME) += rtc-hid-sensor-time.o
obj-$(CONFIG_RTC_DRV_QPNP)	+= qpnp-rtc.o
obj-$(CONFIG_RTC_DRV_TEST)	+= rtc-test.o
