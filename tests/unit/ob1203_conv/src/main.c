/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#include <errno.h>
#include <stdint.h>

#include <zephyr/ztest.h>

#include "ob1203_conv.h"

/* Green-channel coefficient derived from the datasheet Table 4 example */
#define LUX_COEFF 48676U

/* Datasheet Table 4: 5 klx of 3050 K LED light, 18 bit (code 2) */
#define EXAMPLE_MICRO_LUX 5000000000ULL /* 5000 lux */
#define EXAMPLE_TOLERANCE 10000ULL      /* 0.01 lux */
#define RES_CODE_18_BIT   2U
#define RES_CODE_16_BIT   4U
#define RES_CODE_13_BIT   5U
#define GAIN_CODE_1       0U
#define GAIN_CODE_3       1U
#define GAIN_CODE_6       2U

static void assert_near(uint64_t actual, uint64_t expected, uint64_t tolerance)
{
	uint64_t diff = (actual > expected) ? (actual - expected) : (expected - actual);

	zassert_true(diff <= tolerance, "got %llu, expected %llu", actual, expected);
}

ZTEST(ob1203_conv, test_ls_raw_assembly)
{
	const uint8_t buf[3] = {0x34U, 0x12U, 0x05U};

	zassert_equal(ob1203_ls_raw_get(buf), 0x51234U);
}

ZTEST(ob1203_conv, test_ls_raw_ignores_upper_nibble)
{
	/* Bits 7:4 of *_DATA_2 are not part of the result (datasheet 8.2.4) */
	const uint8_t buf[3] = {0xFFU, 0xFFU, 0xFFU};

	zassert_equal(ob1203_ls_raw_get(buf), OB1203_LS_RAW_MAX);
}

ZTEST(ob1203_conv, test_ps_raw_little_endian)
{
	const uint8_t buf[2] = {0xEFU, 0xBEU};

	zassert_equal(ob1203_ps_raw_get(buf), 0xBEEFU);
}

ZTEST(ob1203_conv, test_datasheet_example_all_gains)
{
	/* Table 4 green sensitivity: G1 4280, G3 12840, G6 25680 counts */
	static const struct {
		uint32_t raw;
		uint8_t gain_code;
	} cases[] = {
		{4280U, GAIN_CODE_1},
		{12840U, GAIN_CODE_3},
		{25680U, GAIN_CODE_6},
	};
	uint64_t micro_lux;

	for (size_t i = 0; i < ARRAY_SIZE(cases); i++) {
		zassert_equal(ob1203_ls_raw_to_micro_lux(cases[i].raw, cases[i].gain_code,
							 RES_CODE_18_BIT, LUX_COEFF, &micro_lux),
			      0);
		assert_near(micro_lux, EXAMPLE_MICRO_LUX, EXAMPLE_TOLERANCE);
	}
}

ZTEST(ob1203_conv, test_resolution_scaling)
{
	uint64_t at_18_bit;
	uint64_t at_16_bit;
	uint64_t at_13_bit;

	/* The same light gives 1/4 the counts at 16 bit and 1/32 at 13 bit */
	zassert_equal(ob1203_ls_raw_to_micro_lux(4280U, GAIN_CODE_1, RES_CODE_18_BIT, LUX_COEFF,
						 &at_18_bit),
		      0);
	zassert_equal(ob1203_ls_raw_to_micro_lux(1070U, GAIN_CODE_1, RES_CODE_16_BIT, LUX_COEFF,
						 &at_16_bit),
		      0);
	zassert_equal(ob1203_ls_raw_to_micro_lux(4280U / 32U, GAIN_CODE_1, RES_CODE_13_BIT,
						 LUX_COEFF, &at_13_bit),
		      0);

	zassert_equal(at_18_bit, at_16_bit);
	/* 4280 / 32 truncates to 133, so allow one 13 bit count of error */
	assert_near(at_13_bit, at_18_bit, 6ULL * 128ULL * LUX_COEFF);
}

ZTEST(ob1203_conv, test_zero_counts)
{
	uint64_t micro_lux = 1U;

	zassert_equal(
		ob1203_ls_raw_to_micro_lux(0U, GAIN_CODE_1, RES_CODE_13_BIT, LUX_COEFF, &micro_lux),
		0);
	zassert_equal(micro_lux, 0U);
}

ZTEST(ob1203_conv, test_full_scale_does_not_overflow)
{
	uint64_t micro_lux;
	const uint64_t expected = ((uint64_t)OB1203_LS_RAW_MAX * 6U * 128U) * UINT32_MAX;

	zassert_equal(ob1203_ls_raw_to_micro_lux(OB1203_LS_RAW_MAX, GAIN_CODE_1, RES_CODE_13_BIT,
						 UINT32_MAX, &micro_lux),
		      0);
	zassert_equal(micro_lux, expected);
}

ZTEST(ob1203_conv, test_invalid_arguments)
{
	uint64_t micro_lux;

	zassert_equal(ob1203_ls_raw_to_micro_lux(1U, OB1203_LS_GAIN_CODE_MAX + 1U, 0U, LUX_COEFF,
						 &micro_lux),
		      -EINVAL);
	zassert_equal(ob1203_ls_raw_to_micro_lux(1U, 0U, OB1203_LS_RES_CODE_MAX + 1U, LUX_COEFF,
						 &micro_lux),
		      -EINVAL);
	zassert_equal(
		ob1203_ls_raw_to_micro_lux(OB1203_LS_RAW_MAX + 1U, 0U, 0U, LUX_COEFF, &micro_lux),
		-EINVAL);
	zassert_equal(ob1203_ls_raw_to_micro_lux(1U, 0U, 0U, LUX_COEFF, NULL), -EINVAL);
}

/* Real value of a Q31 number, in micro-units */
static int64_t q31_to_micro(int32_t value, int8_t shift)
{
	return ((int64_t)value * 1000000LL) / (1LL << (31 - shift));
}

ZTEST(ob1203_conv, test_q31_zero)
{
	int32_t value = 1;
	int8_t shift = 1;

	zassert_equal(ob1203_micro_to_q31(0U, &value, &shift), 0);
	zassert_equal(value, 0);
	zassert_equal(shift, 0);
}

ZTEST(ob1203_conv, test_q31_exact_values)
{
	int32_t value;
	int8_t shift;

	/* 0.5: no integer part, so shift 0 and value 2^30 */
	zassert_equal(ob1203_micro_to_q31(500000U, &value, &shift), 0);
	zassert_equal(shift, 0);
	zassert_equal(value, 1 << 30);

	/* 1.0: one integer bit */
	zassert_equal(ob1203_micro_to_q31(1000000U, &value, &shift), 0);
	zassert_equal(shift, 1);
	zassert_equal(value, 1 << 30);

	/* 5000.5 lux: 13 integer bits, 5000.5 * 2^18 */
	zassert_equal(ob1203_micro_to_q31(5000500000ULL, &value, &shift), 0);
	zassert_equal(shift, 13);
	zassert_equal(value, 1310851072);
}

ZTEST(ob1203_conv, test_q31_round_trip)
{
	static const uint64_t cases[] = {
		1U, 999999U, 4999998720ULL, 65535000000ULL, 1048575000000ULL, 39088009574400ULL,
	};
	int32_t value;
	int8_t shift;

	for (size_t i = 0; i < ARRAY_SIZE(cases); i++) {
		int64_t back;
		int64_t step;

		zassert_equal(ob1203_micro_to_q31(cases[i], &value, &shift), 0);
		zassert_true(value >= 0);

		/* Error below one Q31 step, plus one micro-unit of rounding */
		back = q31_to_micro(value, shift);
		step = q31_to_micro(1, shift) + 1;
		zassert_true(((int64_t)cases[i] - back) >= 0);
		zassert_true(((int64_t)cases[i] - back) <= step, "case %u: %lld vs %llu",
			     (unsigned int)i, back, cases[i]);
	}
}

ZTEST(ob1203_conv, test_q31_limits)
{
	int32_t value;
	int8_t shift;

	/* Largest integer part that fits: 2^31 - 1 */
	zassert_equal(ob1203_micro_to_q31(2147483647ULL * 1000000ULL, &value, &shift), 0);
	zassert_equal(shift, 31);
	zassert_equal(value, INT32_MAX);

	zassert_equal(ob1203_micro_to_q31(2147483648ULL * 1000000ULL, &value, &shift), -ERANGE);
	zassert_equal(ob1203_micro_to_q31(1U, NULL, &shift), -EINVAL);
	zassert_equal(ob1203_micro_to_q31(1U, &value, NULL), -EINVAL);
}

ZTEST_SUITE(ob1203_conv, NULL, NULL, NULL, NULL, NULL);
