#include "app_i2c_scan.h"

#include <errno.h>
#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/kernel.h>

#include "app_config.h"
#include "app_events.h"

static const struct device *const i2c1_dev = DEVICE_DT_GET(DT_NODELABEL(i2c1));
static struct k_work i2c_scan_work;
static struct k_timer i2c_scan_timer;

static void i2c_scan_work_handler(struct k_work *work)
{
	uint8_t dummy = 0U;
	uint8_t found = 0U;

	ARG_UNUSED(work);

	if (!device_is_ready(i2c1_dev)) {
		app_event_publish_error(APP_ERROR_I2C, -ENODEV);
		return;
	}

	for (uint8_t addr = 0x08; addr <= 0x77; addr++) {
		struct i2c_msg msg = {
			.buf = &dummy,
			.len = 0U,
			.flags = I2C_MSG_WRITE | I2C_MSG_STOP,
		};
		int ret = i2c_transfer(i2c1_dev, &msg, 1, addr);

		if (ret == 0) {
			const struct app_event event = {
				.type = APP_EVENT_I2C_FOUND,
				.value0 = addr,
			};

			app_event_publish(&event);
			found++;
		}
	}

	const struct app_event event = {
		.type = APP_EVENT_I2C_DONE,
		.value0 = found,
	};

	app_event_publish(&event);
}

static void i2c_scan_timer_handler(struct k_timer *timer)
{
	ARG_UNUSED(timer);
	(void)k_work_submit(&i2c_scan_work);
}

void app_i2c_scan_init(void)
{
	k_work_init(&i2c_scan_work, i2c_scan_work_handler);
	k_timer_init(&i2c_scan_timer, i2c_scan_timer_handler, NULL);
}

void app_i2c_scan_start(void)
{
	(void)k_work_submit(&i2c_scan_work);
	k_timer_start(&i2c_scan_timer, K_MSEC(I2C_SCAN_PERIOD_MS),
		      K_MSEC(I2C_SCAN_PERIOD_MS));
}
