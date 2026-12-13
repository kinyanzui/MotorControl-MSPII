#ifndef DISPLAY_H
#define DISPLAY_H
#include <stdint.h>
void DISP_idle(void);
void DISP_estop(void);
void DISP_speed(int16_t target_rpm, int16_t current_rpm);
void DISP_pos(int16_t target_revs, int32_t current_tenths_rev);
#endif
