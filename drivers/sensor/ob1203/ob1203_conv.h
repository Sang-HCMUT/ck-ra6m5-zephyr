/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * Data conversions for the OB1203. These functions do not access the bus so
 * that they can be unit tested on their own.
 */

#ifndef ZEPHYR_DRIVERS_SENSOR_OB1203_OB1203_CONV_H_
#define ZEPHYR_DRIVERS_SENSOR_OB1203_OB1203_CONV_H_

#include <stdint.h>

/* LS_GAIN codes 0..2 select gain 1, 3, 6 (datasheet 8.2.19) */
#define OB1203_LS_GAIN_CODE_MAX 2U
/* LS_RES_PERIOD resolution codes 0..5 select 20..16, 13 bit (datasheet 8.2.18) */
#define OB1203_LS_RES_CODE_MAX  5U

/* Light sensor data is 20 bit, LSB aligned (datasheet 8.2.4) */
#define OB1203_LS_RAW_MAX 0xFFFFFU

/**
 * @brief Assemble a light sensor channel from its three data registers.
 *
 * @param buf Register values in address order: *_DATA_0, *_DATA_1, *_DATA_2.
 *
 * @return Raw count, 0 to OB1203_LS_RAW_MAX.
 */
uint32_t ob1203_ls_raw_get(const uint8_t buf[3]);

/**
 * @brief Assemble the proximity reading from PS_DATA_0 and PS_DATA_1.
 *
 * @param buf Register values in address order: PS_DATA_0, PS_DATA_1.
 *
 * @return Raw 16 bit count.
 */
uint16_t ob1203_ps_raw_get(const uint8_t buf[2]);

/**
 * @brief Convert a green channel count to micro-lux.
 *
 * Applies datasheet equations 1 to 3 to the green channel only:
 * lux = (6 / gain) * 2^(20 - resolution) * coefficient * raw.
 *
 * @param raw Green channel raw count.
 * @param gain_code LS_GAIN register code, 0 to OB1203_LS_GAIN_CODE_MAX.
 * @param res_code LS_RES_PERIOD resolution code, 0 to OB1203_LS_RES_CODE_MAX.
 * @param lux_coeff Micro-lux per count at gain 6 and 20 bit.
 * @param micro_lux Result.
 *
 * @retval 0 Success.
 * @retval -EINVAL Invalid gain or resolution code, or raw above OB1203_LS_RAW_MAX.
 */
int ob1203_ls_raw_to_micro_lux(uint32_t raw, uint8_t gain_code, uint8_t res_code,
			       uint32_t lux_coeff, uint64_t *micro_lux);

/**
 * @brief Convert a value in micro-units to a Q31 fixed-point value.
 *
 * Picks the smallest shift that holds the integer part, so that small values
 * keep their resolution. The real value is value * 2^(shift - 31), as in
 * struct sensor_q31_data.
 *
 * @param micro Value in micro-units (for example micro-lux).
 * @param value Q31 mantissa.
 * @param shift Q31 shift, 0 to 31.
 *
 * @retval 0 Success.
 * @retval -ERANGE The integer part does not fit in 31 bits.
 * @retval -EINVAL NULL output pointer.
 */
int ob1203_micro_to_q31(uint64_t micro, int32_t *value, int8_t *shift);

#endif /* ZEPHYR_DRIVERS_SENSOR_OB1203_OB1203_CONV_H_ */
