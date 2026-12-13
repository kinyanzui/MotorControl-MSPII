#ifndef PID_H
#define PID_H
#include <stdint.h>

typedef struct {
	float kp, ki, kd;       /* ki in 1/s, kd in s */
	float lo, hi;           /* output limits */
	float integral;
	float prevMeas;
	uint8_t first;
} PID_t;

void  pid_init(PID_t *p, float kp, float ki, float kd, float lo, float hi);
void  pid_reset(PID_t *p);
float pid_update(PID_t *p, float setpoint, float measured, float dt);
#endif
