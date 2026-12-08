#ifndef FLASH_TEST_H_
#define FLASH_TEST_H_

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Запускает полный цикл проверки чтения/записи SPI Flash.
 * @return 0 - успех, иначе - код ошибки.
 */
uint8_t flash_test_run_diagnostic(void);

#endif /* FLASH_TEST_H_ */