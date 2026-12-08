//AVKrobotics

#include "button_task.h"

// Используем тип xQueueHandle, соответствующий FreeRTOS v7.4.2
xQueueHandle xButtonQueue = NULL;

// Аппаратная инициализация пинов (вызывается перед стартом ОС)
void init_buttons_hardware(void)
{
	struct port_config pin_conf;
	
	// Получаем дефолтную конфигурацию (она сбросит лишние флаги)
	port_get_config_defaults(&pin_conf);
	
	// Настраиваем строго как вход с подтяжкой
	pin_conf.direction = PORT_PIN_DIR_INPUT;
	pin_conf.input_pull = PORT_PIN_PULL_UP;

	// Физически записываем конфигурацию в регистры контроллера
	port_pin_set_config(PIN_PB00, &pin_conf); // BUTTON1
	port_pin_set_config(PIN_PB01, &pin_conf); // BUTTON2
	port_pin_set_config(PIN_PA27, &pin_conf); // BUTTON3

	// ЖЕСТКИЙ ХАК ДЛЯ СТАРОГО ASF: принудительно взводим Pull-Up.
	// В архитектуре SAMD регистрация подтяжки PULL_UP активируется только тогда,
	// когда в регистр OUT для этого входного пина записана единица!
	port_pin_set_output_level(PIN_PB00, true);
	port_pin_set_output_level(PIN_PB01, true);
	port_pin_set_output_level(PIN_PA27, true);
}

// Высокоприоритетная задача сканирования кнопок
void vButtonScanTask(void *pvParameters)
{
	(void)pvParameters;
	btn_event_t evt;
	
	bool last_b1 = true;
	bool last_b2 = true;
	bool last_b3 = true;

	for (;;) {
		bool current_b1 = port_pin_get_input_level(PIN_PB00);
		bool current_b2 = port_pin_get_input_level(PIN_PB01);
		bool current_b3 = port_pin_get_input_level(PIN_PA27);

		evt = BTN_EVENT_NONE;

		if (last_b1 && !current_b1) {
			evt = BTN_EVENT_1_CLICK;
		}
		else if (last_b2 && !current_b2) {
			evt = BTN_EVENT_2_CLICK;
		}
		else if (last_b3 && !current_b3) {
			evt = BTN_EVENT_3_CLICK;
		}

		// Теперь xButtonQueue распознается как корректный указатель (тип xQueueHandle)
		if (evt != BTN_EVENT_NONE && xButtonQueue != NULL) {
			xQueueSendToBack(xButtonQueue, &evt, 0);
		}

		last_b1 = current_b1;
		last_b2 = current_b2;
		last_b3 = current_b3;

		vTaskDelay(20 / portTICK_RATE_MS);
	}
}