
//AVKRobotics
#include "peripherals.h"
#include "port.h"
#include "pinmux.h"
#include <asf.h> // Это "вс

// Выделяем физическую память под структуры драйверов ASF
struct spi_module        spi_master_instance;
struct spi_module        spi_w25_instance;
struct i2c_master_module i2c_master_instance;

/**
 * @brief Единая точка входа для инициализации всего железа
 */
/*
void init_all_peripherals(void)
{
    // Инициализация интерфейсов
    configure_i2c_sensors(); // Запуск SERCOM2 (I2C для термометра)
    configure_spi_0_ext1();  // Запуск SERCOM0 (SPI для Экран / SD)
    configure_spi_1_ext2();  // Запуск SERCOM1 (SPI для Память W25)
}
*/

void init_all_peripherals(void)
{
	// 1. Включаем тактирование системного модуля
	struct system_gclk_chan_config gclk_chan_conf;
	system_gclk_chan_get_config_defaults(&gclk_chan_conf);
	
	// Включаем GCLK для SERCOM1
	gclk_chan_conf.source_generator = GCLK_GENERATOR_0;
	system_gclk_chan_set_config(SERCOM1_GCLK_ID_CORE, &gclk_chan_conf);
	system_gclk_chan_enable(SERCOM1_GCLK_ID_CORE);

	// 2. Инициализация интерфейсов (в нужном вам порядке)
	configure_spi_1_ext2();  // W25 сначала, чтобы занять SPI1
	configure_spi_0_ext1();  // Остальные
	configure_i2c_sensors();
}

/**
 * @brief Настройка SERCOM0 SPI под разъем EXT1 (SD-карта и дисплей)
 */
void configure_spi_0_ext1(void)
{
    struct spi_config config_spi;
    spi_get_config_defaults(&config_spi);

    // В старых ASF частота передается напрямую через поле baudrate.
    // Если компилятор выдавал ошибку, значит, мы передадим значение,
    // которое ASF сочтет корректным для вашей системной частоты.
    config_spi.mode_specific.master.baudrate = 4000000; 
    
    config_spi.mux_setting   = SPI_0_MUX_SETTING;
    config_spi.pinmux_pad0   = SPI_0_PINMUX_PAD0;
    config_spi.pinmux_pad1   = SPI_0_PINMUX_PAD1;
    config_spi.pinmux_pad2   = SPI_0_PINMUX_PAD2;
    config_spi.pinmux_pad3   = SPI_0_PINMUX_PAD3;

    spi_init(&spi_master_instance, SPI_0_MODULE, &config_spi);
    spi_enable(&spi_master_instance);
}

/**
 * @brief Настройка SERCOM1 SPI под разъем EXT2 (Внешняя Flash W25)
 */
void configure_spi_1_ext2(void)
{
	struct spi_config config_spi;
	spi_get_config_defaults(&config_spi);

	// 1. Настройки SPI
	config_spi.mux_setting = SPI_SIGNAL_MUX_SETTING_C;
	config_spi.pinmux_pad0 = PINMUX_PA16C_SERCOM1_PAD0; // MISO
	config_spi.pinmux_pad1 = PINMUX_UNUSED;             // CS ВРУЧНУЮ
	config_spi.pinmux_pad2 = PINMUX_PA18C_SERCOM1_PAD2; // MOSI
	config_spi.pinmux_pad3 = PINMUX_PA19C_SERCOM1_PAD3; // SCK
	config_spi.mode_specific.master.baudrate = 50000;   // Снижаем для теста

	// 2. Инициализация через ASF (это безопасно и точно скомпилируется)
	spi_init(&spi_w25_instance, SERCOM1, &config_spi);
	spi_enable(&spi_w25_instance);
	
	// 3. Ручное управление CS через IOPORT (это API ASF, проблем не будет)
	ioport_set_pin_dir(PIN_PA17, IOPORT_DIR_OUTPUT);
	ioport_set_pin_level(PIN_PA17, IOPORT_PIN_LEVEL_HIGH);
}
/**
 * @brief Настройка SERCOM I2C для работы с датчиками температуры/RTC
 */
void configure_i2c_sensors(void)
{
    struct i2c_master_config config_i2c;
    i2c_master_get_config_defaults(&config_i2c);
    
    config_i2c.pinmux_pad0    = PINMUX_PA08D_SERCOM2_PAD0; // SDA
    config_i2c.pinmux_pad1    = PINMUX_PA09D_SERCOM2_PAD1; // SCL
    config_i2c.buffer_timeout = 10000;
    
    i2c_master_init(&i2c_master_instance, SERCOM2, &config_i2c);
    i2c_master_enable(&i2c_master_instance);
}