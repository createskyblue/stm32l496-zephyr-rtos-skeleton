#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#include "app_adc.h"
#include "app_i2c_scan.h"
#include "app_led.h"
#include "app_logger.h"

int main(void)
{
	int ret;
	bool adc_available = false;

	printk("STM32L496 Zephyr RTOS demo start\r\n");
	printk("Features: threads, message queue, timer, work queue, GPIO, ADC, I2C\r\n");

	ret = app_led_init();
	if (ret < 0) {
		printk("LED init failed: %d\r\n", ret);
		return 0;
	}

	ret = app_adc_init();
	if (ret < 0) {
		printk("ADC init failed: %d\r\n", ret);
	} else {
		adc_available = true;
	}

	app_i2c_scan_init();

	app_logger_start();
	app_led_start();

	if (adc_available) {
		app_adc_start();
	}

	app_i2c_scan_start();

	return 0;
}
