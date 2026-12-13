#ifndef PWM_H
#define PWM_H
#include <stdint.h>
void PWM_init(void);                 /* Timer0 fast PWM on OC0 (PB3) */
void PWM_set(uint8_t duty);          /* 0-255 */
#endif
