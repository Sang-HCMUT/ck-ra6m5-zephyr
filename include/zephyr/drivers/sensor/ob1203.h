/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief Extended public API for the Renesas OB1203 sensor
 */

#ifndef ZEPHYR_INCLUDE_DRIVERS_SENSOR_OB1203_H_
#define ZEPHYR_INCLUDE_DRIVERS_SENSOR_OB1203_H_

#include <zephyr/drivers/sensor.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Custom channels of the OB1203 light sensor, raw ADC counts (20 bit max). */
enum sensor_channel_ob1203 {
	/** Clear channel, raw counts. */
	SENSOR_CHAN_OB1203_CLEAR_RAW = SENSOR_CHAN_PRIV_START,
	/** Green (LS) channel, raw counts. */
	SENSOR_CHAN_OB1203_GREEN_RAW,
	/** Temperature compensation channel, raw counts. */
	SENSOR_CHAN_OB1203_COMP_RAW,
};

#ifdef __cplusplus
}
#endif

#endif /* ZEPHYR_INCLUDE_DRIVERS_SENSOR_OB1203_H_ */
