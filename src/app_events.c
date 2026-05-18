#include "app_events.h"

K_MSGQ_DEFINE(app_msgq, sizeof(struct app_event), 16, 4);

void app_event_publish(const struct app_event *event)
{
	(void)k_msgq_put(&app_msgq, event, K_NO_WAIT);
}

void app_event_publish_error(enum app_error_source source, int error)
{
	const struct app_event event = {
		.type = APP_EVENT_ERROR,
		.source = source,
		.value0 = error,
	};

	app_event_publish(&event);
}

void app_event_wait(struct app_event *event)
{
	k_msgq_get(&app_msgq, event, K_FOREVER);
}
