#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdlib.h>
#include "motor.h"
#include "pwm.h"
#include "pid.h"
#include "i2c.h"
#include "lcd.h"
#include "display.h"
#include "protocol.h"

/* ---- Control timing ---------------------------------------------------- */
#define DT            0.02f      /* control period: 20 ms (Timer1 CTC) */
#define SPEED_WIN     5          /* speed measured over 5 ticks = 100 ms */
#define DISPLAY_EVERY 10         /* LCD refresh every 10 ticks = 200 ms */

/* ---- PID gains: STARTING VALUES, tune in Proteus ----------------------- */
#define SPEED_KP 0.30f           /* output = PWM counts per RPM of error */
#define SPEED_KI 1.50f
#define SPEED_KD 0.00f
#define POS_KP   2.00f           /* PWM counts per encoder count of error */
#define POS_KI   0.50f
#define POS_KD   0.05f
#define POS_TOL  2               /* counts: inside this the motor is stopped */

#define MODE_NONE  0
#define MODE_SPEED 1
#define MODE_POS   2

static PID_t pidSpeed, pidPos;
static uint8_t mode = MODE_NONE;
static int16_t request = 0;             /* RPM or revolutions, as entered */
static int32_t startCnt = 0, targetCnt = 0;
static float   curRpm = 0;
static uint8_t estopShown = 0;

static volatile uint8_t tick = 0;
ISR(TIMER1_COMPA_vect) { tick = 1; }

static void timer_init(void)
{
	TCCR1A = 0;
	TCCR1B = (1 << WGM12) | (1 << CS11) | (1 << CS10);   /* CTC, clk/64 */
	OCR1A  = (F_CPU / 64UL / 50UL) - 1;                  /* 50 Hz */
	TIMSK |= (1 << OCIE1A);
}

static void apply(uint8_t cmd, int16_t v)
{
	if (v < 0)   v = 0;
	if (v > 999) v = 999;

	if (cmd == CMD_SPEED) {
		mode = MODE_SPEED;
		request = v;
		pid_reset(&pidSpeed);
	} else if (cmd == CMD_POSITION) {
		int32_t p = MOT_position();
		startCnt  = p;                                   /* relative move */
		targetCnt = p + (int32_t)v * COUNTS_PER_REV;
		request   = v;
		mode = MODE_POS;
		pid_reset(&pidPos);
	}
}

static void control_step(void)
{
	static int32_t hist[SPEED_WIN];
	static uint8_t hi = 0;

	int32_t pos = MOT_position();
	int32_t old = hist[hi];                  /* position SPEED_WIN ticks ago */
	hist[hi] = pos;
	hi = (hi + 1) % SPEED_WIN;
	curRpm = (float)(pos - old) * (60.0f / (SPEED_WIN * DT)) / COUNTS_PER_REV;

	if (g_estop) { MOT_stop(); return; }

	if (mode == MODE_SPEED) {
		if (request == 0) { pid_reset(&pidSpeed); MOT_stop(); return; }
		float u = pid_update(&pidSpeed, (float)request, curRpm, DT);
		MOT_forward();
		PWM_set((uint8_t)u);
	}
	else if (mode == MODE_POS) {
		if (labs(targetCnt - pos) <= POS_TOL) {          /* arrived: hold still */
			pid_reset(&pidPos);
			MOT_stop();
			return;
		}
		float u = pid_update(&pidPos, (float)(targetCnt - startCnt),
		                     (float)(pos - startCnt), DT);
		if (u >= 0) { MOT_forward(); PWM_set((uint8_t)u); }
		else        { MOT_reverse(); PWM_set((uint8_t)(-u)); }
	}
}

static void refresh_display(void)
{
	if (mode == MODE_SPEED) {
		float r = curRpm;
		if (r >  9999) r =  9999;
		if (r < -9999) r = -9999;
		DISP_speed(request, (int16_t)(r + (r >= 0 ? 0.5f : -0.5f)));
	} else if (mode == MODE_POS) {
		int32_t rel = MOT_position() - startCnt;
		DISP_pos(request, (rel * 10) / COUNTS_PER_REV);
	}
}

int main(void)
{
	LCD_init();
	LCD_cmd(DISPLAY_ON_CURSOR_OFF);
	PWM_init();
	MOT_init();
	pid_init(&pidSpeed, SPEED_KP, SPEED_KI, SPEED_KD,    0.0f, 255.0f);
	pid_init(&pidPos,   POS_KP,   POS_KI,   POS_KD,   -255.0f, 255.0f);
	I2C_init(SLAVE_ADDR);
	timer_init();
	DISP_idle();
	sei();

	uint8_t div = 0;
	for (;;) {
		uint8_t cmd;
		int16_t val;
		if (I2C_get(&cmd, &val))
			apply(cmd, val);

		if (g_estop && !estopShown) {       /* alert as soon as it arrives */
			DISP_estop();
			estopShown = 1;
		}

		if (tick) {
			tick = 0;
			control_step();
			if (++div >= DISPLAY_EVERY) {
				div = 0;
				if (!g_estop) refresh_display();
			}
		}
	}
}
