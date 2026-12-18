/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 *
 * OB1203 driver against the real part on the CK-RA6M5, including the INT
 * line on P403.
 */

#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/drivers/sensor/ob1203.h>
#include <zephyr/kernel.h>
#include <zephyr/ztest.h>

static const struct device *const dev = DEVICE_DT_GET(DT_NODELABEL(ob1203));

static K_SEM_DEFINE(drdy_sem, 0, 1);

static void drdy_handler(const struct device *sensor, const struct sensor_trigger *trig)
{
	ARG_UNUSED(sensor);
	ARG_UNUSED(trig);

	k_sem_give(&drdy_sem);
}

ZTEST(ck_ra6m5_ob1203, test_ready)
{
	zassert_true(device_is_ready(dev));
}

ZTEST(ck_ra6m5_ob1203, test_light)
{
	struct sensor_value lux;
	struct sensor_value green;

	/* Default LS conversion is 100 ms; wait for a fresh sample */
	k_msleep(250);

	zassert_ok(sensor_sample_fetch(dev));
	zassert_ok(sensor_channel_get(dev, SENSOR_CHAN_LIGHT, &lux));
	zassert_ok(sensor_channel_get(dev, (enum sensor_channel)SENSOR_CHAN_OB1203_GREEN_RAW,
				      &green));

	TC_PRINT("light: %d.%06d lux (green %d counts)\n", lux.val1, lux.val2, green.val1);

	/* A lit room gives counts; a dead sensor reads 0 */
	zassert_true(green.val1 > 0, "no light counts");
	zassert_true((lux.val1 >= 0) && (lux.val1 < 150000));
}

ZTEST(ck_ra6m5_ob1203, test_proximity)
{
	struct sensor_value ps;

	zassert_ok(sensor_sample_fetch_chan(dev, SENSOR_CHAN_PROX));
	zassert_ok(sensor_channel_get(dev, SENSOR_CHAN_PROX, &ps));

	TC_PRINT("proximity: %d counts\n", ps.val1);
	zassert_true((ps.val1 >= 0) && (ps.val1 <= 0xFFFF));
}

ZTEST(ck_ra6m5_ob1203, test_data_ready_interrupt)
{
	struct sensor_trigger trig = {
		.type = SENSOR_TRIG_DATA_READY,
		.chan = SENSOR_CHAN_PROX,
	};

	/* Default PS period is 100 ms, so 1 s gives about ten interrupts */
	zassert_ok(sensor_trigger_set(dev, &trig, drdy_handler));

	for (int i = 0; i < 5; i++) {
		zassert_ok(k_sem_take(&drdy_sem, K_MSEC(1000)), "no INT on P403 (sample %d)", i);
	}

	zassert_ok(sensor_trigger_set(dev, &trig, NULL));
}

ZTEST_SUITE(ck_ra6m5_ob1203, NULL, NULL, NULL, NULL, NULL);
