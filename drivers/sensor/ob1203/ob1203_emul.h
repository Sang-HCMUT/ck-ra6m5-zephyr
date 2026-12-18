/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef ZEPHYR_DRIVERS_SENSOR_OB1203_OB1203_EMUL_H_
#define ZEPHYR_DRIVERS_SENSOR_OB1203_OB1203_EMUL_H_

#include <stdbool.h>
#include <stdint.h>

#include <zephyr/drivers/emul.h>

/** Restore the power-on register values and clear injected faults. */
void ob1203_emul_reset(const struct emul *target);

/** Set one register without side effects. */
void ob1203_emul_set_reg(const struct emul *target, uint8_t reg, uint8_t val);

/** Read one register without side effects. */
uint8_t ob1203_emul_get_reg(const struct emul *target, uint8_t reg);

/** Load the green, clear and comp light sensor channels (20 bit each). */
void ob1203_emul_set_ls(const struct emul *target, uint32_t green, uint32_t clear,
			uint32_t comp);

/** Load the proximity channel. */
void ob1203_emul_set_ps(const struct emul *target, uint16_t ps);

/** When true, every transfer fails as if the part did not acknowledge. */
void ob1203_emul_set_nack(const struct emul *target, bool nack);

/**
 * When true, the software reset command is acknowledged and ignored, as a
 * different part at the same address would do.
 */
void ob1203_emul_set_ignore_reset(const struct emul *target, bool ignore);

/** Number of software resets received. */
uint32_t ob1203_emul_get_reset_count(const struct emul *target);

#endif /* ZEPHYR_DRIVERS_SENSOR_OB1203_OB1203_EMUL_H_ */
