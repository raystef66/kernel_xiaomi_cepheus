# SPDX-License-Identifier: GPL-2.0
#
# Makefile for the kernel character device drivers.
#

obj-y				+= mem.o random.o
obj-$(CONFIG_TTY_PRINTK)	+= ttyprintk.o
obj-y				+= misc.o
obj-$(CONFIG_VIRTIO_CONSOLE)	+= virtio_console.o
obj-$(CONFIG_RAW_DRIVER)	+= raw.o
obj-$(CONFIG_MSM_SMD_PKT)       += msm_smd_pkt.o

obj-$(CONFIG_PRINTER)		+= lp.o

obj-$(CONFIG_APM_EMULATION)	+= apm-emulation.o

obj-$(CONFIG_DTLK)		+= dtlk.o
obj-$(CONFIG_APPLICOM)		+= applicom.o
obj-$(CONFIG_HPET)		+= hpet.o
obj-$(CONFIG_HW_RANDOM)		+= hw_random/
obj-$(CONFIG_PPDEV)		+= ppdev.o

obj-y				+= agp/
obj-$(CONFIG_PCMCIA)		+= pcmcia/

obj-$(CONFIG_TCG_TPM)		+= tpm/

obj-$(CONFIG_XILLYBUS)		+= xillybus/
obj-$(CONFIG_DIAG_CHAR)		+= diag/
obj-$(CONFIG_MSM_ADSPRPC)	+= adsprpc.o
ifdef CONFIG_COMPAT
  obj-$(CONFIG_MSM_ADSPRPC)	+= adsprpc_compat.o
endif
obj-$(CONFIG_VIRTIO_FASTRPC)	+= virtio_fastrpc.o
ifdef CONFIG_COMPAT
  obj-$(CONFIG_VIRTIO_FASTRPC)	+= adsprpc_compat.o
endif
obj-$(CONFIG_MSM_FASTCVPD)	+= fastcvpd.o
obj-$(CONFIG_MSM_RDBG)		+= rdbg.o
obj-$(CONFIG_OKL4_PIPE)		+= okl4_pipe.o
CFLAGS_okl4_pipe.o			+= -Werror
obj-$(CONFIG_VSERVICES_SERIAL)		+= vservices_serial.o
CFLAGS_vservices_serial.o	+= -Werror
obj-$(CONFIG_VSERVICES_SERIAL_CLIENT)	+= vs_serial_client.o
CFLAGS_vs_serial_client.o	 += -Werror
obj-$(CONFIG_VSERVICES_SERIAL_SERVER)	+= vs_serial_server.o
CFLAGS_vs_serial_server.o	+= -Werror
