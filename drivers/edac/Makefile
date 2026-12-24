#
# Makefile for the Linux kernel EDAC drivers.
#
# Copyright 02 Jul 2003, Linux Networx (http://lnxi.com)
# This file may be distributed under the terms of the
# GNU General Public License.
#

obj-$(CONFIG_EDAC)			:= edac_core.o

edac_core-y	:= edac_mc.o edac_device.o edac_mc_sysfs.o
edac_core-y	+= edac_module.o edac_device_sysfs.o wq.o

edac_core-$(CONFIG_EDAC_DEBUG)		+= debugfs.o

obj-$(CONFIG_EDAC_KRYO_ARM64)		+= kryo_arm64_edac.o
obj-$(CONFIG_EDAC_GIC)			+= gic600_edac.o

obj-$(CONFIG_EDAC_QCOM_LLCC)		+= qcom_llcc_edac.o
