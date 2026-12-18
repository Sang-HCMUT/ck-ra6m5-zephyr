/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef ZEPHYR_DRIVERS_SENSOR_OB1203_OB1203_H_
#define ZEPHYR_DRIVERS_SENSOR_OB1203_OB1203_H_

#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

/* Register map (datasheet Table 12) */
#define OB1203_REG_STATUS_0         0x00U
#define OB1203_REG_STATUS_1         0x01U
#define OB1203_REG_PS_DATA_0        0x02U
#define OB1203_REG_LS_CLEAR_DATA_0  0x04U
#define OB1203_REG_LS_GREEN_DATA_0  0x07U
#define OB1203_REG_COMP_DATA_0      0x10U
#define OB1203_REG_MAIN_CTRL_0      0x15U
#define OB1203_REG_MAIN_CTRL_1      0x16U
#define OB1203_REG_PS_LED_CURR_0    0x17U
#define OB1203_REG_PS_LED_CURR_1    0x18U
#define OB1203_REG_PS_CAN_PULSES    0x19U
#define OB1203_REG_PS_PWIDTH_PERIOD 0x1AU
#define OB1203_REG_PS_THRES_UP_0    0x1EU
#define OB1203_REG_PS_THRES_LOW_0   0x20U
#define OB1203_REG_LS_RES_PERIOD    0x22U
#define OB1203_REG_LS_GAIN          0x23U
#define OB1203_REG_LS_THRES_UP_0    0x24U
#define OB1203_REG_LS_THRES_LOW_0   0x27U
#define OB1203_REG_INT_CFG_0        0x2BU
#define OB1203_REG_INT_CFG_1        0x2CU
#define OB1203_REG_INT_PST          0x2DU
#define OB1203_REG_PPG_PS_GAIN      0x2EU
#define OB1203_REG_PART_ID          0x3DU
#define OB1203_REG_COUNT            0x44U

/* STATUS_0 (datasheet 8.2.1) */
#define OB1203_STATUS_0_POR     BIT(7)
#define OB1203_STATUS_0_LS_INT  BIT(1)
#define OB1203_STATUS_0_LS_DATA BIT(0)

/* STATUS_1 (datasheet 8.2.2) */
#define OB1203_STATUS_1_PS_INT  BIT(1)
#define OB1203_STATUS_1_PS_DATA BIT(0)

/* MAIN_CTRL_0 (datasheet 8.2.9) */
#define OB1203_MAIN_CTRL_0_SW_RESET BIT(7)
#define OB1203_MAIN_CTRL_0_LS_EN    BIT(0)

/* MAIN_CTRL_1 (datasheet 8.2.10), PS mode is PPG_PS_MODE = 0 */
#define OB1203_MAIN_CTRL_1_PS_EN BIT(0)

/* PS_CAN_PULSES (datasheet 8.2.12): bits 2:0 must be written as 010b */
#define OB1203_PS_CAN_PULSES_PULSES GENMASK(5, 3)
#define OB1203_PS_CAN_PULSES_FIXED  0x02U

/* PS_PWIDTH_PERIOD (datasheet 8.2.13) */
#define OB1203_PS_PWIDTH_PERIOD_WIDTH  GENMASK(5, 4)
#define OB1203_PS_PWIDTH_PERIOD_PERIOD GENMASK(2, 0)

/* LS_RES_PERIOD (datasheet 8.2.18) */
#define OB1203_LS_RES_PERIOD_RES    GENMASK(6, 4)
#define OB1203_LS_RES_PERIOD_PERIOD GENMASK(2, 0)

/* INT_CFG_0 (datasheet 8.2.23) */
#define OB1203_INT_CFG_0_LS_INT_SEL       GENMASK(5, 4)
#define OB1203_INT_CFG_0_LS_INT_SEL_GREEN 1U
#define OB1203_INT_CFG_0_LS_INT_EN        BIT(0)

/* INT_CFG_1 (datasheet 8.2.24) */
#define OB1203_INT_CFG_1_PS_INT_EN BIT(0)

/* Power-on reset values used to identify the part (datasheet Table 12) */
#define OB1203_LS_RES_PERIOD_RESET 0x22U
#define OB1203_LS_GAIN_RESET       0x01U
#define OB1203_PPG_PS_GAIN_RESET   0x09U

/* Datasheet Table 4: tStart, VDD applied to standby */
#define OB1203_STARTUP_TIME_MS 10
/* Datasheet 8.2.9: operational about 10 ms after a software reset */
#define OB1203_RESET_TIME_MS   10
/* Datasheet Table 4: tWAKE-STB, standby to active */
#define OB1203_WAKEUP_TIME_US  1500

/* PS_DATA_0 (0x02) up to COMP_DATA_2 (0x12) */
#define OB1203_DATA_LEN 17U

/* Light sensor thresholds are 20 bit, proximity thresholds 16 bit */
#define OB1203_LS_THRES_MAX 0xFFFFFU
#define OB1203_PS_THRES_MAX 0xFFFFU

struct ob1203_config {
	struct i2c_dt_spec i2c;
#ifdef CONFIG_OB1203_TRIGGER
	struct gpio_dt_spec int_gpio;
#endif
	uint32_t lux_coeff;
	uint16_t ps_led_current;
	/* Register codes, see the binding for their meaning */
	uint8_t ls_gain;
	uint8_t ls_res;
	uint8_t ls_period;
	uint8_t ps_pulses;
	uint8_t ps_pulse_width;
	uint8_t ps_period;
};

/* One burst read of the result registers */
struct ob1203_raw {
	uint32_t ls_clear;
	uint32_t ls_green;
	uint32_t ls_comp;
	uint16_t ps;
};

struct ob1203_data {
	struct ob1203_raw raw;
	/* Proximity thresholds set through attr_set, kept for data-ready mode */
	uint16_t ps_thres_up;
	uint16_t ps_thres_low;
#ifdef CONFIG_OB1203_TRIGGER
	const struct device *dev;
	struct gpio_callback gpio_cb;
	struct k_mutex trig_lock;
	sensor_trigger_handler_t ls_handler;
	const struct sensor_trigger *ls_trigger;
	sensor_trigger_handler_t ps_handler;
	const struct sensor_trigger *ps_trigger;
#if defined(CONFIG_OB1203_TRIGGER_OWN_THREAD)
	K_KERNEL_STACK_MEMBER(thread_stack, CONFIG_OB1203_THREAD_STACK_SIZE);
	struct k_thread thread;
	struct k_sem gpio_sem;
#elif defined(CONFIG_OB1203_TRIGGER_GLOBAL_THREAD)
	struct k_work work;
#endif
#endif /* CONFIG_OB1203_TRIGGER */
};

int ob1203_read_raw(const struct device *dev, struct ob1203_raw *raw);
int ob1203_reg_write(const struct device *dev, uint8_t reg, uint8_t val);
int ob1203_reg_update(const struct device *dev, uint8_t reg, uint8_t mask, uint8_t val);
int ob1203_write_le(const struct device *dev, uint8_t reg, uint32_t val, uint8_t len);

#ifdef CONFIG_OB1203_TRIGGER
int ob1203_trigger_init(const struct device *dev);
int ob1203_trigger_set(const struct device *dev, const struct sensor_trigger *trig,
		       sensor_trigger_handler_t handler);
#endif

#ifdef CONFIG_SENSOR_ASYNC_API
/* Buffer filled by ob1203_submit() and read by the decoder */
struct ob1203_encoded_data {
	uint64_t timestamp_ns;
	struct ob1203_raw raw;
	/* Configuration needed to convert the raw values */
	uint32_t lux_coeff;
	uint8_t ls_gain;
	uint8_t ls_res;
	/* Channels requested in the read */
	uint8_t has_light: 1;
	uint8_t has_prox: 1;
};

void ob1203_submit(const struct device *dev, struct rtio_iodev_sqe *iodev_sqe);
int ob1203_get_decoder(const struct device *dev, const struct sensor_decoder_api **decoder);
#endif

#endif /* ZEPHYR_DRIVERS_SENSOR_OB1203_OB1203_H_ */
