/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 *
 * Read path through the asynchronous sensor API (sensor_read() and the
 * driver decoder), on the I2C emulator.
 */

#include <errno.h>

#include <zephyr/device.h>
#include <zephyr/drivers/emul.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/drivers/sensor/ob1203.h>
#include <zephyr/rtio/rtio.h>
#include <zephyr/ztest.h>

#include "ob1203.h"
#include "ob1203_emul.h"

#define OB1203_NODE DT_NODELABEL(ob1203)

static const struct device *const dev = DEVICE_DT_GET(OB1203_NODE);
static const struct emul *const emul = EMUL_DT_GET(OB1203_NODE);

SENSOR_DT_READ_IODEV(iodev_all, OB1203_NODE, {SENSOR_CHAN_LIGHT, 0}, {SENSOR_CHAN_PROX, 0},
		     {(enum sensor_channel)SENSOR_CHAN_OB1203_GREEN_RAW, 0});
SENSOR_DT_READ_IODEV(iodev_prox, OB1203_NODE, {SENSOR_CHAN_PROX, 0});
RTIO_DEFINE(ctx, 1, 1);

static uint8_t buf[sizeof(struct ob1203_encoded_data)] __aligned(8);

/* Real value of a Q31 number, in micro-units */
static int64_t q31_to_micro(const struct sensor_q31_data *data)
{
	return ((int64_t)data->readings[0].value * 1000000LL) / (1LL << (31 - data->shift));
}

static int decode_one(enum sensor_channel chan, struct sensor_q31_data *out)
{
	const struct sensor_decoder_api *decoder;
	struct sensor_chan_spec spec = {.chan_type = chan, .chan_idx = 0};
	uint32_t fit = 0U;
	int ret;

	ret = sensor_get_decoder(dev, &decoder);
	if (ret != 0) {
		return ret;
	}

	return decoder->decode(buf, spec, &fit, 1, out);
}

static void before(void *fixture)
{
	ARG_UNUSED(fixture);

	ob1203_emul_set_nack(emul, false);
}

ZTEST(ob1203_async, test_read_light_and_prox)
{
	struct sensor_q31_data out;

	/* Datasheet Table 4 example: 5000 lux */
	ob1203_emul_set_ls(emul, 4280U, 9160U, 100U);
	ob1203_emul_set_ps(emul, 0xBEEFU);

	zassert_ok(sensor_read(&iodev_all, &ctx, buf, sizeof(buf)));

	zassert_equal(decode_one(SENSOR_CHAN_LIGHT, &out), 1);
	zassert_equal(out.header.reading_count, 1);
	zassert_within(q31_to_micro(&out), 5000000000LL, 10000LL);

	zassert_equal(decode_one(SENSOR_CHAN_PROX, &out), 1);
	zassert_within(q31_to_micro(&out), 0xBEEF * 1000000LL, 1LL);

	zassert_equal(decode_one((enum sensor_channel)SENSOR_CHAN_OB1203_GREEN_RAW, &out), 1);
	zassert_within(q31_to_micro(&out), 4280 * 1000000LL, 1LL);
}

ZTEST(ob1203_async, test_frame_count)
{
	const struct sensor_decoder_api *decoder;
	struct sensor_chan_spec light = {.chan_type = SENSOR_CHAN_LIGHT, .chan_idx = 0};
	struct sensor_chan_spec prox = {.chan_type = SENSOR_CHAN_PROX, .chan_idx = 0};
	struct sensor_chan_spec prox1 = {.chan_type = SENSOR_CHAN_PROX, .chan_idx = 1};
	uint16_t count = 0U;

	zassert_ok(sensor_read(&iodev_prox, &ctx, buf, sizeof(buf)));
	zassert_ok(sensor_get_decoder(dev, &decoder));

	zassert_ok(decoder->get_frame_count(buf, prox, &count));
	zassert_equal(count, 1U);

	/* Not requested in this read, and no second proximity channel */
	zassert_equal(decoder->get_frame_count(buf, light, &count), -ENOTSUP);
	zassert_equal(decoder->get_frame_count(buf, prox1, &count), -ENOTSUP);
}

ZTEST(ob1203_async, test_decode_not_requested)
{
	struct sensor_q31_data out;

	zassert_ok(sensor_read(&iodev_prox, &ctx, buf, sizeof(buf)));
	zassert_equal(decode_one(SENSOR_CHAN_LIGHT, &out), -ENOTSUP);
	zassert_equal(decode_one(SENSOR_CHAN_AMBIENT_TEMP, &out), -ENOTSUP);
}

ZTEST(ob1203_async, test_read_bus_error)
{
	ob1203_emul_set_nack(emul, true);
	zassert_equal(sensor_read(&iodev_all, &ctx, buf, sizeof(buf)), -EIO);
}

ZTEST_SUITE(ob1203_async, NULL, NULL, before, NULL, NULL);
