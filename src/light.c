#include "light.h"
#include <adc.h> // Подключаем драйвер АЦП из ASF Wizard

// Глобальный экземпляр для программного модуля АЦП
struct adc_module adc_instance;

// Инициализация модуля АЦП для датчика освещенности
void light_init(void)
{
	struct adc_config config_adc;
	adc_get_config_defaults(&config_adc);

	// Настройка опорного напряжения (VCC/2) и разрешения (12 бит: значения от 0 до 4095)
	config_adc.reference       = ADC_REFERENCE_INTVCC1;
	config_adc.clock_prescaler = ADC_CLOCK_PRESCALER_DIV16;
	config_adc.resolution      = ADC_RESOLUTION_12BIT;

	// Датчик на плате IO1 подключен к аналоговому каналу 3 (Пин PA03)
	config_adc.positive_input  = ADC_POSITIVE_INPUT_PIN3;

	// Инициализируем и включаем модуль АЦП
	adc_init(&adc_instance, ADC, &config_adc);
	adc_enable(&adc_instance);
}

// Функция считывает датчик и возвращает освещенность в процентах (0%..100%)
uint8_t get_light_percentage(void)
{
	uint16_t result = 0;

	// Запускаем преобразование АЦП
	adc_start_conversion(&adc_instance);

	// Ждем, пока АЦП закончит измерение
	while (adc_read(&adc_instance, &result) == STATUS_BUSY) {
		// Ожидание окончания замера
	}

	// Переводим 12-битное значение (0..4095) в проценты (0..100)
	// В зависимости от ревизии платы IO1:
	// Если при ярком свете значение падает к 0, используйте формулу: 100 - ((uint32_t)result * 100 / 4095)
	uint8_t percent = (uint32_t)result * 100 / 4095;

	return percent;
}

// Оставляем пустышку, если эта функция всё еще вызывается в циклах задержки анимации/часов
void process_light_and_button(void)
{
	// Больше ничего не делает с кнопкой и LED, просто заглушка для совместимости
}