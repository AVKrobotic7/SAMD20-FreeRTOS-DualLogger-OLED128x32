//AVKrobotics

#ifndef TASK_APP_H_
#define TASK_APP_H_

#include <asf.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

/* Заплатка совместимости v7.4.2 */
#ifndef SemaphoreHandle_t
typedef xSemaphoreHandle SemaphoreHandle_t;
#endif
#ifndef TickType_t
typedef portTickType TickType_t;
#endif
#ifndef pdMS_TO_TICKS
#define pdMS_TO_TICKS( xTimeInMs ) ( ( portTickType ) ( ( ( uint32_t ) ( xTimeInMs ) * configTICK_RATE_HZ ) / 1000 ) )
#endif

// --- Перенос типов событий кнопок ---
typedef enum {
	BTN_EVENT_NONE,
	BTN_EVENT_1_CLICK,
	BTN_EVENT_2_CLICK,
	BTN_EVENT_3_CLICK
} btn_event_t;

// Экспортируем очередь кнопок для проекта
extern xQueueHandle xButtonQueue;

// Прототипы главных задач и функции старта приложения
void init_buttons_hardware(void);
void vButtonScanTask(void *pvParameters);
void vOledTask(void *pvParameters);
void vSensorClockTask(void *pvParameters);

void app_init_tasks(void);

#endif /* TASK_APP_H_ */