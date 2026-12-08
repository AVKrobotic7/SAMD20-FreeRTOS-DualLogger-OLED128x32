//AVKrobotics

#ifndef BUTTON_TASK_H_
#define BUTTON_TASK_H_

#include <asf.h>

// Типы событий кнопок, которые используются в tasks_app.c
typedef enum {
	BTN_EVENT_NONE,
	BTN_EVENT_1_CLICK,
	BTN_EVENT_2_CLICK,
	BTN_EVENT_3_CLICK
} btn_event_t;

#endif /* BUTTON_TASK_H_ */
