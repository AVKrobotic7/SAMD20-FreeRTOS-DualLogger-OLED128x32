#ifndef LOGGER_H_
#define LOGGER_H_

#include <asf.h>
#include <stdbool.h>

// Начальный и конечный адреса во Flash W25 для логов (выделяем первые 256 КБ для примера)
#define LOG_START_ADDRESS     0x00000000
#define LOG_END_ADDRESS       0x00040000 
#define W25_SECTOR_SIZE       4096

// Структура записи (размер строго 32 байта для легкого выравнивания в страницах по 256 байт)
typedef struct {
    uint32_t timestamp;     // Время Unix-timestamp или счетчик секунд RTC
    float temperature;      // Значение температуры
    uint16_t status_flags;  // Системные флаги/ошибки
    uint8_t reserved[22];   // Паддинг (выравнивание до 32 байт)
} log_record_t;

// Публичные функции модуля логгера
void logger_init(void);
void logger_write_new(float temp, uint32_t time_sec);
bool logger_read_by_index(uint32_t index, log_record_t* out_record);
uint32_t logger_get_total_records(void);
// Функция контроля: принудительная запись тестовой структуры
void logger_control_test_write(void);

#endif /* LOGGER_H_ */