#include "app_logger.h"

#include <inttypes.h>

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#include "app_config.h"
#include "app_events.h"

static struct k_thread logger_thread_data;

K_THREAD_STACK_DEFINE(logger_stack, LOGGER_STACK_SIZE);

static void logger_thread(void *arg0, void *arg1, void *arg2)
{
	ARG_UNUSED(arg0);
	ARG_UNUSED(arg1);
	ARG_UNUSED(arg2);

	while (1) {
		struct app_event event;

		app_event_wait(&event);

		switch (event.type) {
		case APP_EVENT_LED:
			printk("[logger] blink counter = %" PRIu32 "\r\n",
			       (uint32_t)event.value0);
			break;
		case APP_EVENT_ADC:
			printk("[logger] ADC PA2/ADC1_IN7 raw = %" PRId32
			       ", %" PRId32 " mV\r\n",
			       event.value0, event.value1);
			break;
		case APP_EVENT_I2C_FOUND:
			printk("[logger] I2C device found at 0x%02" PRIx32 "\r\n",
			       (uint32_t)event.value0);
			break;
		case APP_EVENT_I2C_DONE:
			printk("[logger] I2C scan done, found %" PRId32
			       " device(s)\r\n",
			       event.value0);
			break;
		case APP_EVENT_ERROR:
			printk("[logger] error source=%" PRIu32 " code=%" PRId32
			       "\r\n",
			       event.source, event.value0);
			break;
		default:
			printk("[logger] unknown event\r\n");
			break;
		}
	}
}

void app_logger_start(void)
{
	k_thread_create(&logger_thread_data, logger_stack,
			K_THREAD_STACK_SIZEOF(logger_stack),
			logger_thread, NULL, NULL, NULL,
			THREAD_PRIORITY, 0, K_NO_WAIT);
	k_thread_name_set(&logger_thread_data, "logger");
}
