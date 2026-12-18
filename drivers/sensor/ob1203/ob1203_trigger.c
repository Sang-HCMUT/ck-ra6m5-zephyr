/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#include <errno.h>

#include <zephyr/logging/log.h>

#include "ob1203.h"

LOG_MODULE_DECLARE(OB1203, CONFIG_SENSOR_LOG_LEVEL);

static void ob1203_handle_int(const struct device *dev)
{
	const struct ob1203_config *cfg = dev->config;
	struct ob1203_data *data = dev->data;
	sensor_trigger_handler_t ls_handler;
	sensor_trigger_handler_t ps_handler;
	const struct sensor_trigger *ls_trigger;
	const struct sensor_trigger *ps_trigger;
	uint8_t status[2];
	int ret;

	/* Reading STATUS_0 and STATUS_1 releases the INT pin (datasheet 7.6) */
	ret = i2c_burst_read_dt(&cfg->i2c, OB1203_REG_STATUS_0, status, sizeof(status));
	if (ret != 0) {
		LOG_ERR("Status read failed: %d", ret);
		return;
	}

	k_mutex_lock(&data->trig_lock, K_FOREVER);
	ls_handler = data->ls_handler;
	ls_trigger = data->ls_trigger;
	ps_handler = data->ps_handler;
	ps_trigger = data->ps_trigger;
	k_mutex_unlock(&data->trig_lock);

	if (((status[0] & OB1203_STATUS_0_LS_INT) != 0U) && (ls_handler != NULL)) {
		ls_handler(dev, ls_trigger);
	}

	if (((status[1] & OB1203_STATUS_1_PS_INT) != 0U) && (ps_handler != NULL)) {
		ps_handler(dev, ps_trigger);
	}
}

static void ob1203_gpio_callback(const struct device *port, struct gpio_callback *cb,
				 uint32_t pins)
{
	struct ob1203_data *data = CONTAINER_OF(cb, struct ob1203_data, gpio_cb);

	ARG_UNUSED(port);
	ARG_UNUSED(pins);

#if defined(CONFIG_OB1203_TRIGGER_OWN_THREAD)
	k_sem_give(&data->gpio_sem);
#elif defined(CONFIG_OB1203_TRIGGER_GLOBAL_THREAD)
	k_work_submit(&data->work);
#endif
}

#if defined(CONFIG_OB1203_TRIGGER_OWN_THREAD)
static void ob1203_thread(void *p1, void *p2, void *p3)
{
	struct ob1203_data *data = p1;

	ARG_UNUSED(p2);
	ARG_UNUSED(p3);

	while (true) {
		k_sem_take(&data->gpio_sem, K_FOREVER);
		ob1203_handle_int(data->dev);
	}
}
#elif defined(CONFIG_OB1203_TRIGGER_GLOBAL_THREAD)
static void ob1203_work_cb(struct k_work *work)
{
	struct ob1203_data *data = CONTAINER_OF(work, struct ob1203_data, work);

	ob1203_handle_int(data->dev);
}
#endif

static int ob1203_ps_trigger_config(const struct device *dev, enum sensor_trigger_type type)
{
	struct ob1203_data *data = dev->data;
	int ret;

	if (type == SENSOR_TRIG_DATA_READY) {
		/*
		 * An upper threshold below the lower threshold with PS_PERSIST = 0
		 * raises the interrupt on every new sample (datasheet 7.6.2).
		 */
		ret = ob1203_write_le(dev, OB1203_REG_PS_THRES_UP_0, 0U, 2U);
		if (ret == 0) {
			ret = ob1203_write_le(dev, OB1203_REG_PS_THRES_LOW_0, OB1203_PS_THRES_MAX,
					      2U);
		}
	} else {
		ret = ob1203_write_le(dev, OB1203_REG_PS_THRES_UP_0, data->ps_thres_up, 2U);
		if (ret == 0) {
			ret = ob1203_write_le(dev, OB1203_REG_PS_THRES_LOW_0, data->ps_thres_low,
					      2U);
		}
	}

	if (ret != 0) {
		return ret;
	}

	ret = ob1203_reg_write(dev, OB1203_REG_INT_PST, 0U);
	if (ret != 0) {
		return ret;
	}

	return ob1203_reg_update(dev, OB1203_REG_INT_CFG_1, OB1203_INT_CFG_1_PS_INT_EN,
				 OB1203_INT_CFG_1_PS_INT_EN);
}

int ob1203_trigger_set(const struct device *dev, const struct sensor_trigger *trig,
		       sensor_trigger_handler_t handler)
{
	const struct ob1203_config *cfg = dev->config;
	struct ob1203_data *data = dev->data;
	uint8_t status[2];
	int ret;

	if (cfg->int_gpio.port == NULL) {
		return -ENOTSUP;
	}

	k_mutex_lock(&data->trig_lock, K_FOREVER);

	if ((trig->chan == SENSOR_CHAN_LIGHT) && (trig->type == SENSOR_TRIG_THRESHOLD)) {
		if (handler != NULL) {
			ret = ob1203_reg_write(dev, OB1203_REG_INT_CFG_0,
					       FIELD_PREP(OB1203_INT_CFG_0_LS_INT_SEL,
							  OB1203_INT_CFG_0_LS_INT_SEL_GREEN) |
					       OB1203_INT_CFG_0_LS_INT_EN);
		} else {
			ret = ob1203_reg_update(dev, OB1203_REG_INT_CFG_0,
						OB1203_INT_CFG_0_LS_INT_EN, 0U);
		}
		if (ret == 0) {
			data->ls_handler = handler;
			data->ls_trigger = trig;
		}
	} else if ((trig->chan == SENSOR_CHAN_PROX) &&
		   ((trig->type == SENSOR_TRIG_THRESHOLD) ||
		    (trig->type == SENSOR_TRIG_DATA_READY))) {
		if (handler != NULL) {
			ret = ob1203_ps_trigger_config(dev, trig->type);
		} else {
			ret = ob1203_reg_update(dev, OB1203_REG_INT_CFG_1,
						OB1203_INT_CFG_1_PS_INT_EN, 0U);
		}
		if (ret == 0) {
			data->ps_handler = handler;
			data->ps_trigger = trig;
		}
	} else {
		ret = -ENOTSUP;
	}

	k_mutex_unlock(&data->trig_lock);

	if (ret != 0) {
		return ret;
	}

	/* Release an INT level left from before the handler was installed */
	return i2c_burst_read_dt(&cfg->i2c, OB1203_REG_STATUS_0, status, sizeof(status));
}

int ob1203_trigger_init(const struct device *dev)
{
	const struct ob1203_config *cfg = dev->config;
	struct ob1203_data *data = dev->data;
	int ret;

	if (!gpio_is_ready_dt(&cfg->int_gpio)) {
		LOG_ERR("INT GPIO not ready");
		return -ENODEV;
	}

	data->dev = dev;
	k_mutex_init(&data->trig_lock);

#if defined(CONFIG_OB1203_TRIGGER_OWN_THREAD)
	k_sem_init(&data->gpio_sem, 0, K_SEM_MAX_LIMIT);
	k_thread_create(&data->thread, data->thread_stack, CONFIG_OB1203_THREAD_STACK_SIZE,
			ob1203_thread, data, NULL, NULL,
			K_PRIO_COOP(CONFIG_OB1203_THREAD_PRIORITY), 0, K_NO_WAIT);
	k_thread_name_set(&data->thread, dev->name);
#elif defined(CONFIG_OB1203_TRIGGER_GLOBAL_THREAD)
	k_work_init(&data->work, ob1203_work_cb);
#endif

	ret = gpio_pin_configure_dt(&cfg->int_gpio, GPIO_INPUT);
	if (ret != 0) {
		return ret;
	}

	gpio_init_callback(&data->gpio_cb, ob1203_gpio_callback, BIT(cfg->int_gpio.pin));

	ret = gpio_add_callback(cfg->int_gpio.port, &data->gpio_cb);
	if (ret != 0) {
		return ret;
	}

	return gpio_pin_interrupt_configure_dt(&cfg->int_gpio, GPIO_INT_EDGE_TO_ACTIVE);
}
