# SPDX-License-Identifier: GPL-2.0
# Samsung's driver for the sensor hub in the BCM4773, set up as on the Galaxy S9
obj-$(CONFIG_SENSORS_SSP_BCM477X) += ssp-bbd.o

ssp-bbd-y := sensors_core.o ssp_dev.o ssp_bbd.o ssp_i2c.o ssp_data.o ssp_sysfs.o \
	ssp_firmware.o ssp_debug.o ssp_dump.o ssp_iio.o ssp_iio_ring.o \
	ssp_sensorhub.o ssp_misc.o ssp_motorcallback.o \
	factory/mcu_bcm4774.o factory/accel_lsm6dsl.o factory/gyro_lsm6dsl.o \
	factory/magnetic_common.o factory/light_tmg399x.o factory/light_colorid.o \
	factory/prox_autocal_ams.o factory/pressure_lps22h.o \
	factory/barcode_emul_tmg3992.o factory/thermistor.o

# the sensor HAL is that of the Android 10 firmware
ccflags-y += -DANDROID_VERSION=100000

# the parts and features of this phone
ssp-options := SENSORS_SSP SENSORS_SSP_BBD SENSORS_SYSFS SENSORS_SSP_LSM6DSL \
	SENSORS_SSP_MAGNETIC_COMMON SENSORS_SSP_LPS22H SENSORS_SSP_SENSORHUB \
	SENSORS_SSP_MOBEAM SENSORS_SSP_TMD4906 SENSORS_SSP_PROX_AUTOCAL_AMS \
	SENSORS_SSP_LIGHT_REPORT_LUX SENSORS_SSP_LIGHT_COLORID \
	SENSORS_SSP_IRDATA_FOR_CAMERA SENSORS_MULTIPLE_GLASS_TYPE \
	SENSORS_SSP_INTERRUPT_GYRO_SENSOR SENSORS_SSP_HIFI_BATCHING SENSORS_SSP_STAR \
	SSP_MOTOR_CALLBACK SENSORS_SSP_THERMISTOR SSP_SUPPORT_MAGNETIC_OVERFLOW
# the source is kept close to Samsung's
ccflags-y += -Wno-missing-prototypes -Wno-missing-declarations
ccflags-y += $(foreach o,$(ssp-options),-DCONFIG_$(o)=1)
