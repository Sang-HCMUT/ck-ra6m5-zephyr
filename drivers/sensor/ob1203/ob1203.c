/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT renesas_ob1203

#include <errno.h>

#include <zephyr/drivers/sensor/ob1203.h>
#include <zephyr/logging/log.h>
#include <zephyr/pm/device.h>
#include <zephyr/sys/byteorder.h>

#include "ob1203.h"
#include "ob1203_conv.h"

LOG_MODULE_REGISTER(OB1203, CONFIG_SENSOR_LOG_LEVEL);

int ob1203_reg_write(const struct device *dev, uint8_t reg, uint8_t val)
{
	const struct ob1203_config *cfg = dev->config;

	return i2c_reg_write_byte_dt(&cfg->i2c, reg, val);
}

int ob1203_reg_update(const struct device *dev, uint8_t reg, uint8_t mask, uint8_t val)
{
	const struct ob1203_config *cfg = dev->config;

	return i2c_reg_update_byte_dt(&cfg->i2c, reg, mask, val);
}

/* Write a little-endian value spread over consecutive registers */
int ob1203_write_le(const struct device *dev, uint8_t reg, uint32_t val, uint8_t len)
{
	const struct ob1203_config *cfg = dev->config;
	uint8_t buf[4];

	if (len > sizeof(buf)) {
		return -EINVAL;
	}

	sys_put_le32(val, buf);

	return i2c_burst_write_dt(&cfg->i2c, reg, buf, len);
}

int ob1203_read_raw(const struct device *dev, struct ob1203_raw *raw)
{
	const struct ob1203_config *cfg = dev->config;
	uint8_t buf[OB1203_DATA_LEN];
	int ret;

	/* One burst read keeps the PS and LS values of the same cycle together */
	ret = i2c_burst_read_dt(&cfg->i2c, OB1203_REG_PS_DATA_0, buf, sizeof(buf));
	if (ret != 0) {
		LOG_ERR("Data read failed: %d", ret);
		return ret;
	}

	raw->ps = ob1203_ps_raw_get(&buf[OB1203_REG_PS_DATA_0 - OB1203_REG_PS_DATA_0]);
	raw->ls_clear = ob1203_ls_raw_get(&buf[OB1203_REG_LS_CLEAR_DATA_0 - OB1203_REG_PS_DATA_0]);
	raw->ls_green = ob1203_ls_raw_get(&buf[OB1203_REG_LS_GREEN_DATA_0 - OB1203_REG_PS_DATA_0]);
	raw->ls_comp = ob1203_ls_raw_get(&buf[OB1203_REG_COMP_DATA_0 - OB1203_REG_PS_DATA_0]);

	return 0;
}

static int ob1203_sample_fetch(const struct device *dev, enum sensor_channel chan)
{
	struct ob1203_data *data = dev->data;

	if ((chan != SENSOR_CHAN_ALL) && (chan != SENSOR_CHAN_LIGHT) &&
	    (chan != SENSOR_CHAN_PROX)) {
		return -ENOTSUP;
	}

	return ob1203_read_raw(dev, &data->raw);
}

static int ob1203_channel_get(const struct device *dev, enum sensor_channel chan,
			      struct sensor_value *val)
{
	const struct ob1203_config *cfg = dev->config;
	struct ob1203_data *data = dev->data;
	uint64_t micro_lux;
	int ret;

	switch ((int)chan) {
	case SENSOR_CHAN_LIGHT:
		ret = ob1203_ls_raw_to_micro_lux(data->raw.ls_green, cfg->ls_gain, cfg->ls_res,
						 cfg->lux_coeff, &micro_lux);
		if (ret != 0) {
			return ret;
		}
		return sensor_value_from_micro(val, (int64_t)micro_lux);
	case SENSOR_CHAN_PROX:
		val->val1 = data->raw.ps;
		val->val2 = 0;
		break;
	case SENSOR_CHAN_OB1203_CLEAR_RAW:
		val->val1 = (int32_t)data->raw.ls_clear;
		val->val2 = 0;
		break;
	case SENSOR_CHAN_OB1203_GREEN_RAW:
		val->val1 = (int32_t)data->raw.ls_green;
		val->val2 = 0;
		break;
	case SENSOR_CHAN_OB1203_COMP_RAW:
		val->val1 = (int32_t)data->raw.ls_comp;
		val->val2 = 0;
		break;
	default:
		return -ENOTSUP;
	}

	return 0;
}

static int ob1203_attr_set(const struct device *dev, enum sensor_channel chan,
			   enum sensor_attribute attr, const struct sensor_value *val)
{
	struct ob1203_data *data = dev->data;
	bool upper;

	if (attr == SENSOR_ATTR_UPPER_THRESH) {
		upper = true;
	} else if (attr == SENSOR_ATTR_LOWER_THRESH) {
		upper = false;
	} else {
		return -ENOTSUP;
	}

	/* Thresholds are raw counts of the green (LS) or PS channel */
	if (chan == SENSOR_CHAN_LIGHT) {
		if ((val->val1 < 0) || ((uint32_t)val->val1 > OB1203_LS_THRES_MAX)) {
			return -EINVAL;
		}
		return ob1203_write_le(dev,
				       upper ? OB1203_REG_LS_THRES_UP_0 : OB1203_REG_LS_THRES_LOW_0,
				       (uint32_t)val->val1, 3U);
	}

	if (chan == SENSOR_CHAN_PROX) {
		if ((val->val1 < 0) || ((uint32_t)val->val1 > OB1203_PS_THRES_MAX)) {
			return -EINVAL;
		}
		if (upper) {
			data->ps_thres_up = (uint16_t)val->val1;
		} else {
			data->ps_thres_low = (uint16_t)val->val1;
		}
		return ob1203_write_le(dev,
				       upper ? OB1203_REG_PS_THRES_UP_0 : OB1203_REG_PS_THRES_LOW_0,
				       (uint32_t)val->val1, 2U);
	}

	return -ENOTSUP;
}

static DEVICE_API(sensor, ob1203_api) = {
	.sample_fetch = ob1203_sample_fetch,
	.channel_get = ob1203_channel_get,
	.attr_set = ob1203_attr_set,
#ifdef CONFIG_OB1203_TRIGGER
	.trigger_set = ob1203_trigger_set,
#endif
#ifdef CONFIG_SENSOR_ASYNC_API
	.submit = ob1203_submit,
	.get_decoder = ob1203_get_decoder,
#endif
};

static int ob1203_check_id(const struct device *dev)
{
	const struct ob1203_config *cfg = dev->config;
	uint8_t ls[2];
	uint8_t ppg_ps_gain;
	uint8_t part_id;
	int ret;

	/*
	 * The datasheet does not publish a PART_ID value, so the part is
	 * identified by its reset values instead, read right after the
	 * software reset.
	 */
	ret = i2c_burst_read_dt(&cfg->i2c, OB1203_REG_LS_RES_PERIOD, ls, sizeof(ls));
	if (ret != 0) {
		return ret;
	}

	ret = i2c_reg_read_byte_dt(&cfg->i2c, OB1203_REG_PPG_PS_GAIN, &ppg_ps_gain);
	if (ret != 0) {
		return ret;
	}

	if ((ls[0] != OB1203_LS_RES_PERIOD_RESET) || (ls[1] != OB1203_LS_GAIN_RESET) ||
	    (ppg_ps_gain != OB1203_PPG_PS_GAIN_RESET)) {
		LOG_ERR("Unexpected reset values 0x%02x 0x%02x 0x%02x", ls[0], ls[1], ppg_ps_gain);
		return -ENODEV;
	}

	ret = i2c_reg_read_byte_dt(&cfg->i2c, OB1203_REG_PART_ID, &part_id);
	if (ret != 0) {
		return ret;
	}

	LOG_INF("PART_ID 0x%02x", part_id);

	return 0;
}

static int ob1203_configure(const struct device *dev)
{
	const struct ob1203_config *cfg = dev->config;
	int ret;

	ret = ob1203_reg_write(dev, OB1203_REG_LS_RES_PERIOD,
			       FIELD_PREP(OB1203_LS_RES_PERIOD_RES, cfg->ls_res) |
				       FIELD_PREP(OB1203_LS_RES_PERIOD_PERIOD, cfg->ls_period));
	if (ret != 0) {
		return ret;
	}

	ret = ob1203_reg_write(dev, OB1203_REG_LS_GAIN, cfg->ls_gain);
	if (ret != 0) {
		return ret;
	}

	ret = ob1203_write_le(dev, OB1203_REG_PS_LED_CURR_0, cfg->ps_led_current, 2U);
	if (ret != 0) {
		return ret;
	}

	ret = ob1203_reg_write(dev, OB1203_REG_PS_CAN_PULSES,
			       FIELD_PREP(OB1203_PS_CAN_PULSES_PULSES, cfg->ps_pulses) |
				       OB1203_PS_CAN_PULSES_FIXED);
	if (ret != 0) {
		return ret;
	}

	return ob1203_reg_write(dev, OB1203_REG_PS_PWIDTH_PERIOD,
				FIELD_PREP(OB1203_PS_PWIDTH_PERIOD_WIDTH, cfg->ps_pulse_width) |
					FIELD_PREP(OB1203_PS_PWIDTH_PERIOD_PERIOD, cfg->ps_period));
}

static int ob1203_enable(const struct device *dev, bool enable)
{
	int ret;

	/* LS mode: green, clear and comp channels (datasheet 8.2.9) */
	ret = ob1203_reg_write(dev, OB1203_REG_MAIN_CTRL_0, enable ? OB1203_MAIN_CTRL_0_LS_EN : 0U);
	if (ret != 0) {
		return ret;
	}

	return ob1203_reg_write(dev, OB1203_REG_MAIN_CTRL_1,
				enable ? OB1203_MAIN_CTRL_1_PS_EN : 0U);
}

static int ob1203_init(const struct device *dev)
{
	const struct ob1203_config *cfg = dev->config;
	struct ob1203_data *data = dev->data;
	int ret;

	if (!i2c_is_ready_dt(&cfg->i2c)) {
		LOG_ERR("I2C bus not ready");
		return -ENODEV;
	}

	data->ps_thres_up = OB1203_PS_THRES_MAX;
	data->ps_thres_low = 0U;

	k_msleep(OB1203_STARTUP_TIME_MS);

	/*
	 * The part resets as soon as it receives the command and does not
	 * acknowledge it (datasheet 8.2.9), so a bus error is expected here.
	 */
	(void)ob1203_reg_write(dev, OB1203_REG_MAIN_CTRL_0, OB1203_MAIN_CTRL_0_SW_RESET);
	k_msleep(OB1203_RESET_TIME_MS);

	ret = ob1203_check_id(dev);
	if (ret != 0) {
		LOG_ERR("Device not found: %d", ret);
		return ret;
	}

	ret = ob1203_configure(dev);
	if (ret != 0) {
		LOG_ERR("Configuration failed: %d", ret);
		return ret;
	}

#ifdef CONFIG_OB1203_TRIGGER
	if (cfg->int_gpio.port != NULL) {
		ret = ob1203_trigger_init(dev);
		if (ret != 0) {
			LOG_ERR("Trigger init failed: %d", ret);
			return ret;
		}
	}
#endif

	ret = ob1203_enable(dev, true);
	if (ret != 0) {
		LOG_ERR("Enable failed: %d", ret);
	}

	return ret;
}

#ifdef CONFIG_PM_DEVICE
static int ob1203_pm_action(const struct device *dev, enum pm_device_action action)
{
	int ret;

	switch (action) {
	case PM_DEVICE_ACTION_SUSPEND:
		return ob1203_enable(dev, false);
	case PM_DEVICE_ACTION_RESUME:
		ret = ob1203_enable(dev, true);
		if (ret == 0) {
			k_busy_wait(OB1203_WAKEUP_TIME_US);
		}
		return ret;
	default:
		return -ENOTSUP;
	}
}
#endif

#define OB1203_DEFINE(inst)                                                                        \
	static struct ob1203_data ob1203_data_##inst;                                              \
                                                                                                   \
	static const struct ob1203_config ob1203_config_##inst = {                                 \
		.i2c = I2C_DT_SPEC_INST_GET(inst),                                                 \
		.lux_coeff = DT_INST_PROP(inst, ls_lux_coefficient),                               \
		.ps_led_current = DT_INST_PROP(inst, ps_led_current),                              \
		.ls_gain = DT_INST_ENUM_IDX(inst, ls_gain),                                        \
		.ls_res = DT_INST_ENUM_IDX(inst, ls_resolution_bits),                              \
		.ls_period = DT_INST_ENUM_IDX(inst, ls_measurement_period_ms),                     \
		.ps_pulses = DT_INST_ENUM_IDX(inst, ps_pulses),                                    \
		.ps_pulse_width = DT_INST_ENUM_IDX(inst, ps_pulse_width_us),                       \
		.ps_period = DT_INST_ENUM_IDX(inst, ps_measurement_period_us),                     \
		IF_ENABLED(CONFIG_OB1203_TRIGGER,                                                  \
			   (.int_gpio = GPIO_DT_SPEC_INST_GET_OR(inst, int_gpios, {0}),))          \
	};                                                                                         \
                                                                                                   \
	BUILD_ASSERT(DT_INST_PROP(inst, ps_led_current) <= 1023,                                   \
		     "ps-led-current must be 0 to 1023");                                          \
                                                                                                   \
	PM_DEVICE_DT_INST_DEFINE(inst, ob1203_pm_action);                                          \
                                                                                                   \
	SENSOR_DEVICE_DT_INST_DEFINE(inst, ob1203_init, PM_DEVICE_DT_INST_GET(inst),               \
				     &ob1203_data_##inst, &ob1203_config_##inst, POST_KERNEL,      \
				     CONFIG_SENSOR_INIT_PRIORITY, &ob1203_api);

DT_INST_FOREACH_STATUS_OKAY(OB1203_DEFINE)
