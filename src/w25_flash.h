#ifndef W25_FLASH_H_
#define W25_FLASH_H_

// 1. Главный инклуд ASF — дает компилятору функции spi_..., port_... и типы данных
#include <asf.h>

// 2. Инклуды FreeRTOS 7.x
#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"
#include <spi.h>  // <-- ДОБАВЬТЕ ЭТУ СТРОЧКУ! Она принудительно заставит компилятор прочитать функции SPI
#include <spi_interrupt.h> //
// 3. Аппаратная привязка пина CS (Измените PIN_PA17 на ваш реальный пин, если он другой!)
#define W25_CS_PIN            PIN_PA17

// 4. Опкоды (команды) управления Flash-памятью Winbond
#define W25_CMD_WRITE_ENABLE  0x06
#define W25_CMD_READ_STATUS1  0x05
#define W25_CMD_READ_DATA     0x03
#define W25_CMD_PAGE_PROGRAM  0x02
#define W25_CMD_SECTOR_ERASE  0x20
#define W25_CMD_READ_ID       0x90

// Глобальный дескриптор мьютекса для старой FreeRTOS
extern xSemaphoreHandle xSPIMutex;

// 5. Строгие прототипы функций (должны копейка в копейку совпадать с .c файлом)
void w25_init(void);
uint16_t w25_read_id(void);
void w25_erase_sector(uint32_t sector_address);
void w25_write_page(uint32_t page_address, uint8_t* buffer, uint16_t length);
void w25_read_data(uint32_t address, uint8_t* buffer, uint16_t length);

#endif /* W25_FLASH_H_ */