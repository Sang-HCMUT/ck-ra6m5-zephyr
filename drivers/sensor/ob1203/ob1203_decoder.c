/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT renesas_ob1203

#include <errno.h>

#include <zephyr/drivers/sensor/ob1203.h>

#include "ob1203.h"
#include "ob1203_conv.h"

#define MICRO_PER_UNIT 1000000ULL

static bool ob1203_decoder_has_channel(const struct ob1203_encoded_data *edata,
				       struct sensor_chan_spec chan_spec)
{
	if (chan_spec.chan_idx != 0U) {
		return false;
	}

	switch ((int)chan_spec.chan_type) {
	case SENSOR_CHAN_LIGHT:
	case SENSOR_CHAN_OB1203_CLEAR_RAW:
	case SENSOR_CHAN_OB1203_GREEN_RAW:
	case SENSOR_CHAN_OB1203_COMP_RAW:
		return edata->has_light != 0U;
	case SENSOR_CHAN_PROX:
		return edata->has_prox != 0U;
	default:
		return false;
	}
}

static int ob1203_decoder_get_frame_count(const uint8_t *buffer, struct sensor_chan_spec chan_spec,
					  uint16_t *frame_count)
{
	const struct ob1203_encoded_data *edata = (const struct ob1203_encoded_data *)buffer;

	if (!ob1203_decoder_has_channel(edata, chan_spec)) {
		return -ENOTSUP;
	}

	/* No FIFO: one frame per read */
	*frame_count = 1U;

	return 0;
}

static int ob1203_decoder_get_size_info(struct sensor_chan_spec chan_spec, size_t *base_size,
					size_t *frame_size)
{
	switch ((int)chan_spec.chan_type) {
	case SENSOR_CHAN_LIGHT:
	case SENSOR_CHAN_PROX:
	case SENSOR_CHAN_OB1203_CLEAR_RAW:
	case SENSOR_CHAN_OB1203_GREEN_RAW:
	case SENSOR_CHAN_OB1203_COMP_RAW:
		*base_size = sizeof(struct sensor_q31_data);
		*frame_size = sizeof(struct sensor_q31_sample_data);
		return 0;
	default:
		return -ENOTSUP;
	}
}

/* Light in lux; proximity and raw channels in counts */
static int ob1203_decoder_micro(const struct ob1203_encoded_data *edata,
				struct sensor_chan_spec chan_spec, uint64_t *micro)
{
	switch ((int)chan_spec.chan_type) {
	case SENSOR_CHAN_LIGHT:
		return ob1203_ls_raw_to_micro_lux(edata->raw.ls_green, edata->ls_gain,
						  edata->ls_res, edata->lux_coeff, micro);
	case SENSOR_CHAN_PROX:
		*micro = edata->raw.ps * MICRO_PER_UNIT;
		return 0;
	case SENSOR_CHAN_OB1203_CLEAR_RAW:
		*micro = edata->raw.ls_clear * MICRO_PER_UNIT;
		return 0;
	case SENSOR_CHAN_OB1203_GREEN_RAW:
		*micro = edata->raw.ls_green * MICRO_PER_UNIT;
		return 0;
	case SENSOR_CHAN_OB1203_COMP_RAW:
		*micro = edata->raw.ls_comp * MICRO_PER_UNIT;
		return 0;
	default:
		return -ENOTSUP;
	}
}

static int ob1203_decoder_decode(const uint8_t *buffer, struct sensor_chan_spec chan_spec,
				 uint32_t *fit, uint16_t max_count, void *data_out)
{
	const struct ob1203_encoded_data *edata = (const struct ob1203_encoded_data *)buffer;
	struct sensor_q31_data *out = data_out;
	uint64_t micro;
	int ret;

	if ((*fit != 0U) || (max_count == 0U)) {
		return 0;
	}

	if (!ob1203_decoder_has_channel(edata, chan_spec)) {
		return -ENOTSUP;
	}

	ret = ob1203_decoder_micro(edata, chan_spec, &micro);
	if (ret != 0) {
		return ret;
	}

	ret = ob1203_micro_to_q31(micro, &out->readings[0].value, &out->shift);
	if (ret != 0) {
		return ret;
	}

	out->header.base_timestamp_ns = edata->timestamp_ns;
	out->header.reading_count = 1U;
	out->readings[0].timestamp_delta = 0U;

	*fit = 1U;

	return 1;
}

SENSOR_DECODER_API_DT_DEFINE() = {
	.get_frame_count = ob1203_decoder_get_frame_count,
	.get_size_info = ob1203_decoder_get_size_info,
	.decode = ob1203_decoder_decode,
};

int ob1203_get_decoder(const struct device *dev, const struct sensor_decoder_api **decoder)
{
	ARG_UNUSED(dev);

	*decoder = &SENSOR_DECODER_NAME();

	return 0;
}
