/**
 * \file
 *
 * \brief Empty user application template
 *
 */

/**
 * \mainpage User Application template doxygen documentation
 *
 * \par Empty user application template
 *
 * This is a bare minimum user application template.
 *
 * For documentation of the board, go \ref group_common_boards "here" for a link
 * to the board-specific documentation.
 *
 * \par Content
 *
 * -# Include the ASF header files (through asf.h)
 * -# Minimal main function that starts with a call to system_init()
 * -# Basic usage of on-board LED and button
 * -# "Insert application code here" comment
 *
 */

/*
 * Include header files for all drivers that have been imported from
 * Atmel Software Framework (ASF).
 */
 /**
 * Support and FAQ: visit <a href="http://www.atmel.com/design-support/">Atmel Support</a>
 */
//AVKrobotics
#include "main.h"
#include "clock_app.h"
#include "delay.h"
#include <stdio.h>
#include "temper.h"
#include "conf_at30tse75x.h"
#include "sd_diag.h"
#include "peripherals.h"
#include "w25_flash.h"
#include "logger.h"
#include "task_app.h"    // Подключаем заголовочный файл нашего центрального модуля задач
#include "flash_test.h"

// ==========================================================================
// ГЛОБАЛЬНЫЕ ОБЪЕКТЫ И ПЕРЕМЕННЫЕ
// ==========================================================================
struct soft_time_t current_time = {
	.second = 0, .minute = 0, .hour = 12,
	.day = 19, .month = 5, .year = 2026
};

int16_t global_temp_cel = 0;
bool global_temp_error = true;
uint8_t my_framebuffer[512];
struct i2c_master_module i2c_master_instance;

// FATFS и файлы лога
FATFS fs;
FIL log_file;
volatile bool g_sd_card_ok = false;

// Хэндлы ресурсов FreeRTOS
SemaphoreHandle_t xBufferMutex = NULL;

// Внешние задачи логгера (если они лежат в logger.c)
extern void vSdLogTask(void *pvParameters);

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName);
int _write(int file, char *ptr, int len);
int _read(int file, char *ptr, int len);
// Прототип задачи навигации меню (чтобы main его видел)
//void vMenuNavigationTask(void *pvParameters);

// ==========================================================================
// ГЛАВНАЯ ФУНКЦИЯ MAIN
// ========================================================================
int main(void)
{
	// 1. Стандартная инициализация платформы ASF SAMD20
	system_init();
	delay_init();
	board_init();
	w25_init();
	// 2. Наш чистый старт аппаратных интерфейсов (I2C, SPI_0 для SD/OLED, SPI_1 для W25)
	init_all_peripherals();
	
	// 3. Инициализация графического движка и самого дисплея OLED
	gfx_mono_init();
	gfx_mono_set_framebuffer(my_framebuffer);
	ssd1306_init();    // Контроллер экрана запущен аппаратно!
	configure_i2c();   // Шина термометра готова к старту!

	/* --- ВИЗУАЛЬНЫЙ СТАРТОВЫЙ ТЕСТ ЭКРАНА ДО ДИАГНОСТИКИ SD --- */
	gfx_mono_draw_filled_rect(0, 0, 128, 32, GFX_PIXEL_CLR);
	gfx_mono_draw_string("OLED SCREEN: OK", 10, 12, &sysfont);
	refresh_display();
	delay_ms(1500);
	/* --------------------------------------------------------- */
	
	// =========================================================
	// ШАГ 4: ИЗОЛИРОВАННЫЙ ТЕСТ W25 С ДИАГНОСТИКОЙ КОДОВ
	// =========================================================
	gfx_mono_draw_filled_rect(0, 0, 128, 32, GFX_PIXEL_CLR);
	gfx_mono_draw_string("TESTING W25...", 10, 12, &sysfont);
	refresh_display();
	
	uint8_t w25_test_result = flash_test_run_diagnostic();
	
	if (w25_test_result == 0) {
		gfx_mono_draw_filled_rect(0, 0, 128, 32, GFX_PIXEL_CLR);
		gfx_mono_draw_string("W25 FLASH: OK", 10, 12, &sysfont);
		refresh_display();
		delay_ms(1500);
		
		//w25_init();
		logger_init();
		logger_control_test_write();
	}
	else {
		// Формируем строку с кодом ошибки (например: "ERR: 1", "ERR: 2")
		char err_str[12];
		snprintf(err_str, sizeof(err_str), "W25 ERR: %d", w25_test_result);
		
		gfx_mono_draw_filled_rect(0, 0, 128, 32, GFX_PIXEL_CLR);
		gfx_mono_draw_string(err_str, 10, 12, &sysfont);
		refresh_display();
		while(1); // Зависаем
	}
	// =========================================================
	// =========================================================
	
	// 5. Запуск пошаговой безопасной диагностики SD-карты
	bool sd_is_ready = run_sd_diagnostic(&fs);
	g_sd_card_ok = sd_is_ready;

	if (!g_sd_card_ok) {
		gfx_mono_draw_filled_rect(0, 0, 128, 32, GFX_PIXEL_CLR);
		gfx_mono_draw_string("SD SKIP -> START OS", 0, 12, &sysfont);
		refresh_display();
		delay_ms(1000);
		} else {
		gfx_mono_draw_filled_rect(0, 0, 128, 32, GFX_PIXEL_CLR);
		gfx_mono_draw_string("SD CARD: OK", 20, 12, &sysfont);
		refresh_display();
		delay_ms(1000);
	}
	
	// ЖЕСТКАЯ ПЕРЕИНИЦИАЛИЗАЦИЯ ШИНЫ ДАТЧИКА
	// Восстанавливает регистры SERCOM I2C после работы SD-драйвера
	configure_i2c();
	delay_ms(10);

	// 6. Создание межзадачных объектов ядра FreeRTOS
	xBufferMutex = xSemaphoreCreateMutex();
	
	if (xBufferMutex != NULL) {
		
		// !!! ИСПРАВЛЕННАЯ АППАРАТНАЯ НАСТРОЙКА ПОРТОВ КНОПОК ПО ТАБЛИЦЕ EXT3 !!!
		struct port_config pin_conf;
		port_get_config_defaults(&pin_conf);
		pin_conf.direction = PORT_PIN_DIR_INPUT;
		pin_conf.input_pull = PORT_PIN_PULL_UP; // Включаем внутренний резистор подтяжки

		// Назначаем реальные ножки процессора SAM D20
		port_pin_set_config(PIN_PA28, &pin_conf); // EXT3 Pin 9  -> Кнопка 1
		port_pin_set_config(PIN_PA02, &pin_conf); // EXT3 Pin 3  -> Кнопка 2
		port_pin_set_config(PIN_PA03, &pin_conf); // EXT3 Pin 4  -> Кнопка 3

		// Фиксируем высокий уровень (активируем Pull-Up в SAMD)
		port_pin_set_output_level(PIN_PA28, true);
		port_pin_set_output_level(PIN_PA02, true);
		port_pin_set_output_level(PIN_PA03, true);

		// Запускаем централизованный пул задач приложения (UI, кнопки, сенсоры)
		app_init_tasks();

		// Дополнительно: Задача записи логов на SD-карту (если карта успешно завелась)
		if (g_sd_card_ok) {
			xTaskCreate(vSdLogTask, (const signed char *)"SD_Log", 512, NULL, 1, NULL);
		}
		
		// !!! ВАЖНО: Выделяем под задачу навигации 300 слов стека (вместо configMINIMAL) !!!
		// Это защитит FreeRTOS от падения при вызове snprintf
		//xTaskCreate(vMenuNavigationTask, "MenuNav", 300, NULL, tskIDLE_PRIORITY + 1, NULL);
		
		// ПЕРЕДАЕМ УПРАВЛЕНИЕ ЯДРУ ОПЕРАЦИОННОЙ СИСТЕМЫ
		vTaskStartScheduler();
	}

	// Если мы оказались здесь — у микроконтроллера кончилась RAM под кучу (Heap)
	gfx_mono_draw_filled_rect(0, 0, 128, 32, GFX_PIXEL_CLR);
	gfx_mono_draw_string("OS HEAP OVERFLOW!", 5, 12, &sysfont);
	refresh_display();

	for (;;);
}

// Перехватчик критического переполнения стека FreeRTOS
// Хук переполнения стека для отладки стабильности FreeRTOS
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
	(void)xTask;
	(void)pcTaskName;
	for (;;);
}

// ==========================================================================
// ЗАГЛУШКИ ДЛЯ СИСТЕМНЫХ ВЫЗОВОВ LIBC (ВНЕ ТЕЛА MAIN)
// ==========================================================================
int _write(int file, char *ptr, int len)
{
	return len;
}

int _read(int file, char *ptr, int len)
{
	return 0;
}

// ==========================================================================
// НИЗКОУРОВНЕВЫЕ СИСТЕМНЫЕ ФУНКЦИИ БЕЗ ДУБЛИРОВАНИЯ
// ==========================================================================

// Постраничное выталкивание кадра в SSD1306
void refresh_display(void)
{
	gfx_mono_color_t page_buffer[128];
	for (uint8_t page = 0; page < 4; page++) {
		gfx_mono_framebuffer_get_page(page_buffer, page, 0, 128);
		ssd1306_write_command(0xB0 + page);
		ssd1306_write_command(0x00);
		ssd1306_write_command(0x10);
		for (uint16_t i = 0; i < 128; i++) {
			ssd1306_write_data(page_buffer[i]);
		}
	}
}

// Инициализация модуля I2C (SERCOM) для термометра AT30TSE75x
void configure_i2c(void)
{
	struct i2c_master_config config_i2c;
	i2c_master_get_config_defaults(&config_i2c);
	config_i2c.pinmux_pad0 = AT30TSE_PINMUX_PAD0;
	config_i2c.pinmux_pad1 = AT30TSE_PINMUX_PAD1;
	config_i2c.buffer_timeout = 10000;

	i2c_master_init(&i2c_master_instance, AT30TSE_SERCOM, &config_i2c);
	i2c_master_enable(&i2c_master_instance);
}

// ==========================================================================
// РАБОЧАЯ RTOS-ЗАДАЧА ЗАПИСИ ДАННЫХ НА SD
// ==========================================================================
void vSdLogTask(void *pvParameters)
{
	(void)pvParameters;
	uint16_t raw_temperature;

	// Если карта сломана, мы мягко покажем это внутри ОС
	if (!g_sd_card_ok) {
		// Занимаем мутекс экрана, чтобы не мешать часам
		if (xSemaphoreTake(xBufferMutex, portMAX_DELAY) == pdTRUE) {
			gfx_mono_draw_filled_rect(0, 0, 128, 32, GFX_PIXEL_CLR);
			gfx_mono_draw_string("SD CARD BYPASS", 15, 12, &sysfont);
			refresh_display();
			
			xSemaphoreGive(xBufferMutex);
		}
		
		// Даем системе поработать с этой надписью 3 секунды.
		// Часы в это время УЖЕ БУДУТ ИДТИ в соседней задаче!
		vTaskDelay(3000 / portTICK_RATE_MS);
		
		// Теперь полностью удаляем задачу логгера, она больше не нужна
		vTaskDelete(NULL);
	}

	// --- Ниже идет стандартный цикл работы, если карта исправна ---
	while (1) {
		vTaskDelay(60000 / portTICK_RATE_MS);
		// ... ваш код записи на SD ...
	}
}





//интеграции в вашу FreeRTOS задачу управления экраном/кнопками:

/*
void vMenuNavigationTask(void *pvParameters)
{
	(void)pvParameters;
	btn_event_t received_event;
	
	// Переменная счетчика (static сохраняет значение между просыпаниями задачи)
	static int16_t log_counter = 0;
	char display_buffer[24]; // Буфер для сборки строки перед выводом на экран

	for (;;) {
		// Задача засыпает тут, пока очередь xButtonQueue пуста
		if (xQueueReceive(xButtonQueue, &received_event, portMAX_DELAY) == pdPASS) {
			
			switch (received_event) {
				
				case BTN_EVENT_3_CLICK:
				// !!! КНОПКА ПРЕРЫВАНИЯ ПРОЦЕССА !!!
				xSemaphoreTake(xBufferMutex, portMAX_DELAY);
				gfx_mono_draw_filled_rect(0, 0, 128, 32, GFX_PIXEL_CLR);
				gfx_mono_draw_string("PROCESS ABORTED!", 10, 12, &sysfont);
				refresh_display();
				xSemaphoreGive(xBufferMutex);
				
				log_counter = 0; // Сбрасываем счетчик в ноль
				break;

				case BTN_EVENT_1_CLICK:
				// Нажата Button 1 -> Шаг вперед (увеличиваем число)
				log_counter++;
				if (log_counter > 99) log_counter = 99;

				// Собираем строку: текст + текущее число
				snprintf(display_buffer, sizeof(display_buffer), "LOG NUM: %02d", log_counter);

				xSemaphoreTake(xBufferMutex, portMAX_DELAY);
				gfx_mono_draw_filled_rect(0, 0, 128, 32, GFX_PIXEL_CLR);
				gfx_mono_draw_string(display_buffer, 10, 12, &sysfont);
				refresh_display();
				xSemaphoreGive(xBufferMutex);
				break;

				case BTN_EVENT_2_CLICK:
				// Нажата Button 2 -> Шаг назад (уменьшаем число)
				log_counter--;
				if (log_counter < 0) log_counter = 0;

				// Собираем строку для шага назад
				snprintf(display_buffer, sizeof(display_buffer), "LOG NUM: %02d", log_counter);

				xSemaphoreTake(xBufferMutex, portMAX_DELAY);
				gfx_mono_draw_filled_rect(0, 0, 128, 32, GFX_PIXEL_CLR);
				gfx_mono_draw_string(display_buffer, 10, 12, &sysfont);
				refresh_display();
				xSemaphoreGive(xBufferMutex);
				break;
				
				default:
				break;
			}
		}
	}
*/








