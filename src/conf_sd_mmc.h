//AVKrobotics
#ifndef CONF_SD_MMC_H_INCLUDED
#define CONF_SD_MMC_H_INCLUDED

// Включаем режим SPI для работы с SD-картой
#define SD_MMC_SPI_MODE

// Количество подключаемых слотов памяти
#define SD_MMC_SPI_MEM_CNT          1

//! Выбор SPI модуля (EXT1 по умолчанию заведен на один из SERCOM)
#define SD_MMC_SPI                  EXT1_SPI_MODULE

// Настройки мультиплексирования выводов (Mux) для SPI
#define SD_MMC_SPI_PINMUX_SETTING   EXT1_SPI_SERCOM_MUX_SETTING
#define SD_MMC_SPI_PINMUX_PAD0      EXT1_SPI_SERCOM_PINMUX_PAD0
#define SD_MMC_SPI_PINMUX_PAD1      EXT1_SPI_SERCOM_PINMUX_PAD1
#define SD_MMC_SPI_PINMUX_PAD2      EXT1_SPI_SERCOM_PINMUX_PAD2
#define SD_MMC_SPI_PINMUX_PAD3      EXT1_SPI_SERCOM_PINMUX_PAD3

// На разъеме EXT1: Pin 15 — это CS
#define SD_MMC_CS                   EXT1_PIN_15_GPIO

// --- ОБМАНЫВАЕМ ДРАЙВЕР CARD DETECT ---
#undef SD_MMC_0_CD_GPIO
#undef SD_MMC_0_CD_DETECT_VALUE

#define SD_MMC_0_CD_GPIO            EXT1_PIN_15_GPIO  // Используем живой пин вместо PB05
#define SD_MMC_0_CD_DETECT_VALUE    0
#define SD_MMC_0_AVAILABLE_COUNT    1

#define ACCESS_MEM_TO_RAM_ENABLED

// --- КРИТИЧЕСКИ ВАЖНО ДЛЯ SAM D20 ---
// Явно задаем стабильный источник тактирования ядра SPI
#define SD_MMC_SPI_SOURCE_CLOCK     GCLK_GENERATOR_0

// Максимальная скорость SPI шины (4 МГц — стабильно для Cortex-M0)
#define SD_MMC_SPI_MAX_CLOCK        4000000

//#define SD_MMC_DEBUG

#endif /* CONF_SD_MMC_H_INCLUDED */