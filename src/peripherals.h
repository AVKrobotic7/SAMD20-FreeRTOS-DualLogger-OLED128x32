#ifndef PERIPHERALS_H_
#define PERIPHERALS_H_

#include <asf.h>

// ==========================================================================
// КОНФИГУРАЦИЯ ШИНЫ SPI_0 (Разъем EXT1: Дисплей OLED / SD-карта)
// ==========================================================================
#define SPI_0_MODULE              SERCOM0
#define SPI_0_MUX_SETTING         EXT1_SPI_SERCOM_MUX_SETTING
#define SPI_0_PINMUX_PAD0         EXT1_SPI_SERCOM_PINMUX_PAD0 // MISO
#define SPI_0_PINMUX_PAD1         EXT1_SPI_SERCOM_PINMUX_PAD1 // CS (не исп. в Master)
#define SPI_0_PINMUX_PAD2         EXT1_SPI_SERCOM_PINMUX_PAD2 // MOSI
#define SPI_0_PINMUX_PAD3         EXT1_SPI_SERCOM_PINMUX_PAD3 // SCK

// ==========================================================================
// КОНФИГУРАЦИЯ ШИНЫ SPI_1 (Разъем EXT2: Flash-память W25)
// ==========================================================================
#define SPI_1_MODULE              SERCOM1
#define SPI_1_MUX_SETTING         SPI_SIGNAL_MUX_SETTING_E
#define SPI_1_PINMUX_PAD0         PINMUX_PA16C_SERCOM1_PAD0   // MISO (Pin 17)
#define SPI_1_PINMUX_PAD1         PINMUX_UNUSED
#define SPI_1_PINMUX_PAD2         PINMUX_PA18C_SERCOM1_PAD2   // MOSI (Pin 16)
#define SPI_1_PINMUX_PAD3         PINMUX_PA19C_SERCOM1_PAD3   // SCK  (Pin 18)

// ==========================================================================
// ГЛОБАЛЬНЫЕ ДЕСКРИПТОРЫ ИНТЕРФЕЙСОВ (Доступны во всем проекте)
// ==========================================================================
extern struct spi_module    spi_master_instance; // Для EXT1 (SD/OLED)
extern struct spi_module    spi_w25_instance;    // Для EXT2 (W25)
extern struct i2c_master_module i2c_master_instance; // Для Датчика температуры

// ==========================================================================
// ПРОТОТИПЫ ФУНКЦИЙ ИНИЦИАЛИЗАЦИИ
// ==========================================================================
void init_all_peripherals(void);
void configure_spi_0_ext1(void);
void configure_spi_1_ext2(void);
void configure_i2c_sensors(void);

#endif /* PERIPHERALS_H_ */