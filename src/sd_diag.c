//AVKrobotics 2026
//AVKrobotics 2026
#include <asf.h>
#include "sd_diag.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h> // Для функции abs()

// --- ПРЯМАЯ ДЕКЛАРАЦИЯ ВНЕШНИХ СТРУКТУР И ФУНКЦИЙ ДЛЯ КОМПИЛЯТОРА ---
#define DISPLAY_HEIGHT 32

// Описываем структуру времени, чтобы sd_diag.c знал её внутреннее устройство
struct calendar_date_time {
	uint8_t second;
	uint8_t minute;
	uint8_t hour;
	uint8_t day;
	uint8_t month;
	uint16_t year;
};

// Указываем, что переменная времени и функция обновления экрана находятся в main.c
extern struct calendar_date_time current_time;
extern void refresh_display(void);

// Оставляем глобальный хэндл файла ASF FatFS
extern FIL log_file;

/* ========================================================================== */
/*                      ПОЛНАЯ ДИАГНОСТИКА СТАРТА SD                          */
/* ========================================================================== */
bool run_sd_diagnostic(FATFS *fs_ptr)
{
	char result_buf[24];
	bool is_ok = false;
	
	// Локальные переменные для безопасной работы в RTOS-среде
	FRESULT local_fr;
	UINT local_bytes_written = 0;

	gfx_mono_draw_filled_rect(0, 0, 128, DISPLAY_HEIGHT, GFX_PIXEL_CLR);
	gfx_mono_draw_string("SD DIAGNOSTIC...", 5, 0, &sysfont);
	refresh_display();
	delay_ms(500);

	// --- ЕТАП 1 & 2 ---
	gfx_mono_draw_string("1. CD: FORCED ON", 0, 8, &sysfont);
	
	struct port_config diag_pin_conf;
	port_get_config_defaults(&diag_pin_conf);
	diag_pin_conf.direction = PORT_PIN_DIR_OUTPUT;
	diag_pin_conf.input_pull = PORT_PIN_PULL_NONE;
	port_pin_set_config(PIN_PA05, &diag_pin_conf);
	port_pin_set_output_level(PIN_PA05, false);
	
	gfx_mono_draw_string("2. CS PA05: ACTIVE", 0, 16, &sysfont);
	refresh_display();
	delay_ms(500);

	// --- ЕТАП 3: СТАРТ СТЕКУ ---
	gfx_mono_draw_filled_rect(0, 0, 128, DISPLAY_HEIGHT, GFX_PIXEL_CLR);
	gfx_mono_draw_string("3. Starting Stack..", 0, 0, &sysfont);
	refresh_display();
	
	sd_mmc_init();
	delay_ms(200);
	
	// --- ЕТАП 4: МОНТУВАННЯ ---
	local_fr = f_mount(0, fs_ptr);
	
	if (local_fr == FR_OK) {
		gfx_mono_draw_string("4. Mount: SUCCESS", 0, 8, &sysfont);
		refresh_display();
		delay_ms(500);

		// --- ЕТАП 5: ЗАПИС ТЕСТУ ---
		local_fr = f_open(&log_file, "LOG", FA_WRITE | FA_CREATE_ALWAYS);

		if (local_fr == FR_OK) {
			char test_str[] = "--- System Init Log OK ---\r\n";
			local_fr = f_write(&log_file, test_str, (UINT)strlen(test_str), &local_bytes_written);
			
			if (local_fr == FR_OK && local_bytes_written > 0) {
				f_sync(&log_file);
				snprintf(result_buf, sizeof(result_buf), "5. WRITE: SUCCESS!");
				is_ok = true;
				} else {
				snprintf(result_buf, sizeof(result_buf), "5. WRITE ERR: %d", local_fr);
				is_ok = false;
			}
			f_close(&log_file);
			} else {
			snprintf(result_buf, sizeof(result_buf), "5. OPEN ERR: %d", local_fr);
			is_ok = false;
		}
		} else {
		snprintf(result_buf, sizeof(result_buf), "4. Mount ERR: %d", local_fr);
		is_ok = false;
	}
	
	gfx_mono_draw_string(result_buf, 0, 16, &sysfont);
	refresh_display();
	delay_ms(2000);
	
	return is_ok;
}

/* ========================================================================== */
/*                ПОТОКОБЕЗОПАСНАЯ ФУНКЦИЯ ЗАПИСИ ДАННЫХ                      */
/* ========================================================================== */
void log_data_to_sd(int16_t temp_scaled)
{
	FRESULT local_fr;
	UINT local_bytes_written = 0;
	char log_buffer[64];

	// Открываем файл лога (создаем, если его нет)
	local_fr = f_open(&log_file, "LOG", FA_WRITE | FA_OPEN_ALWAYS);
	
	if (local_fr == FR_OK) {
		// Смещаем указатель в самый конец файла для дозаписи данных
		f_lseek(&log_file, log_file.fsize);

		// Форматируем строку: ЧЧ:ММ:СС;ДД/ММ/ГГГГ;Температура.Дробь
		snprintf(log_buffer, sizeof(log_buffer), "%02d:%02d:%02d;%02d/%02d/%04d;%d.%d\r\n",
		current_time.hour, current_time.minute, current_time.second,
		current_time.day, current_time.month, current_time.year,
		temp_scaled / 10, abs(temp_scaled % 10));

		// Физическая запись строки на карту
		local_fr = f_write(&log_file, log_buffer, (UINT)strlen(log_buffer), &local_bytes_written);
		
		if (local_fr == FR_OK && local_bytes_written > 0) {
			f_sync(&log_file); // Сбрасываем кэш FatFS из RAM на карту
		}
		
		f_close(&log_file); // Закрываем файл, сохраняя дескрипторы
	}
}

