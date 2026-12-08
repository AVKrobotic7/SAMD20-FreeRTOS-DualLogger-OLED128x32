#ifndef LIGHT_H_
#define LIGHT_H_

#include <compiler.h>

// Прототипы функций для работы с датчиком
void light_init(void);
uint8_t get_light_percentage(void);
void process_light_and_button(void); // сохраняем для совместимости циклов задержки

#endif /* LIGHT_H_ */