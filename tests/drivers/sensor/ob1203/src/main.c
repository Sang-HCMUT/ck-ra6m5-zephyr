/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#include <errno.h>

#include <zephyr/device.h>
#include <zephyr/drivers/emul.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/gpio/gpio_emul.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/drivers/sensor/ob1203.h>
#include <zephyr/kernel.h>
#include <zephyr/ztest.h>

#include "ob1203.h"
#include "ob1203_emul.h"

#define OB1203_NODE DT_NODELABEL(ob1203)
#define INT_GPIO    GPIO_DT_SPEC_GET(OB1203_NODE, int_gpios)

static const struct device *const dev = DEVICE_DT_GET(OB1203_NODE);
static const struct emul *const emul = EMUL_DT_GET(OB1203_NODE);

static K_SEM_DEFINE(trigger_sem, 0, 1);

static void trigger_handler(const struct device *sensor, const struct sensor_trigger *trig)
{
	ARG_UNUSED(sensor);
	ARG_UNUSED(trig);

	k_sem_give(&trigger_sem);
}

static void pulse_int_pin(void)
{
	const struct gpio_dt_spec int_gpio = INT_GPIO;

	/* INT is active low: high to low is the active edge */
	zassert_ok(gpio_emul_input_set(int_gpio.port, int_gpio.pin, 0));
	zassert_ok(gpio_emul_input_set(int_gpio.port, int_gpio.pin, 1));
}

static void before(void *fixture)
{
	const struct gpio_dt_spec int_gpio = INT_GPIO;

	ARG_UNUSED(fixture);

	ob1203_emul_set_nack(emul, false);
	(void)gpio_emul_input_set(int_gpio.port, int_gpio.pin, 1);
	k_sem_reset(&trigger_sem);
}

ZTEST(ob1203, test_init_resets_and_configures)
{
	zassert_true(device_is_ready(dev));
	zassert_true(ob1203_emul_get_reset_count(emul) >= 1U);

	/* ls-gain 1, 18 bit, 200 ms */
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_LS_GAIN), 0x00U);
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_LS_RES_PERIOD), 0x23U);
	/* ps-led-current 256 */
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_PS_LED_CURR_0), 0x00U);
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_PS_LED_CURR_1), 0x01U);
	/* 16 pulses, fixed bits 010b */
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_PS_CAN_PULSES), 0x22U);
	/* 26 us, 25 ms */
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_PS_PWIDTH_PERIOD), 0x03U);
	/* LS in LS mode and PS in PS mode, both enabled */
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_MAIN_CTRL_0),
		      OB1203_MAIN_CTRL_0_LS_EN);
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_MAIN_CTRL_1),
		      OB1203_MAIN_CTRL_1_PS_EN);
}

ZTEST(ob1203, test_light_lux)
{
	struct sensor_value val;
	int64_t micro_lux;

	/* Datasheet Table 4 example: 4280 counts at gain 1, 18 bit is 5 klx */
	ob1203_emul_set_ls(emul, 4280U, 9160U, 100U);

	zassert_ok(sensor_sample_fetch(dev));
	zassert_ok(sensor_channel_get(dev, SENSOR_CHAN_LIGHT, &val));

	micro_lux = sensor_value_to_micro(&val);
	zassert_within(micro_lux, 5000000000LL, 10000, "lux %d.%06d", val.val1, val.val2);
}

ZTEST(ob1203, test_light_raw_channels)
{
	struct sensor_value val;

	ob1203_emul_set_ls(emul, 0x12345U, 0xFFFFFU, 0x00042U);
	zassert_ok(sensor_sample_fetch_chan(dev, SENSOR_CHAN_LIGHT));

	zassert_ok(sensor_channel_get(dev, (enum sensor_channel)SENSOR_CHAN_OB1203_GREEN_RAW,
				      &val));
	zassert_equal(val.val1, 0x12345);
	zassert_ok(sensor_channel_get(dev, (enum sensor_channel)SENSOR_CHAN_OB1203_CLEAR_RAW,
				      &val));
	zassert_equal(val.val1, 0xFFFFF);
	zassert_ok(sensor_channel_get(dev, (enum sensor_channel)SENSOR_CHAN_OB1203_COMP_RAW,
				      &val));
	zassert_equal(val.val1, 0x42);
}

ZTEST(ob1203, test_proximity)
{
	struct sensor_value val;

	ob1203_emul_set_ps(emul, 0xBEEFU);

	zassert_ok(sensor_sample_fetch_chan(dev, SENSOR_CHAN_PROX));
	zassert_ok(sensor_channel_get(dev, SENSOR_CHAN_PROX, &val));
	zassert_equal(val.val1, 0xBEEF);
	zassert_equal(val.val2, 0);
}

ZTEST(ob1203, test_unsupported_channel)
{
	struct sensor_value val;

	zassert_equal(sensor_sample_fetch_chan(dev, SENSOR_CHAN_AMBIENT_TEMP), -ENOTSUP);
	zassert_equal(sensor_channel_get(dev, SENSOR_CHAN_AMBIENT_TEMP, &val), -ENOTSUP);
}

ZTEST(ob1203, test_fetch_bus_error)
{
	ob1203_emul_set_nack(emul, true);
	zassert_equal(sensor_sample_fetch(dev), -EIO);
}

ZTEST(ob1203, test_thresholds)
{
	struct sensor_value val = {.val1 = 1000};

	zassert_ok(sensor_attr_set(dev, SENSOR_CHAN_PROX, SENSOR_ATTR_UPPER_THRESH, &val));
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_PS_THRES_UP_0), 0xE8U);
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_PS_THRES_UP_0 + 1U), 0x03U);

	val.val1 = 0x12345;
	zassert_ok(sensor_attr_set(dev, SENSOR_CHAN_LIGHT, SENSOR_ATTR_LOWER_THRESH, &val));
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_LS_THRES_LOW_0), 0x45U);
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_LS_THRES_LOW_0 + 1U), 0x23U);
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_LS_THRES_LOW_0 + 2U), 0x01U);
}

ZTEST(ob1203, test_threshold_out_of_range)
{
	struct sensor_value val = {.val1 = 0x10000};

	zassert_equal(sensor_attr_set(dev, SENSOR_CHAN_PROX, SENSOR_ATTR_UPPER_THRESH, &val),
		      -EINVAL);

	val.val1 = -1;
	zassert_equal(sensor_attr_set(dev, SENSOR_CHAN_LIGHT, SENSOR_ATTR_UPPER_THRESH, &val),
		      -EINVAL);

	val.val1 = 0x100000;
	zassert_equal(sensor_attr_set(dev, SENSOR_CHAN_LIGHT, SENSOR_ATTR_UPPER_THRESH, &val),
		      -EINVAL);

	zassert_equal(sensor_attr_set(dev, SENSOR_CHAN_PROX, SENSOR_ATTR_SAMPLING_FREQUENCY, &val),
		      -ENOTSUP);
}

ZTEST(ob1203, test_init_wrong_part)
{
	const struct device *wrong = DEVICE_DT_GET(DT_NODELABEL(ob1203_wrong_part));
	const struct emul *wrong_emul = EMUL_DT_GET(DT_NODELABEL(ob1203_wrong_part));

	/* A different part ACKs but has other reset values */
	ob1203_emul_set_ignore_reset(wrong_emul, true);
	ob1203_emul_set_reg(wrong_emul, OB1203_REG_LS_GAIN, 0x00U);

	zassert_equal(device_init(wrong), -ENODEV);
	zassert_false(device_is_ready(wrong));
}

ZTEST(ob1203, test_init_no_ack)
{
	const struct device *missing = DEVICE_DT_GET(DT_NODELABEL(ob1203_no_ack));
	const struct emul *missing_emul = EMUL_DT_GET(DT_NODELABEL(ob1203_no_ack));

	ob1203_emul_set_nack(missing_emul, true);

	zassert_equal(device_init(missing), -EIO);
	zassert_false(device_is_ready(missing));
}

ZTEST(ob1203, test_trigger_prox_data_ready)
{
	struct sensor_trigger trig = {
		.type = SENSOR_TRIG_DATA_READY,
		.chan = SENSOR_CHAN_PROX,
	};

	Z_TEST_SKIP_IFNDEF(CONFIG_OB1203_TRIGGER);

	zassert_ok(sensor_trigger_set(dev, &trig, trigger_handler));

	/* Upper threshold below lower threshold: interrupt on every sample (7.6.2) */
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_PS_THRES_UP_0), 0x00U);
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_PS_THRES_UP_0 + 1U), 0x00U);
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_PS_THRES_LOW_0), 0xFFU);
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_PS_THRES_LOW_0 + 1U), 0xFFU);
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_INT_PST) & 0x0FU, 0U);
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_INT_CFG_1) &
			      OB1203_INT_CFG_1_PS_INT_EN,
		      OB1203_INT_CFG_1_PS_INT_EN);

	ob1203_emul_set_reg(emul, OB1203_REG_STATUS_1, OB1203_STATUS_1_PS_INT);
	pulse_int_pin();
	zassert_ok(k_sem_take(&trigger_sem, K_MSEC(500)));

	/* The handler reads STATUS_1, which clears the flag like the part does */
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_STATUS_1), 0U);

	zassert_ok(sensor_trigger_set(dev, &trig, NULL));
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_INT_CFG_1) &
			      OB1203_INT_CFG_1_PS_INT_EN,
		      0U);
}

ZTEST(ob1203, test_trigger_light_threshold)
{
	struct sensor_trigger trig = {
		.type = SENSOR_TRIG_THRESHOLD,
		.chan = SENSOR_CHAN_LIGHT,
	};

	Z_TEST_SKIP_IFNDEF(CONFIG_OB1203_TRIGGER);

	zassert_ok(sensor_trigger_set(dev, &trig, trigger_handler));
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_INT_CFG_0), 0x11U);

	/* A PS flag alone must not call the light handler */
	ob1203_emul_set_reg(emul, OB1203_REG_STATUS_1, OB1203_STATUS_1_PS_INT);
	pulse_int_pin();
	zassert_equal(k_sem_take(&trigger_sem, K_MSEC(100)), -EAGAIN);

	ob1203_emul_set_reg(emul, OB1203_REG_STATUS_0, OB1203_STATUS_0_LS_INT);
	pulse_int_pin();
	zassert_ok(k_sem_take(&trigger_sem, K_MSEC(500)));

	zassert_ok(sensor_trigger_set(dev, &trig, NULL));
	zassert_equal(ob1203_emul_get_reg(emul, OB1203_REG_INT_CFG_0) &
			      OB1203_INT_CFG_0_LS_INT_EN,
		      0U);
}

ZTEST(ob1203, test_trigger_unsupported)
{
	struct sensor_trigger trig = {
		.type = SENSOR_TRIG_DATA_READY,
		.chan = SENSOR_CHAN_LIGHT,
	};

	Z_TEST_SKIP_IFNDEF(CONFIG_OB1203_TRIGGER);

	zassert_equal(sensor_trigger_set(dev, &trig, trigger_handler), -ENOTSUP);
}

ZTEST(ob1203, test_trigger_not_built)
{
	struct sensor_trigger trig = {
		.type = SENSOR_TRIG_DATA_READY,
		.chan = SENSOR_CHAN_PROX,
	};

	Z_TEST_SKIP_IFDEF(CONFIG_OB1203_TRIGGER);

	zassert_equal(sensor_trigger_set(dev, &trig, trigger_handler), -ENOSYS);
}

ZTEST_SUITE(ob1203, NULL, NULL, before, NULL, NULL);
