#include "app_led.h"

#include <errno.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>

#include "app_config.h"
#include "app_events.h"

static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);
static struct k_thread led_thread_data;

K_THREAD_STACK_DEFINE(led_stack, LED_STACK_SIZE);

static void led_thread(void *arg0, void *arg1, void *arg2)
{
	uint32_t counter = 0;

	ARG_UNUSED(arg0);
	ARG_UNUSED(arg1);
	ARG_UNUSED(arg2);

	while (1) {
		int ret = gpio_pin_toggle_dt(&led);

		if (ret < 0) {
			app_event_publish_error(APP_ERROR_LED, ret);
		} else {
			const struct app_event event = {
				.type = APP_EVENT_LED,
				.value0 = counter++,
			};

			app_event_publish(&event);
		}

		k_msleep(LED_PERIOD_MS);
	}
}

int app_led_init(void)
{
	if (!gpio_is_ready_dt(&led)) {
		return -ENODEV;
	}

	return gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
}

void app_led_start(void)
{
	k_thread_create(&led_thread_data, led_stack,
			K_THREAD_STACK_SIZEOF(led_stack),
			led_thread, NULL, NULL, NULL,
			THREAD_PRIORITY, 0, K_NO_WAIT);
	k_thread_name_set(&led_thread_data, "led");
}
