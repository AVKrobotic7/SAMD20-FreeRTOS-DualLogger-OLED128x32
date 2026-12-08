//AVKrobotics

#ifndef MAIN_H_
#define MAIN_H_

#include <asf.h>
// Заголовочные файлы FreeRTOS
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

/* Заплатка типов для FreeRTOS v7.4.2 */
#ifndef SemaphoreHandle_t
typedef xSemaphoreHandle SemaphoreHandle_t;
#endif
#ifndef TaskHandle_t
typedef xTaskHandle TaskHandle_t;
#endif

// Единственное и правильное объявление мьютекса для всего проекта
extern SemaphoreHandle_t xBufferMutex;

// Константы дисплея и графики
#define DISPLAY_WIDTH      128
#define DISPLAY_HEIGHT     32    // На основе ваших 4 страниц (4 * 8 = 32)
#define LINES              4
#define FONT_HEIGHT        8
#define NUM_SQUARES        12
#define PLANE_HEIGHT       13
#define PLANE_WIDTH        22

// Структуры данных
struct soft_time_t {
	uint8_t second;
	uint8_t minute;
	uint8_t hour;
	uint8_t day;
	uint8_t month;
	uint16_t year;
};

struct square_t {
	int16_t x;
	int16_t y;
	int16_t speed_y;
	int16_t drift_x;
	uint16_t start_delay;
};

// Перечисления для состояний меню (экранов)
typedef enum {
	SCREEN_CLOCK,
	SCREEN_MENU,
	SCREEN_TEMPERATURE,
	SCREEN_ANIMATION,
	SCREEN_LOGS,
	SCREEN_MAX_STATES /* Всего состояний: 5 */
} eScreenState;

// Глобальные переменные, разделяемые между задачами (потокобезопасные)
extern struct soft_time_t current_time;
extern int16_t global_temp_cel;
extern bool global_temp_error;

// Прототипы функций
void refresh_display(void);
void configure_i2c(void);

#endif /* MAIN_H_ */
