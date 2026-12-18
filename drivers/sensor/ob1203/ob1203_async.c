/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#include <errno.h>

#include <zephyr/drivers/sensor_clock.h>
#include <zephyr/drivers/sensor/ob1203.h>
#include <zephyr/logging/log.h>
#include <zephyr/rtio/work.h>

#include "ob1203.h"

LOG_MODULE_DECLARE(OB1203, CONFIG_SENSOR_LOG_LEVEL);

static void ob1203_submit_sync(struct rtio_iodev_sqe *iodev_sqe)
{
	const struct sensor_read_config *read_cfg = iodev_sqe->sqe.iodev->data;
	const struct device *dev = read_cfg->sensor;
	const struct ob1203_config *cfg = dev->config;
	const uint32_t min_buf_len = sizeof(struct ob1203_encoded_data);
	struct ob1203_encoded_data *edata;
	uint32_t buf_len;
	uint64_t cycles;
	uint8_t *buf;
	int ret;

	ret = rtio_sqe_rx_buf(iodev_sqe, min_buf_len, min_buf_len, &buf, &buf_len);
	if (ret != 0) {
		LOG_ERR("Failed to get a read buffer of %u bytes", min_buf_len);
		rtio_iodev_sqe_err(iodev_sqe, ret);
		return;
	}

	ret = sensor_clock_get_cycles(&cycles);
	if (ret != 0) {
		rtio_iodev_sqe_err(iodev_sqe, ret);
		return;
	}

	edata = (struct ob1203_encoded_data *)buf;
	*edata = (struct ob1203_encoded_data){
		.timestamp_ns = sensor_clock_cycles_to_ns(cycles),
		.lux_coeff = cfg->lux_coeff,
		.ls_gain = cfg->ls_gain,
		.ls_res = cfg->ls_res,
	};

	for (size_t i = 0; i < read_cfg->count; i++) {
		switch ((int)read_cfg->channels[i].chan_type) {
		case SENSOR_CHAN_ALL:
			edata->has_light = 1U;
			edata->has_prox = 1U;
			break;
		case SENSOR_CHAN_LIGHT:
		case SENSOR_CHAN_OB1203_CLEAR_RAW:
		case SENSOR_CHAN_OB1203_GREEN_RAW:
		case SENSOR_CHAN_OB1203_COMP_RAW:
			edata->has_light = 1U;
			break;
		case SENSOR_CHAN_PROX:
			edata->has_prox = 1U;
			break;
		default:
			break;
		}
	}

	/* The burst read covers both sensors, so read once whatever was asked */
	ret = ob1203_read_raw(dev, &edata->raw);
	if (ret != 0) {
		rtio_iodev_sqe_err(iodev_sqe, ret);
		return;
	}

	rtio_iodev_sqe_ok(iodev_sqe, 0);
}

void ob1203_submit(const struct device *dev, struct rtio_iodev_sqe *iodev_sqe)
{
	struct rtio_work_req *req = rtio_work_req_alloc();

	ARG_UNUSED(dev);

	if (req == NULL) {
		LOG_ERR("RTIO work item allocation failed, increase CONFIG_RTIO_WORKQ_POOL_ITEMS");
		rtio_iodev_sqe_err(iodev_sqe, -ENOMEM);
		return;
	}

	rtio_work_req_submit(req, iodev_sqe, ob1203_submit_sync);
}
