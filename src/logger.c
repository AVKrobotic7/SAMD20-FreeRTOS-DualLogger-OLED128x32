#include "logger.h"
#include "w25_flash.h"

static uint32_t current_write_addr = LOG_START_ADDRESS;
static uint32_t total_records_count = 0;

// Внутренняя функция: поиск первой чистой ячейки (где timestamp == 0xFFFFFFFF)
static uint32_t find_next_write_address(void) {
    uint32_t addr = LOG_START_ADDRESS;
    uint32_t test_time;
    uint32_t count = 0;
    
    while (addr < LOG_END_ADDRESS) {
        // Читаем только первые 4 байта (timestamp), чтобы не тратить время
        w25_read_data(addr, (uint8_t*)&test_time, 4);
        
        if (test_time == 0xFFFFFFFF) {
            total_records_count = count;
            return addr; // Нашли свободное место
        }
        
        count++;
        addr += sizeof(log_record_t);
    }
    
    // Если вся память забита логами и свободных мест нет
    total_records_count = count;
    return LOG_START_ADDRESS; // Возвращаемся в начало (перезапись)
}

// Инициализация логгера при старте системы
void logger_init(void) {
    w25_init(); // Инициализируем SPI флешку
    current_write_addr = find_next_write_address();
}

// Запись нового лога
void logger_write_new(float temp, uint32_t time_sec) {
    log_record_t record;
    memset(&record, 0, sizeof(log_record_t));
    
    record.timestamp = time_sec;
    record.temperature = temp;
    record.status_flags = 0x0000; // Резерв под статусы
    
    // Если адрес совпадает с началом сектора, его нужно предварительно стереть
    if ((current_write_addr % W25_SECTOR_SIZE) == 0) {
        w25_erase_sector(current_write_addr);
    }
    
    // Пишем структуру в память
    w25_write_page(current_write_addr, (uint8_t*)&record, sizeof(log_record_t));
    
    // Инкрементируем адрес и счетчик
    current_write_addr += sizeof(log_record_t);
    total_records_count++;
    
    // Защита от выхода за границы выделенной области логов (зацикливание кольца)
    if (current_write_addr >= LOG_END_ADDRESS) {
        current_write_addr = LOG_START_ADDRESS;
    }
}

// Чтение лога по индексу (0 - самый старый лог, 1 - следующий и т.д.)
bool logger_read_by_index(uint32_t index, log_record_t* out_record) {
    if (index >= total_records_count) {
        return false; // Запросили индекс, до которого логи еще не дошли
    }
    
    uint32_t target_addr = LOG_START_ADDRESS + (index * sizeof(log_record_t));
    
    if (target_addr >= LOG_END_ADDRESS) {
        return false; // Дополнительный предохранитель границ памяти
    }
    
    w25_read_data(target_addr, (uint8_t*)out_record, sizeof(log_record_t));
    
    // Если запись пустая (вдруг память стерта), возвращаем ошибку чтения
    if (out_record->timestamp == 0xFFFFFFFF) {
        return false;
    }
    
    return true;
}

// Узнать общее количество сохраненных записей
uint32_t logger_get_total_records(void) {
    return total_records_count;
}


// Функция контроля: принудительно пишет 3 тестовые записи для проверки чтения
void logger_control_test_write(void) {
	// Если мы хотим протестировать запись "с чистого листа", можно стереть первый сектор.
	// Но так как у вас реализован автоматический поиск адреса, мы можем писать прямо текущий адрес!
	
	// Запись 1: Нулевые/базовые значения (00:00:00, 0.0°C)
	logger_write_new(0.0f, 0);
	
	// Запись 2: Комнатная температура (12:00:00, 23.5°C)
	// 12 часов * 3600 секунд = 43200
	logger_write_new(23.5f, 43200);
	
	// Запись 3: Повышенная температура (18:30:15, 36.6°C)
	// 18*3600 + 30*60 + 15 = 64800 + 1800 + 15 = 66615
	logger_write_new(36.6f, 66615);
}

