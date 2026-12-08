#ifndef SD_DIAG_H_INCLUDED
#define SD_DIAG_H_INCLUDED

#include <asf.h>
#include <string.h>

/**
 * \brief Запускає повну покрокову діагностику карти пам'яті з тестом запису та виводом на OLED.
 * \param fs_ptr Покажчик на глобальну структуру файлової системи FATFS.
 * \return true, якщо карта пройшла всі етапи, успішно протестована на запис і змонтована.
 */
bool run_sd_diagnostic(FATFS *fs_ptr);

/**
 * \brief Потокобезпечна функція для дозапису даних температури на SD-карту з RTOS-задачі.
 * \param temp_scaled Масштабоване значення температури (значення * 10, наприклад 235 для 23.5 C).
 */
void log_data_to_sd(int16_t temp_scaled);

#endif /* SD_DIAG_H_INCLUDED */