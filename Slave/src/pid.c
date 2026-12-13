#include "pid.h"

void pid_init(PID_t *p, float kp, float ki, float kd, float lo, float hi)
{
	p->kp = kp; p->ki = ki; p->kd = kd;
	p->lo = lo; p->hi = hi;
	pid_reset(p);
}

void pid_reset(PID_t *p)
{
	p->integral = 0;
	p->prevMeas = 0;
	p->first = 1;
}

/* PID with derivative on the measurement (no kick when the setpoint jumps)
 * and conditional-integration anti-windup (integral frozen while saturated). */
float pid_update(PID_t *p, float setpoint, float measured, float dt)
{
	float error = setpoint - measured;
	float deriv = p->first ? 0.0f : -(measured - p->prevMeas) / dt;
	p->first = 0;
	p->prevMeas = measured;

	float newIntegral = p->integral + p->ki * error * dt;
	float out = p->kp * error + newIntegral + p->kd * deriv;

	if (out > p->hi) {
		out = p->hi;
		if (error < 0) p->integral = newIntegral;
	} else if (out < p->lo) {
		out = p->lo;
		if (error > 0) p->integral = newIntegral;
	} else {
		p->integral = newIntegral;
	}
	return out;
}
