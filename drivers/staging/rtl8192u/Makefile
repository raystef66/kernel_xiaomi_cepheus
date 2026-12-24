# SPDX-License-Identifier: GPL-2.0
NIC_SELECT = RTL8192U

ccflags-y := -std=gnu89
ccflags-y += -O2

ccflags-y += -DCONFIG_FORCE_HARD_FLOAT=y
ccflags-y += -DJACKSON_NEW_8187 -DJACKSON_NEW_RX
ccflags-y += -DTHOMAS_BEACON -DTHOMAS_TASKLET -DTHOMAS_SKB -DTHOMAS_TURBO
ccflags-y += -Idrivers/staging/rtl8192u/ieee80211
