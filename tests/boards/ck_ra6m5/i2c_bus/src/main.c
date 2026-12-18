/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 *
 * Checks the on-board sensor bus of the CK-RA6M5: every part on I2C0 answers
 * at its schematic address, and the parts with in-tree drivers give
 * plausible readings.
 */

#include <zephyr/device.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/ztest.h>

static const struct device *const i2c = DEVICE_DT_GET(DT_NODELABEL(iic0));

static bool i2c_probe(uint16_t addr)
{
	uint8_t byte;

	return i2c_read(i2c, &byte, 1, addr) == 0;
}

ZTEST(ck_ra6m5_i2c, test_bus_ready)
{
	zassert_true(device_is_ready(i2c));
}

ZTEST(ck_ra6m5_i2c, test_all_parts_ack)
{
	/* Schematic sheets 12 to 14 */
	static const struct {
		uint16_t addr;
		const char *name;
	} parts[] = {
		{0x32, "ZMOD4410"}, {0x33, "ZMOD4510"},  {0x44, "HS3001"},
		{0x53, "OB1203"},   {0x63, "ICP-10101"}, {0x68, "ICM-20948"},
	};
	int missing = 0;

	for (size_t i = 0; i < ARRAY_SIZE(parts); i++) {
		bool ack = i2c_probe(parts[i].addr);

		TC_PRINT("0x%02x %-10s %s\n", parts[i].addr, parts[i].name,
			 ack ? "ACK" : "NO ACK");
		if (!ack) {
			missing++;
		}
	}

	zassert_equal(missing, 0, "%d part(s) did not answer", missing);
}

ZTEST(ck_ra6m5_i2c, test_empty_address_nacks)
{
	/* Nothing is fitted at 0x10; a bus that ACKs everything is broken */
	zassert_false(i2c_probe(0x10));
}

ZTEST(ck_ra6m5_i2c, test_hs3001_reading)
{
	const struct device *dev = DEVICE_DT_GET(DT_NODELABEL(hs3001));
	struct sensor_value temp;
	struct sensor_value hum;

	zassert_true(device_is_ready(dev));
	zassert_ok(sensor_sample_fetch(dev));
	zassert_ok(sensor_channel_get(dev, SENSOR_CHAN_AMBIENT_TEMP, &temp));
	zassert_ok(sensor_channel_get(dev, SENSOR_CHAN_HUMIDITY, &hum));

	TC_PRINT("HS3001: %d.%06d C, %d.%06d %%RH\n", temp.val1, temp.val2, hum.val1, hum.val2);

	/* Bench conditions */
	zassert_true((temp.val1 >= 0) && (temp.val1 <= 50));
	zassert_true((hum.val1 >= 0) && (hum.val1 <= 100));
}

ZTEST(ck_ra6m5_i2c, test_icp10101_reading)
{
	const struct device *dev = DEVICE_DT_GET(DT_NODELABEL(icp10101));
	struct sensor_value press;

	zassert_true(device_is_ready(dev));
	zassert_ok(sensor_sample_fetch(dev));
	zassert_ok(sensor_channel_get(dev, SENSOR_CHAN_PRESS, &press));

	TC_PRINT("ICP-10101: %d.%06d kPa\n", press.val1, press.val2);

	/* Sea level to about 2000 m */
	zassert_true((press.val1 >= 75) && (press.val1 <= 110));
}

ZTEST_SUITE(ck_ra6m5_i2c, NULL, NULL, NULL, NULL, NULL);
