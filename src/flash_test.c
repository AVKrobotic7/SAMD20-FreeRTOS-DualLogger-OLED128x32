//AVKrobotics

#include "flash_test.h"
#include "w25_flash.h"
#include "logger.h"
#include <string.h>

#ifndef LOG_START_ADDRESS
#define LOG_START_ADDRESS 0x00000000
#endif

// Теперь функция возвращает uint8_t: 0 - УСПЕХ, иначе - КОД ОШИБКИ
uint8_t flash_test_run_diagnostic(void) {
	log_record_t source_records[3];
	log_record_t read_records[3];
	
	memset(source_records, 0, sizeof(source_records));
	memset(read_records, 0, sizeof(read_records));
	
	source_records[0].timestamp = 3600;
	source_records[0].temperature = 12.3f;
	source_records[0].status_flags = 0xAA55;
	
	source_records[1].timestamp = 7200;
	source_records[1].temperature = 45.6f;
	source_records[1].status_flags = 0xBB66;
	
	source_records[2].timestamp = 10800;
	source_records[2].temperature = -7.8f;
	source_records[2].status_flags = 0xCC77;

	// 1. Проверка связи по JEDEC ID
	// Winbond должен вернуть Manufacturer ID = 0xEF. Если там 0x00 или 0xFF — шина SPI «мертва».
	uint16_t flash_id = w25_read_id();
	if ((flash_id >> 8) != 0xEF) {
		return 1; // ОШИБКА 1: Нет связи с чипом по SPI (неверный ID)
	}
	
	// 2. Стирание сектора
	w25_erase_sector(LOG_START_ADDRESS);
	
	// 3. Проверка стирания (ожидаем все 0xFF)
	uint8_t erase_check[16];
	w25_read_data(LOG_START_ADDRESS, erase_check, 16);
	for (int i = 0; i < 16; i++) {
		if (erase_check[i] != 0xFF) {
			return 2; // ОШИБКА 2: Сектор не стирается (память залочена или пин WP на земле)
		}
	}
	
	// 4. Запись тестовых структур
	uint32_t current_addr = LOG_START_ADDRESS;
	for (int i = 0; i < 3; i++) {
		w25_write_page(current_addr, (uint8_t*)&source_records[i], sizeof(log_record_t));
		current_addr += sizeof(log_record_t);
	}
	
	// 5. Чтение данных обратно
	current_addr = LOG_START_ADDRESS;
	for (int i = 0; i < 3; i++) {
		w25_read_data(current_addr, (uint8_t*)&read_records[i], sizeof(log_record_t));
		current_addr += sizeof(log_record_t);
	}
	
	// 6. Сравнение данных
	for (uint32_t i = 0; i < sizeof(source_records); i++) {
		if (((uint8_t*)source_records)[i] != ((uint8_t*)read_records)[i]) {
			return 3; // ОШИБКА 3: Ошибка верификации (записали одно, прочитали нули или мусор)
		}
	}
	
	return 0; // ВСЕ ОТЛИЧНО
}

