#ifndef TEMPER_H_
#define TEMPER_H_

#include <asf.h>

// I2C адреса датчика AT30TSE752A на платі IO1 Xplained Pro
#define AT30TSE_I2C_ADDRESS     0x4F

// Адреса регістру температури всередині датчика
#define AT30TSE_REG_TEMP        0x00

/**
 * \brief Зчитує "сирі" 16-бітні дані температури з датчика через I2C.
 * \return 16-бітне значення (MSB + LSB) або 0xFFFF у випадку помилки шини.
 */
uint16_t Get_Temperature(void);

#endif /* TEMPER_H_ */
