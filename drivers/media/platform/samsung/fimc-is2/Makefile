# SPDX-License-Identifier: GPL-2.0
#
# Samsung Exynos 9810 FIMC-IS2 camera subsystem, ported from the Samsung 4.9 driver.
# Only the configuration of the Galaxy S9/S9+ is kept (ISP v6.0.0, direct IS control).

ccflags-y += -I$(src) -I$(src)/include -I$(src)/interface -I$(src)/hardware \
	     -I$(src)/hardware/api -I$(src)/vendor -I$(src)/vendor/mcd \
	     -I$(src)/vendor/mcd/preprocessor -I$(src)/sensor -I$(src)/sensor/csi \
	     -I$(src)/sensor/module_framework -I$(src)/ischain/fimc-is-v6_0_0

# vendor code: prototypes of its private entry points live in the .c files that use them
ccflags-y += -Wno-missing-prototypes -Wno-cast-function-type-strict
# register field tables shift by the sentinel of an absent field in branches that never run
ccflags-y += -Wno-shift-count-negative -Wno-shift-count-overflow
ccflags-y += -include $(src)/include/fimc-is-compat.h

obj-$(CONFIG_VIDEO_EXYNOS9810_FIMC_IS2) += fimc-is.o

fimc-is-y := \
	fimc-is-binary.o \
	fimc-is-compat.o \
	fimc-is-clk-gate.o \
	fimc-is-core.o \
	fimc-is-debug.o \
	fimc-is-device-csi_v4.o \
	fimc-is-device-ischain.o \
	fimc-is-device-sensor_v2.o \
	fimc-is-devicemgr.o \
	fimc-is-dt.o \
	fimc-is-dvfs.o \
	fimc-is-framemgr.o \
	fimc-is-groupmgr.o \
	fimc-is-i2c-config.o \
	fimc-is-interface-wrap.o \
	fimc-is-mem.o \
	fimc-is-pipe.o \
	fimc-is-resourcemgr.o \
	fimc-is-spi.o \
	fimc-is-subdev-ctrl.o \
	fimc-is-time.o \
	fimc-is-video.o \
	fimc-is-video-3aa.o \
	fimc-is-video-3aac.o \
	fimc-is-video-3aap.o \
	fimc-is-video-dcp.o \
	fimc-is-video-dcpc.o \
	fimc-is-video-dcps.o \
	fimc-is-video-dis.o \
	fimc-is-video-disc.o \
	fimc-is-video-isp.o \
	fimc-is-video-ispc.o \
	fimc-is-video-ispp.o \
	fimc-is-video-mcs.o \
	fimc-is-video-mcsp.o \
	fimc-is-video-sensor.o \
	fimc-is-video-ssvc0.o \
	fimc-is-video-ssvc1.o \
	fimc-is-video-ssvc2.o \
	fimc-is-video-ssvc3.o \
	fimc-is-video-vra.o \
	hardware/api/fimc-is-hw-api-common.o \
	hardware/api/fimc-is-hw-api-mcscaler-v4_0.o \
	hardware/api/fimc-is-hw-api-vra.o \
	hardware/fimc-is-hw-3aa.o \
	hardware/fimc-is-hw-control.o \
	hardware/fimc-is-hw-dcp.o \
	hardware/fimc-is-hw-dm.o \
	hardware/fimc-is-hw-isp.o \
	hardware/fimc-is-hw-mcscaler-v2.o \
	hardware/fimc-is-hw-tpu.o \
	hardware/fimc-is-hw-vra.o \
	interface/fimc-is-interface-ddk.o \
	interface/fimc-is-interface-ischain.o \
	interface/fimc-is-interface-library.o \
	interface/fimc-is-interface-vra.o \
	ischain/fimc-is-v6_0_0/fimc-is-hw-chain.o \
	ischain/fimc-is-v6_0_0/fimc-is-hw-dvfs.o \
	ischain/fimc-is-v6_0_0/fimc-is-hw-pwr.o \
	ischain/fimc-is-v6_0_0/fimc-is-hw-virtual-otf.o \
	ischain/fimc-is-v6_0_0/fimc-is-subdev-3aa.o \
	ischain/fimc-is-v6_0_0/fimc-is-subdev-3ac.o \
	ischain/fimc-is-v6_0_0/fimc-is-subdev-3ap.o \
	ischain/fimc-is-v6_0_0/fimc-is-subdev-dcp.o \
	ischain/fimc-is-v6_0_0/fimc-is-subdev-dcxc.o \
	ischain/fimc-is-v6_0_0/fimc-is-subdev-dcxs.o \
	ischain/fimc-is-v6_0_0/fimc-is-subdev-isp.o \
	ischain/fimc-is-v6_0_0/fimc-is-subdev-ixc.o \
	ischain/fimc-is-v6_0_0/fimc-is-subdev-ixp.o \
	ischain/fimc-is-v6_0_0/fimc-is-subdev-mcs.o \
	ischain/fimc-is-v6_0_0/fimc-is-subdev-mcsp.o \
	ischain/fimc-is-v6_0_0/fimc-is-subdev-sensor.o \
	ischain/fimc-is-v6_0_0/fimc-is-subdev-sensor_vc0.o \
	ischain/fimc-is-v6_0_0/fimc-is-subdev-sensor_vc1.o \
	ischain/fimc-is-v6_0_0/fimc-is-subdev-sensor_vc2.o \
	ischain/fimc-is-v6_0_0/fimc-is-subdev-sensor_vc3.o \
	ischain/fimc-is-v6_0_0/fimc-is-subdev-vra.o \
	ischain/fimc-is-v6_0_0/setup-fimc-is.o \
	ischain/fimc-is-v6_0_0/setup-fimc-is-sensor.o \
	ischain/setup-fimc-is-module.o \
	sensor/csi2/fimc-is-hw-csi-v5_1.o \
	sensor/fimc-is-helper-i2c.o \
	sensor/module_framework/actuator/fimc-is-actuator-ak737x.o \
	sensor/module_framework/actuator/fimc-is-helper-actuator-i2c.o \
	sensor/module_framework/aperture/fimc-is-aperture-ak7372.o \
	sensor/module_framework/cis/fimc-is-cis.o \
	sensor/module_framework/cis/fimc-is-cis-2l3.o \
	sensor/module_framework/cis/fimc-is-cis-3h1.o \
	sensor/module_framework/cis/fimc-is-cis-3m3.o \
	sensor/module_framework/fimc-is-control-actuator.o \
	sensor/module_framework/fimc-is-control-sensor.o \
	sensor/module_framework/fimc-is-device-sensor-peri.o \
	sensor/module_framework/fimc-is-interface-actuator.o \
	sensor/module_framework/fimc-is-interface-sensor.o \
	sensor/module_framework/flash/fimc-is-flash-s2mpb02.o \
	sensor/module_framework/modules/fimc-is-device-module-2l3.o \
	sensor/module_framework/modules/fimc-is-device-module-3h1.o \
	sensor/module_framework/modules/fimc-is-device-module-3m3.o \
	sensor/module_framework/modules/fimc-is-device-module-5f1.o \
	sensor/module_framework/modules/fimc-is-device-module-base.o \
	sensor/module_framework/pdp/fimc-is-hw-pdp-v1_0.o \
	sensor/module_framework/pdp/fimc-is-pdp.o \
	vendor/mcd/crc32.o \
	vendor/mcd/fimc-is-device-af.o \
	vendor/mcd/fimc-is-device-eeprom.o \
	vendor/mcd/fimc-is-device-from.o \
	vendor/mcd/fimc-is-device-ois_common.o
fimc-is-$(CONFIG_OIS_USE_RUMBA_S4) += vendor/mcd/fimc-is-device-ois_s4.o
fimc-is-$(CONFIG_OIS_USE_RUMBA_S6) += vendor/mcd/fimc-is-device-ois_s6.o
fimc-is-y += \
	vendor/mcd/fimc-is-sec-define.o \
	vendor/mcd/fimc-is-sysfs.o \
	vendor/mcd/fimc-is-vender.o
