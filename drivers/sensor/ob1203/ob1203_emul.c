/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT renesas_ob1203

#include <errno.h>
#include <string.h>

#include <zephyr/drivers/emul.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/i2c_emul.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>

#include "ob1203.h"
#include "ob1203_emul.h"

LOG_MODULE_DECLARE(OB1203, CONFIG_SENSOR_LOG_LEVEL);

struct ob1203_emul_data {
	uint8_t reg[OB1203_REG_COUNT];
	bool nack;
	bool ignore_reset;
	uint32_t reset_count;
};

/* Power-on values (datasheet Table 12); unlisted registers read 0 */
static void ob1203_emul_load_defaults(struct ob1203_emul_data *data)
{
	memset(data->reg, 0, sizeof(data->reg));
	data->reg[OB1203_REG_PS_LED_CURR_0] = 0xFFU;
	data->reg[OB1203_REG_PS_LED_CURR_1] = 0x01U;
	data->reg[OB1203_REG_PS_CAN_PULSES] = 0x1AU;
	data->reg[OB1203_REG_PS_PWIDTH_PERIOD] = 0x15U;
	data->reg[OB1203_REG_PS_THRES_UP_0] = 0xFFU;
	data->reg[OB1203_REG_PS_THRES_UP_0 + 1U] = 0xFFU;
	data->reg[OB1203_REG_LS_RES_PERIOD] = OB1203_LS_RES_PERIOD_RESET;
	data->reg[OB1203_REG_LS_GAIN] = OB1203_LS_GAIN_RESET;
	data->reg[OB1203_REG_LS_THRES_UP_0] = 0xFFU;
	data->reg[OB1203_REG_LS_THRES_UP_0 + 1U] = 0xFFU;
	data->reg[OB1203_REG_LS_THRES_UP_0 + 2U] = 0x0FU;
	data->reg[OB1203_REG_INT_CFG_0] = 0x10U;
	data->reg[OB1203_REG_PPG_PS_GAIN] = OB1203_PPG_PS_GAIN_RESET;
	data->reg[0x2FU] = 0x40U; /* PPG_PS_CFG */
	data->reg[0x35U] = 0x0AU; /* PPG_AVG */
	data->reg[0x36U] = 0x42U; /* PPG_PWIDTH_PERIOD */
}

void ob1203_emul_reset(const struct emul *target)
{
	struct ob1203_emul_data *data = target->data;

	ob1203_emul_load_defaults(data);
	data->reg[OB1203_REG_STATUS_0] = OB1203_STATUS_0_POR;
	data->nack = false;
	data->ignore_reset = false;
	data->reset_count = 0U;
}

void ob1203_emul_set_reg(const struct emul *target, uint8_t reg, uint8_t val)
{
	struct ob1203_emul_data *data = target->data;

	__ASSERT_NO_MSG(reg < OB1203_REG_COUNT);
	data->reg[reg] = val;
}

uint8_t ob1203_emul_get_reg(const struct emul *target, uint8_t reg)
{
	struct ob1203_emul_data *data = target->data;

	__ASSERT_NO_MSG(reg < OB1203_REG_COUNT);
	return data->reg[reg];
}

static void ob1203_emul_put_ls(struct ob1203_emul_data *data, uint8_t reg, uint32_t val)
{
	data->reg[reg] = (uint8_t)(val & 0xFFU);
	data->reg[reg + 1U] = (uint8_t)((val >> 8) & 0xFFU);
	data->reg[reg + 2U] = (uint8_t)((val >> 16) & 0x0FU);
}

void ob1203_emul_set_ls(const struct emul *target, uint32_t green, uint32_t clear,
			uint32_t comp)
{
	struct ob1203_emul_data *data = target->data;

	ob1203_emul_put_ls(data, OB1203_REG_LS_GREEN_DATA_0, green);
	ob1203_emul_put_ls(data, OB1203_REG_LS_CLEAR_DATA_0, clear);
	ob1203_emul_put_ls(data, OB1203_REG_COMP_DATA_0, comp);
	data->reg[OB1203_REG_STATUS_0] |= OB1203_STATUS_0_LS_DATA;
}

void ob1203_emul_set_ps(const struct emul *target, uint16_t ps)
{
	struct ob1203_emul_data *data = target->data;

	data->reg[OB1203_REG_PS_DATA_0] = (uint8_t)(ps & 0xFFU);
	data->reg[OB1203_REG_PS_DATA_0 + 1U] = (uint8_t)(ps >> 8);
	data->reg[OB1203_REG_STATUS_1] |= OB1203_STATUS_1_PS_DATA;
}

void ob1203_emul_set_nack(const struct emul *target, bool nack)
{
	struct ob1203_emul_data *data = target->data;

	data->nack = nack;
}

void ob1203_emul_set_ignore_reset(const struct emul *target, bool ignore)
{
	struct ob1203_emul_data *data = target->data;

	data->ignore_reset = ignore;
}

uint32_t ob1203_emul_get_reset_count(const struct emul *target)
{
	struct ob1203_emul_data *data = target->data;

	return data->reset_count;
}

static int ob1203_emul_write(struct ob1203_emul_data *data, uint8_t reg, const uint8_t *buf,
			     uint32_t len)
{
	for (uint32_t i = 0U; i < len; i++) {
		uint8_t addr = reg + (uint8_t)i;

		if (addr >= OB1203_REG_COUNT) {
			return -EIO;
		}

		if ((addr == OB1203_REG_MAIN_CTRL_0) &&
		    ((buf[i] & OB1203_MAIN_CTRL_0_SW_RESET) != 0U)) {
			if (data->ignore_reset) {
				continue;
			}
			/* The part resets and does not acknowledge the byte (8.2.9) */
			ob1203_emul_load_defaults(data);
			data->reset_count++;
			return -EIO;
		}

		data->reg[addr] = buf[i];
	}

	return 0;
}

static int ob1203_emul_read(struct ob1203_emul_data *data, uint8_t reg, uint8_t *buf,
			    uint32_t len)
{
	for (uint32_t i = 0U; i < len; i++) {
		uint8_t addr = reg + (uint8_t)i;

		if (addr >= OB1203_REG_COUNT) {
			return -EIO;
		}

		buf[i] = data->reg[addr];

		/* Status flags clear on read (datasheet 8.2.1, 8.2.2) */
		if ((addr == OB1203_REG_STATUS_0) || (addr == OB1203_REG_STATUS_1)) {
			data->reg[addr] = 0U;
		}
	}

	return 0;
}

static int ob1203_emul_transfer(const struct emul *target, struct i2c_msg *msgs, int num_msgs,
				int addr)
{
	struct ob1203_emul_data *data = target->data;

	ARG_UNUSED(addr);

	if (data->nack) {
		return -EIO;
	}

	if ((num_msgs < 1) || ((msgs[0].flags & I2C_MSG_READ) != 0U) || (msgs[0].len < 1U)) {
		LOG_ERR("Unexpected transfer");
		return -EIO;
	}

	uint8_t reg = msgs[0].buf[0];

	if (num_msgs == 1) {
		return ob1203_emul_write(data, reg, &msgs[0].buf[1], msgs[0].len - 1U);
	}

	if (num_msgs != 2) {
		return -EIO;
	}

	if ((msgs[1].flags & I2C_MSG_READ) != 0U) {
		return ob1203_emul_read(data, reg, msgs[1].buf, msgs[1].len);
	}

	/* i2c_burst_write sends the register and the data as two messages */
	return ob1203_emul_write(data, reg, msgs[1].buf, msgs[1].len);
}

static int ob1203_emul_init(const struct emul *target, const struct device *parent)
{
	ARG_UNUSED(parent);

	ob1203_emul_reset(target);

	return 0;
}

static const struct i2c_emul_api ob1203_emul_api = {
	.transfer = ob1203_emul_transfer,
};

#define OB1203_EMUL(n)                                                                             \
	static struct ob1203_emul_data ob1203_emul_data_##n;                                       \
	EMUL_DT_INST_DEFINE(n, ob1203_emul_init, &ob1203_emul_data_##n, NULL, &ob1203_emul_api,    \
			    NULL)

DT_INST_FOREACH_STATUS_OKAY(OB1203_EMUL)
