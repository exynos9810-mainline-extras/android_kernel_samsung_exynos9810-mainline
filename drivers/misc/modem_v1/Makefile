# SPDX-License-Identifier: GPL-2.0-only

ccflags-y += -I$(src) -DCONFIG_OPTION_REGION=\"eur_open\"

obj-$(CONFIG_SEC_SIPC_MODEM_IF) += modem_main.o modem_variation.o \
				   modem_io_device.o modem_utils.o \
				   modem_dump.o link_device_shmem.o \
				   link_device_memory_snapshot.o \
				   link_device_memory_flow_control.o \
				   link_device_memory_debug.o \
				   link_device_memory_sbd.o modem_notifier.o \
				   modem_ctrl_ss310ap.o
