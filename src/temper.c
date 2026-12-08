#include "temper.h"

// Оголошуємо зовнішній модуль I2C, який має бути ініціалізований у main.c
extern struct i2c_master_module i2c_master_instance;

/**
 * \brief Зчитує "сирі" 16-бітні дані температури з датчика через I2C.
 * \return 16-бітне значення (MSB + LSB) або 0xFFFF у випадку помилки.
 */
uint16_t Get_Temperature(void) 
{
    uint8_t tx_reg = AT30TSE_REG_TEMP; // Перемінна для зберігання адреси регістру (0x00)
    uint8_t rx_buff[2] = {0, 0};       // Буфер для приймання 2 байт від датчика
    
    /* 1. Підготовка пакету для запису (вказівка регістру для читання) */
    struct i2c_master_packet write_transfer = {
        .address         = AT30TSE_I2C_ADDRESS, // 0x4F
        .data_length     = 1,
        .data            = &tx_reg,             // ІСПРАВЛЕНО: Передаємо адресу перемінної, а не число 0x00
        .ten_bit_address = false,
        .high_speed      = false,
        .hs_master_code  = 0
    };

    /* 2. Підготовка пакету для читання даних */
    struct i2c_master_packet read_transfer = {
        .address         = AT30TSE_I2C_ADDRESS, // 0x4F
        .data_length     = 2,
        .data            = rx_buff,             // Передаємо масив для збереження результату
        .ten_bit_address = false,
        .high_speed      = false,
        .hs_master_code  = 0
    };

    /* 3. Передача запиту по шині I2C */
    // Кажемо датчику: "Ми хочемо звернутися до регістру 0x00"
    if (i2c_master_write_packet_wait(&i2c_master_instance, &write_transfer) != STATUS_OK) {
        return 0xFFFF; // Помилка: датчик не відповів (ACK відсутній)
    }

    /* 4. Читання результату вимірювання */
    // Зчитуємо 2 байти даних температури
    if (i2c_master_read_packet_wait(&i2c_master_instance, &read_transfer) != STATUS_OK) {
        return 0xFFFF; // Помилка під час зчитування даних
    }

    /* 5. Формування фінального 16-бітного значення */
    // Об'єднуємо Старший байт (MSB) та Молодший байт (LSB) в одне число
    uint16_t raw_temp = (rx_buff[0] << 8) | rx_buff[1];

    return raw_temp;
}
