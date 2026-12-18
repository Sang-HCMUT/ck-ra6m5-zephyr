/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 *
 * Prints OB1203 light and proximity readings as CSV on the console, one line
 * per proximity data-ready interrupt (or every 100 ms without triggers).
 */

#include <stdio.h>

#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/drivers/sensor/ob1203.h>
#include <zephyr/kernel.h>

static K_SEM_DEFINE(drdy_sem, 0, 1);

static void drdy_handler(const struct device *dev, const struct sensor_trigger *trig)
{
	ARG_UNUSED(dev);
	ARG_UNUSED(trig);

	k_sem_give(&drdy_sem);
}

int main(void)
{
	const struct device *const dev = DEVICE_DT_GET_ONE(renesas_ob1203);
	struct sensor_trigger trig = {
		.type = SENSOR_TRIG_DATA_READY,
		.chan = SENSOR_CHAN_PROX,
	};
	bool use_trigger;

	if (!device_is_ready(dev)) {
		printf("%s not ready\n", dev->name);
		return 0;
	}

	use_trigger = IS_ENABLED(CONFIG_OB1203_TRIGGER) &&
		      (sensor_trigger_set(dev, &trig, drdy_handler) == 0);

	printf("t_ms,lux,green,prox\n");

	while (true) {
		struct sensor_value lux;
		struct sensor_value green;
		struct sensor_value prox;

		if (use_trigger) {
			(void)k_sem_take(&drdy_sem, K_MSEC(500));
		} else {
			k_msleep(100);
		}

		if (sensor_sample_fetch(dev) != 0) {
			printf("fetch failed\n");
			continue;
		}

		(void)sensor_channel_get(dev, SENSOR_CHAN_LIGHT, &lux);
		(void)sensor_channel_get(dev, (enum sensor_channel)SENSOR_CHAN_OB1203_GREEN_RAW,
					 &green);
		(void)sensor_channel_get(dev, SENSOR_CHAN_PROX, &prox);

		printf("%u,%.3f,%d,%d\n", k_uptime_get_32(), sensor_value_to_double(&lux),
		       green.val1, prox.val1);
	}

	return 0;
}
