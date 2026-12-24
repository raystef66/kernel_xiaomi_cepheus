# SPDX-License-Identifier: GPL-2.0
#
# Makefile for the memory technology device drivers.
#

# Core functionality.
obj-$(CONFIG_MTD)		+= mtd.o
mtd-y				:= mtdcore.o mtdsuper.o mtdconcat.o mtdpart.o mtdchar.o

obj-$(CONFIG_MTD_CMDLINE_PARTS) += cmdlinepart.o

# 'Users' - code which presents functionality to userspace.
obj-$(CONFIG_MTD_SWAP)		+= mtdswap.o

obj-y		+= chips/ devices/ tests/

obj-$(CONFIG_MTD_UBI)		+= ubi/
