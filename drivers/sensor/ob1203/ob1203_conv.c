/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#include <errno.h>
#include <stddef.h>

#include "ob1203_conv.h"

uint32_t ob1203_ls_raw_get(const uint8_t buf[3])
{
	/* Bits 3:0 of *_DATA_2 hold bits 19:16 (datasheet 8.2.4) */
	return (uint32_t)buf[0] | ((uint32_t)buf[1] << 8) | (((uint32_t)buf[2] & 0x0FU) << 16);
}

uint16_t ob1203_ps_raw_get(const uint8_t buf[2])
{
	return (uint16_t)((uint16_t)buf[0] | ((uint16_t)buf[1] << 8));
}

int ob1203_ls_raw_to_micro_lux(uint32_t raw, uint8_t gain_code, uint8_t res_code,
			       uint32_t lux_coeff, uint64_t *micro_lux)
{
	/* 6 / gain for gain 1, 3, 6 (datasheet equation 2) */
	static const uint8_t gain_scale[OB1203_LS_GAIN_CODE_MAX + 1U] = {6U, 2U, 1U};
	/* 20 - resolution for 20, 19, 18, 17, 16, 13 bit (datasheet equation 3) */
	static const uint8_t res_shift[OB1203_LS_RES_CODE_MAX + 1U] = {0U, 1U, 2U, 3U, 4U, 7U};
	uint64_t scaled;

	if ((micro_lux == NULL) || (gain_code > OB1203_LS_GAIN_CODE_MAX) ||
	    (res_code > OB1203_LS_RES_CODE_MAX) || (raw > OB1203_LS_RAW_MAX)) {
		return -EINVAL;
	}

	/* At most 2^20 * 6 * 2^7 < 2^30, times a 32 bit coefficient fits in 64 bit */
	scaled = ((uint64_t)raw * gain_scale[gain_code]) << res_shift[res_code];
	*micro_lux = scaled * lux_coeff;

	return 0;
}
