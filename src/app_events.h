#ifndef APP_EVENTS_H
#define APP_EVENTS_H

#include <stdint.h>

#include <zephyr/kernel.h>

enum app_event_type {
	APP_EVENT_LED,
	APP_EVENT_ADC,
	APP_EVENT_I2C_FOUND,
	APP_EVENT_I2C_DONE,
	APP_EVENT_ERROR,
};

enum app_error_source {
	APP_ERROR_I2C = 1,
	APP_ERROR_LED = 2,
	APP_ERROR_ADC = 3,
};

struct app_event {
	enum app_event_type type;
	uint32_t source;
	int32_t value0;
	int32_t value1;
};

void app_event_publish(const struct app_event *event);
void app_event_publish_error(enum app_error_source source, int error);
void app_event_wait(struct app_event *event);

#endif /* APP_EVENTS_H */
