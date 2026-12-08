//AVKrobotics

#include "w25_flash.h"
#include "peripherals.h"

xSemaphoreHandle xSPIMutex = NULL;

// 1. Исправленный обмен одним байтом
static uint8_t spi_transfer_byte(uint8_t byte_to_send) {
	uint16_t received_data = 0;
	spi_transceive_wait(&spi_w25_instance, (uint16_t)byte_to_send, &received_data);
	return (uint8_t)received_data;
}

// Инициализация драйвера и мьютекса
void w25_init(void) {
	if (xSPIMutex == NULL) {
		xSPIMutex = xSemaphoreCreateMutex();
	}
	port_pin_set_output_level(W25_CS_PIN, true);
}

// Ожидание окончания внутренней операции во Flash (Busy Bit)
static void w25_wait_busy(void) {
	uint8_t status = 0;
	do {
		port_pin_set_output_level(W25_CS_PIN, false);
		spi_transfer_byte(W25_CMD_READ_STATUS1);
		status = spi_transfer_byte(0x00);
		port_pin_set_output_level(W25_CS_PIN, true);
	} while (status & 0x01); // Ждем, пока нулевой бит (BUSY) не станет равен 0
}

// Разрешение записи (команда Write Enable)
static void w25_write_enable(void) {
	port_pin_set_output_level(W25_CS_PIN, false);
	spi_transfer_byte(W25_CMD_WRITE_ENABLE);
	port_pin_set_output_level(W25_CS_PIN, true);
}

// Чтение Manufacturer & Device ID
/*
uint16_t w25_read_id(void) {
	uint16_t id = 0;
	bool use_mutex = (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING);
	
	if (!use_mutex || xSemaphoreTake(xSPIMutex, portMAX_DELAY) == pdTRUE) {
		port_pin_set_output_level(W25_CS_PIN, false);
		
		spi_transfer_byte(W25_CMD_READ_ID);
		spi_transfer_byte(0x00); // 24-bit dummy address
		spi_transfer_byte(0x00);
		spi_transfer_byte(0x00);
		
		id |= (spi_transfer_byte(0x00) << 8); // Manufacturer ID (Winbond = 0xEF)
		id |= spi_transfer_byte(0x00);        // Device ID
		
		port_pin_set_output_level(W25_CS_PIN, true);
		
		if (use_mutex) {
			xSemaphoreGive(xSPIMutex);
		}
	}
	return id;
}
*/
uint16_t w25_read_id(void) {
	// УБРАЛИ МЬЮТЕКС ДЛЯ ТЕСТА
	
	// CS В НОЛЬ (вручную)
	PORT->Group[0].OUTCLR.reg = (1 << 17);
	
	// ПРЯМАЯ ОТПРАВКА БАЙТА
	while (!(SERCOM1->SPI.INTFLAG.reg & SERCOM_SPI_INTFLAG_DRE));
	SERCOM1->SPI.DATA.reg = 0x9F;
	
	// ЧТЕНИЕ
	while (!(SERCOM1->SPI.INTFLAG.reg & SERCOM_SPI_INTFLAG_RXC));
	uint8_t mfg = SERCOM1->SPI.DATA.reg;
	
	// CS В ЕДИНИЦУ
	PORT->Group[0].OUTSET.reg = (1 << 17);
	
	return mfg; // Если вернет 0xEF — связь есть!
}
// Очистка сектора (4 КБ) с обходом мьютекса до старта ОС
void w25_erase_sector(uint32_t sector_address) {
	bool use_mutex = (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING);
	
	if (!use_mutex || xSemaphoreTake(xSPIMutex, portMAX_DELAY) == pdTRUE) {
		w25_wait_busy();
		w25_write_enable();
		
		port_pin_set_output_level(W25_CS_PIN, false);
		spi_transfer_byte(W25_CMD_SECTOR_ERASE);
		spi_transfer_byte((sector_address >> 16) & 0xFF);
		spi_transfer_byte((sector_address >> 8) & 0xFF);
		spi_transfer_byte(sector_address & 0xFF); // <-- ВОТ ЗДЕСЬ ИСПРАВЛЕНО
		port_pin_set_output_level(W25_CS_PIN, true);
		
		w25_wait_busy();
		
		if (use_mutex) {
			xSemaphoreGive(xSPIMutex);
		}
	}
}

// Исправленная запись страницы
void w25_write_page(uint32_t page_address, uint8_t* buffer, uint16_t length) {
	bool use_mutex = (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING);
	
	if (!use_mutex || xSemaphoreTake(xSPIMutex, portMAX_DELAY) == pdTRUE) {
		w25_wait_busy();
		w25_write_enable();
		
		port_pin_set_output_level(W25_CS_PIN, false);
		spi_transfer_byte(W25_CMD_PAGE_PROGRAM);
		spi_transfer_byte((page_address >> 16) & 0xFF);
		spi_transfer_byte((page_address >> 8) & 0xFF);
		spi_transfer_byte(page_address & 0xFF);
		
		// Создаем временный dummy-буфер для приема, чтобы избежать Buffer Overflow в SERCOM
		uint8_t dummy_rx[length];
		spi_transceive_buffer_wait(&spi_w25_instance, buffer, dummy_rx, length);
		
		port_pin_set_output_level(W25_CS_PIN, true);
		w25_wait_busy();
		
		if (use_mutex) {
			xSemaphoreGive(xSPIMutex);
		}
	}
}

// Исправленное чтение массива данных
void w25_read_data(uint32_t address, uint8_t* buffer, uint16_t length) {
	bool use_mutex = (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING);
	
	if (!use_mutex || xSemaphoreTake(xSPIMutex, portMAX_DELAY) == pdTRUE) {
		w25_wait_busy();
		
		port_pin_set_output_level(W25_CS_PIN, false);
		spi_transfer_byte(W25_CMD_READ_DATA);
		spi_transfer_byte((address >> 16) & 0xFF);
		spi_transfer_byte((address >> 8) & 0xFF);
		spi_transfer_byte(address & 0xFF);
		
		// Для чтения создаем dummy-буфер передачи, заполненный нулями.
		// Это заставит SERCOM аппаратно тактовать линию MOSI, вынуждая Flash отдавать данные.
		uint8_t dummy_tx[length];
		memset(dummy_tx, 0x00, length);
		
		spi_transceive_buffer_wait(&spi_w25_instance, dummy_tx, buffer, length);
		
		port_pin_set_output_level(W25_CS_PIN, true);
		
		if (use_mutex) {
			xSemaphoreGive(xSPIMutex);
		}
	}
}



