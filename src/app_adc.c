#include "app_adc.h"

#include <errno.h>
#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/kernel.h>

#include "app_config.h"
#include "app_events.h"

#if !DT_NODE_EXISTS(DT_PATH(zephyr_user)) || \
	!DT_NODE_HAS_PROP(DT_PATH(zephyr_user), io_channels)
#error "No ADC channel configured in zephyr,user io-channels"
#endif

static const struct adc_dt_spec adc0 =
	ADC_DT_SPEC_GET_BY_IDX(DT_PATH(zephyr_user), 0);
static struct k_thread adc_thread_data;

K_THREAD_STACK_DEFINE(adc_stack, ADC_STACK_SIZE);

static int read_adc_sample(int16_t *raw, int32_t *millivolts)
{
	int ret;
	struct adc_sequence sequence = {
		.buffer = raw,
		.buffer_size = sizeof(*raw),
	};

	ret = adc_sequence_init_dt(&adc0, &sequence);
	if (ret < 0) {
		return ret;
	}

	ret = adc_read_dt(&adc0, &sequence);
	if (ret < 0) {
		return ret;
	}

	*millivolts = *raw;
	return adc_raw_to_millivolts_dt(&adc0, millivolts);
}

static void adc_thread(void *arg0, void *arg1, void *arg2)
{
	ARG_UNUSED(arg0);
	ARG_UNUSED(arg1);
	ARG_UNUSED(arg2);

	while (1) {
		int16_t raw = 0;
		int32_t millivolts = 0;
		int ret = read_adc_sample(&raw, &millivolts);

		if (ret < 0) {
			app_event_publish_error(APP_ERROR_ADC, ret);
		} else {
			const struct app_event event = {
				.type = APP_EVENT_ADC,
				.value0 = raw,
				.value1 = millivolts,
			};

			app_event_publish(&event);
		}

		k_msleep(ADC_PERIOD_MS);
	}
}

int app_adc_init(void)
{
	if (!adc_is_ready_dt(&adc0)) {
		return -ENODEV;
	}

	return adc_channel_setup_dt(&adc0);
}

void app_adc_start(void)
{
	k_thread_create(&adc_thread_data, adc_stack,
			K_THREAD_STACK_SIZEOF(adc_stack),
			adc_thread, NULL, NULL, NULL,
			THREAD_PRIORITY, 0, K_NO_WAIT);
	k_thread_name_set(&adc_thread_data, "adc");
}
