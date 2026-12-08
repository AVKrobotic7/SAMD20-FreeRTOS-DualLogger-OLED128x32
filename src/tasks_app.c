//AVKrobotics 2026
#include "task_app.h"
#include "main.h"
#include "at30tse75x.h"  // Содержит Get_Temperature()
#include <stdio.h>  // <-- Добавить в самый верх файла tasks_app.c (или main.c)
#include <stdio.h>
#include "logger.h"

// Перечисление для состояний экрана
typedef enum {
	STATE_CLOCK_COUNTDOWN,  // Режим работы: часы и отсчет до нуля
	STATE_MENU_LOG          // Режим работы: просмотр лог-файлов
} screen_state_t;

// Выделение памяти под глобальные объекты приложения (только один раз!)
xQueueHandle xButtonQueue = NULL;

// Внешний системный мьютекс для дисплея (выделен в main.c)
//extern xSemaphoreHandle xBufferMutex;

// Прототип функции датчика, если нет в заголовочных файлах
extern uint16_t Get_Temperature(void);
static void seconds_to_time_string(uint32_t total_seconds, char* out_str, size_t max_len);

// Локальные данные для анимации
static struct square_t squares[NUM_SQUARES];
static const struct square_t initial_squares[NUM_SQUARES] = {
	{ .x = 8,   .y = 28, .speed_y = 2, .drift_x = 1,  .start_delay = 0  },
	{ .x = 18,  .y = 28, .speed_y = 1, .drift_x = -1, .start_delay = 5  },
	{ .x = 28,  .y = 28, .speed_y = 2, .drift_x = 0,  .start_delay = 2  },
	{ .x = 38,  .y = 28, .speed_y = 1, .drift_x = 1,  .start_delay = 8  },
	{ .x = 48,  .y = 28, .speed_y = 2, .drift_x = -1, .start_delay = 4  },
	{ .x = 58,  .y = 28, .speed_y = 1, .drift_x = 0,  .start_delay = 11 },
	{ .x = 68,  .y = 28, .speed_y = 2, .drift_x = 1,  .start_delay = 1  },
	{ .x = 78,  .y = 28, .speed_y = 1, .drift_x = -1, .start_delay = 7  },
	{ .x = 88,  .y = 28, .speed_y = 2, .drift_x = 0,  .start_delay = 3  },
	{ .x = 98,  .y = 28, .speed_y = 1, .drift_x = 1,  .start_delay = 9  },
	{ .x = 108, .y = 28, .speed_y = 2, .drift_x = -1, .start_delay = 6  },
	{ .x = 118, .y = 28, .speed_y = 1, .drift_x = 0,  .start_delay = 12 }
};

static const uint32_t plane_pixels[PLANE_HEIGHT] = {
	0x000003, 0x000003, 0x000003, 0x000013, 0x00003C, 0x0001FC,
	0x03FFFF, 0x3FFFFF, 0x3FFFFF, 0x03FFFF, 0x00007C, 0x00003F, 0x00000F
};

static const char *menu_strings[LINES] = {
	"GENA SUPER MAN     ",
	"  BOYRKA            ",
	"   LESHA BIG BOY   ",
	"        KYIV       "
};

// Вспомогательные локальные функции
static void reset_squares(void) {
	for (uint8_t i = 0; i < NUM_SQUARES; i++) squares[i] = initial_squares[i];
}

static void draw_plane(int16_t x) {
	for (uint8_t r = 0; r < PLANE_HEIGHT; r++) {
		uint32_t row_bits = plane_pixels[r];
		for (uint8_t c = 0; c < PLANE_WIDTH; c++) {
			if (row_bits & ((uint32_t)1 << (PLANE_WIDTH - 1 - c))) {
				int16_t px = x + c;
				int16_t py = 9 + r;
				if (px >= 0 && px < 128 && py >= 0 && py < DISPLAY_HEIGHT) {
					gfx_mono_framebuffer_draw_pixel((gfx_coord_t)px, (gfx_coord_t)py, GFX_PIXEL_SET);
				}
			}
		}
	}
}

static void soft_clock_tick(void) {
	current_time.second++;
	if (current_time.second >= 60) {
		current_time.second = 0;
		current_time.minute++;
		if (current_time.minute >= 60) {
			current_time.minute = 0;
			current_time.hour++;
			if (current_time.hour >= 24) {
				current_time.hour = 0;
				current_time.day++;
				if (current_time.day > 30) {
					current_time.day = 1;
					current_time.month++;
					if (current_time.month > 12) {
						current_time.month = 1;
						current_time.year++;
					}
				}
			}
		}
	}
}

/* ========================================================================== */
/* ИНИЦИАЛИЗАЦИЯ ЖЕЛЕЗА КНОПОК                                               */
/* ========================================================================== */
void init_buttons_hardware(void)
{
	struct port_config pin_conf;
	port_get_config_defaults(&pin_conf);
	pin_conf.direction = PORT_PIN_DIR_INPUT;
	pin_conf.input_pull = PORT_PIN_PULL_UP; // Включаем внутренний подтягивающий резистор

	// Конфигурируем пины строго по таблице EXT3
	port_pin_set_config(PIN_PA28, &pin_conf); // EXT3 Pin 9  -> BUTTON1
	port_pin_set_config(PIN_PA02, &pin_conf); // EXT3 Pin 3  -> BUTTON2
	port_pin_set_config(PIN_PA03, &pin_conf); // EXT3 Pin 4  -> BUTTON3

	// Для SAM D20 активация подтяжки Pull-Up завершается установкой OUT-уровня в true
	port_pin_set_output_level(PIN_PA28, true);
	port_pin_set_output_level(PIN_PA02, true);
	port_pin_set_output_level(PIN_PA03, true);
}

/* ========================================================================== */
/* ЗАДАЧА 1: СКАНИРОВАНИЕ КНОПОК (ВЫСОКИЙ ПРИОРИТЕТ)                          */
/* ========================================================================== */
void vButtonScanTask(void *pvParameters)
{
	(void)pvParameters;
	
	// Так как кнопки active-low, при старте (когда они отпущены) на пинах будет 1 (true).
	static bool last_b1 = true;
	static bool last_b2 = true;
	static bool last_b3 = true;

	for (;;) {
		// Читаем реальные физические пины разъема EXT3
		bool current_b1 = port_pin_get_input_level(PIN_PA28); // Кнопка 1
		bool current_b2 = port_pin_get_input_level(PIN_PA02); // Кнопка 2
		bool current_b3 = port_pin_get_input_level(PIN_PA03); // Кнопка 3

		// Клик фиксируется при переходе из 1 (отпущено) в 0 (нажато)
		
		// Обработка Кнопки 1
		if (last_b1 && !current_b1) {
			btn_event_t evt = BTN_EVENT_1_CLICK;
			if (xButtonQueue != NULL) {
				xQueueSendToBack(xButtonQueue, &evt, 0);
			}
		}
		
		// Обработка Кнопки 2
		if (last_b2 && !current_b2) {
			btn_event_t evt = BTN_EVENT_2_CLICK;
			if (xButtonQueue != NULL) {
				xQueueSendToBack(xButtonQueue, &evt, 0);
			}
		}

		// Обработка Кнопки 3
		if (last_b3 && !current_b3) {
			btn_event_t evt = BTN_EVENT_3_CLICK;
			if (xButtonQueue != NULL) {
				xQueueSendToBack(xButtonQueue, &evt, 0);
			}
		}

		// Сохраняем состояние для следующего шага опроса
		last_b1 = current_b1;
		last_b2 = current_b2;
		last_b3 = current_b3;
		
		vTaskDelay(pdMS_TO_TICKS(20)); // Опрос каждые 20 мс
	}
}


// Перевод секунд timestamp в читаемый формат времени для дисплея
static void seconds_to_time_string(uint32_t total_seconds, char* out_str, size_t max_len) {
	if (total_seconds == 0xFFFFFFFF) {
		snprintf(out_str, max_len, "--:--:--");
		return;
	}
	// Вычисляем часы, минуты и секунды внутри текущих суток
	uint32_t seconds_in_day = total_seconds % 86400;
	uint8_t hour = seconds_in_day / 3600;
	uint8_t minute = (seconds_in_day % 3600) / 60;
	uint8_t second = seconds_in_day % 60;

	snprintf(out_str, max_len, "%02d:%02d:%02d", hour, minute, second);
}


/* ========================================================================== */
/* ЗАДАЧА 2: УПРАВЛЕНИЕ ОТОБРАЖЕНИЕМ И ИНТЕРФЕЙСОМ (МЕНЮ НА КНОПКАХ)          */
/* ========================================================================== */

/* --- ОБНОВЛЕННАЯ ЗАДАЧА 1: ПОСЛЕДОВАТЕЛЬНЫЙ АВТОМАТ С КНОПКАМИ В КОНЦЕ --- */
void vOledTask(void *pvParameters)
{
	(void)pvParameters;
	eScreenState current_state = SCREEN_CLOCK;
	uint32_t state_timer_ms = 0;
	char text_buffer[24];
	
	// Переменные для анимации
	int16_t plane_x = DISPLAY_WIDTH;
	uint16_t frame_counter = 0;
	bool animation_active = true;

	// Переменные для режима Логов/Кнопок
	int16_t log_counter = 0;
	btn_event_t received_event;

	// Перед запуском цикла очищаем очередь кнопок, чтобы убрать случайные нажатия
	if (xButtonQueue != NULL) {
		xQueueReset(xButtonQueue);
	}

	for (;;)
	{
		// Защищаем фреймбуфер на время отрисовки текущего кадра
		if (xSemaphoreTake(xBufferMutex, portMAX_DELAY) == pdTRUE)
		{
			gfx_mono_draw_filled_rect(0, 0, 128, DISPLAY_HEIGHT, GFX_PIXEL_CLR);

			switch (current_state)
			{
				case SCREEN_CLOCK:
				snprintf(text_buffer, sizeof(text_buffer), "  %02d:%02d:%02d",
				current_time.hour, current_time.minute, current_time.second);
				gfx_mono_draw_string(text_buffer, 10, 2, &sysfont);
				
				snprintf(text_buffer, sizeof(text_buffer), "  %02d/%02d/%04d",
				current_time.day, current_time.month, current_time.year);
				gfx_mono_draw_string(text_buffer, 10, 18, &sysfont);
				
				// Логика смены экрана (5 секунд)
				state_timer_ms += 30;
				if (state_timer_ms >= 5000) {
					state_timer_ms = 0;
					current_state = SCREEN_MENU;
				}
				break;

				case SCREEN_MENU:
				for (int i = 0; i < LINES; i++) {
					gfx_mono_draw_string((char*)menu_strings[i], 0, i * FONT_HEIGHT, &sysfont);
				}
				
				// Логика смены экрана (2 секунды)
				state_timer_ms += 30;
				if (state_timer_ms >= 2000) {
					state_timer_ms = 0;
					current_state = SCREEN_TEMPERATURE;
				}
				break;

				case SCREEN_TEMPERATURE:
				if (!global_temp_error) {
					int16_t temp_display = global_temp_cel;
					if (temp_display < 0) temp_display = -temp_display;

					uint8_t hundreds = (temp_display / 100) % 10;
					uint8_t tens     = (temp_display / 10) % 10;
					uint8_t units    = temp_display % 10;

					gfx_mono_draw_string("Temp: ", 5, 12, &sysfont);
					if (hundreds > 0) {
						gfx_mono_draw_char(hundreds + '0', 50, 12, &sysfont);
					}
					gfx_mono_draw_char(tens + '0',     58, 12, &sysfont);
					gfx_mono_draw_char(units + '0',    66, 12, &sysfont);
					gfx_mono_draw_char('C', 74, 12, &sysfont);
					} else {
					gfx_mono_draw_string("Temp Error", 20, 12, &sysfont);
				}
				
				// Логика смены экрана (2 секунды)
				state_timer_ms += 30;
				if (state_timer_ms >= 2000) {
					state_timer_ms = 0;
					current_state = SCREEN_ANIMATION;
					reset_squares();
					plane_x = DISPLAY_WIDTH;
					frame_counter = 0;
					animation_active = true;
				}
				break;

				case SCREEN_ANIMATION:
				animation_active = false;
				frame_counter++;

				// Анимация квадратов
				for (uint8_t i = 0; i < NUM_SQUARES; i++) {
					if (squares[i].y > -4) {
						if (frame_counter >= squares[i].start_delay) {
							animation_active = true;
							squares[i].y -= squares[i].speed_y;
							
							if ((frame_counter + i) % 3 == 0) {
								if (squares[i].drift_x == 1)       squares[i].drift_x = -1;
								else if (squares[i].drift_x == -1) squares[i].drift_x = 0;
								else                               squares[i].drift_x = 1;
							}
							squares[i].x += squares[i].drift_x;

							if (squares[i].x < 0)   squares[i].x = 0;
							if (squares[i].x > 124) squares[i].x = 124;

							if (squares[i].y >= 0 && squares[i].y < DISPLAY_HEIGHT) {
								gfx_mono_draw_filled_rect((gfx_coord_t)squares[i].x, (gfx_coord_t)squares[i].y, 4, 4, GFX_PIXEL_SET);
							}
							} else {
							animation_active = true;
						}
					}
				}

				// Анимация самолета
				if (plane_x > -PLANE_WIDTH) {
					animation_active = true;
					draw_plane(plane_x);
					plane_x -= 2;
				}

				// Если вся анимация завершена, переходим в интерактивное меню логов
				if (!animation_active) {
					current_state = SCREEN_LOGS;
					log_counter = 0;
					if (xButtonQueue != NULL) {
						xQueueReset(xButtonQueue);
					}
				}
				break;

				case SCREEN_LOGS:
				{
					log_record_t current_log;
					char log_time_str[12];
					uint32_t total_records = logger_get_total_records();

					// 1. Отрисовка данных на основе чтения из Flash
					if (total_records > 0 && logger_read_by_index((uint32_t)log_counter, &current_log))
					{
						seconds_to_time_string(current_log.timestamp, log_time_str, sizeof(log_time_str));
						
						int16_t temp_int = (int16_t)current_log.temperature;
						int16_t temp_frac = (int16_t)((current_log.temperature - temp_int) * 10);
						if (temp_frac < 0) temp_frac = -temp_frac;

						// Первая строка: Индекс записи и температура
						snprintf(text_buffer, sizeof(text_buffer), "N%02d T:%3d.%1dC", log_counter, temp_int, temp_frac);
						gfx_mono_draw_string(text_buffer, 2, 2, &sysfont);
						
						// Вторая строка: Распарсенное время сохранения записи
						snprintf(text_buffer, sizeof(text_buffer), "TM: %s", log_time_str);
						gfx_mono_draw_string(text_buffer, 2, 18, &sysfont);
					}
					else
					{
						// Состояние пустой памяти или сбоя шины/чтения
						gfx_mono_draw_string("NO LOG DATA", 25, 4, &sysfont);
						gfx_mono_draw_string("B3: Exit Menu", 20, 18, &sysfont);
					}

					// 2. Обработка нажатий на кнопки (только внутри экрана логов)
					if (xButtonQueue != NULL && xQueueReceive(xButtonQueue, &received_event, 0) == pdPASS)
					{
						switch (received_event)
						{
							case BTN_EVENT_1_CLICK:
							if (total_records > 0) {
								log_counter++;
								if ((uint32_t)log_counter >= total_records) {
									log_counter = 0; // Зацикливание вперед
								}
							}
							break;
							
							case BTN_EVENT_2_CLICK:
							if (total_records > 0) {
								log_counter--;
								if (log_counter < 0) {
									log_counter = (int16_t)total_records - 1; // Зацикливание назад
								}
							}
							break;
							
							case BTN_EVENT_3_CLICK:
							// Возврат в основной цикл автоматической прокрутки
							state_timer_ms = 0;
							current_state = SCREEN_CLOCK;
							if (xButtonQueue != NULL) {
								xQueueReset(xButtonQueue);
							}
							break;
							
							default:
							break;
						}
					}
				}
				break;

				default:
				current_state = SCREEN_CLOCK;
				break;
			}

			refresh_display();
			xSemaphoreGive(xBufferMutex); // Освобождаем мьютекс фреймбуфера
		}
		
		// Стабильные ~33 кадра в секунду (период таски 30 мс)
		vTaskDelay(pdMS_TO_TICKS(30));
	}
}



/* ========================================================================== */
/* ЗАДАЧА 3: СЧЕТЧИК ВРЕМЕНИ И СЕНСОР (РАЗ В СЕКУНДУ)                        */
/* ========================================================================== */
void vSensorClockTask(void *pvParameters)
{
	(void)pvParameters;
	TickType_t xLastWakeTime;
	const TickType_t xPeriod = pdMS_TO_TICKS(1000);
	
	xLastWakeTime = xTaskGetTickCount();

	for (;;)
	{
		vTaskDelayUntil(&xLastWakeTime, xPeriod);
		
		soft_clock_tick();
		
		uint16_t raw_temperature = Get_Temperature();
		if (raw_temperature != 0xFFFF) {
			int16_t actual_temp = (int16_t)raw_temperature >> 4;
			global_temp_cel = (int16_t)((float)actual_temp * 0.0625f);
			global_temp_error = false;
			} else {
			global_temp_error = true;
		}
	}
}

/* ========================================================================== */
/* ЕДИНАЯ ФУНКЦИЯ ЗАПУСКА ПРИЛОЖЕНИЯ                                         */
/* ========================================================================== */
void app_init_tasks(void)
{
	// 1. Создаем очередь кнопок
	xButtonQueue = xQueueCreate(5, sizeof(btn_event_t));
	
	// 2. Инициализируем железо кнопок
	init_buttons_hardware();

	// 3. Создаем задачи приложения
	if (xButtonQueue != NULL) {
		xTaskCreate(vOledTask, (const signed char *)"OLED", 512, NULL, 1, NULL);
		xTaskCreate(vSensorClockTask, (const signed char *)"SENS_CLK", 256, NULL, 2, NULL);
		xTaskCreate(vButtonScanTask, (const signed char *)"BTN_SCAN", 128, NULL, 3, NULL);
	}
}