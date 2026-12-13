# Remote Motor Speed and Position Control

**EMT 3202 Mechatronic Systems Programming II** | Proteus 8.16 simulation + AVR C firmware


Two ATmega32 microcontrollers talk over I2C. **MCU1** (master) has a keypad and an LCD, and the user picks a mode and a target. **MCU2** (slave) drives an encoded DC motor through an L293D and closes a PID loop on speed or position.

---

## 1. Features

| Brief requirement | Implementation |
|---|---|
| MCU1 and MCU2 linked by I2C, MCU1 master | 100 kHz TWI, MCU2 at 7-bit address `0x20`, 3-byte frames |
| Mode key `+` toggles M-Speed / M-Pos | `KEY_MODE` in `keypad.h` |
| Enter is the `ON/C` key | `KEY_ENTER` is `'E'` (code 0 of the MM74C922) |
| MCU1 LCD shows mode and entered value | `Mode: M-Speed` / `Speed: ___ RPM`, `Mode: M-Pos` / `Pos: ___ REV` |
| MCU2 LCD shows mode, setting, current value | `M-Speed->120 RPM` / `Cur: 118 RPM`, `M-Pos->5 REV` / `Cur: 3.4 REV` |
| Emergency key `X` stops MCU2, latches, reset-only recovery | frame `CMD_EMERGENCY`, motor cut inside the TWI interrupt, latched in `g_estop` |
| Extra: PD/PID | PID on speed **and** on position, derivative-on-measurement, conditional-integration anti-windup |
| Extra: error handling | I2C timeouts on the master, and the TWI error code is shown on LCD1 when a send fails |

Position mode is **relative**: the number entered is how many more revolutions to turn from the current position.

---

## 2. Project layout

```
Project v2 Motor Control/
├── Common/protocol.h        shared address + command codes (one source of truth)
├── Master/                  MCU1 firmware
│   ├── include/  handler.h i2c.h keypad.h lcd.h
│   └── src/      master.c handler.c move.c i2c.c keypad.c lcd.c
├── Slave/                   MCU2 firmware
│   ├── include/  display.h i2c.h lcd.h motor.h pid.h pwm.h
│   └── src/      slave.c display.c i2c.c lcd.c motor.c pid.c pwm.c
├── build/                   master.hex, slave.hex (generated, not tracked in git)
├── proteus/                 Motor Controlv2.pdsprj
└── Makefile
```

`build/` is git-ignored, so after cloning run `make` before opening the Proteus project.

---

## 3. Build

Needs `avr-gcc`, `avr-libc` and `make`.

```
make          # builds build/master.hex and build/slave.hex
make size     # flash / RAM usage
make clean
```

Compiler flags: `-mmcu=atmega32 -DF_CPU=8000000UL -Os -Wall -Wextra`. The build is warning-free.

---

## 4. Proteus setup

**Parts:** 2x `ATMEGA32`, 2x `LM016L`, `KEYPAD-SMALLCALC`, `MM74C922`, `L293D`, `MOTOR-ENCODER`, `BATTERY` (12 V), 2x `BUTTON`, 2x `RES` 10k (reset), 2x `RES` 4.7k (I2C pull-ups), `CAP` 10uF, `CAP` 1uF.

> **Terminal type matters.** Named nets (`SCL`, `SDA`, `Channel_A`, `IN1`, ...) must be placed with **DEFAULT** terminals. `TESTPOINT` terminals are probe markers: same-name testpoints do **not** join into one net, so the circuit looks connected but isn't. Check with Design Explorer: every named terminal should not be typed `TESTPOINT`.
>
> Power: use a POWER terminal named `VCC` and the GROUND terminal. Motor supply is the `BATTERY` on net `MOTOR_VS`.

**MCU properties (both ATmega32):**

| Property | U1 (MCU1) | U2 (MCU2) |
|---|---|---|
| Program File | `..\build\master.hex` | `..\build\slave.hex` |
| CKSEL Fuses | `(0100) Int.RC 8MHz` | `(0100) Int.RC 8MHz` |

**Motor (M1):** nominal 12 V, coil 12 ohm / 100 mH, zero-load 360 RPM, **24 pulses per revolution** (matches `ENC_PPR`).

### 4.1 MCU1 (U1) wiring

| U1 pin | Net / connects to |
|---|---|
| PA0-PA3 | LCD1 D4-D7 |
| PA4-PA7 | U3 outputs A, B, C, D (A = LSB) |
| PB0 | LCD1 RS |
| PB1 | LCD1 E |
| PB2 (INT2) | U3 DA (data available) |
| PC0 / PC1 | `SCL` / `SDA` |
| RESET | 10k to VCC, push button to GND |
| AVCC | VCC |

LCD1: VSS, VEE, RW to GND; VDD to VCC; D0-D3 unconnected.

### 4.2 Keypad encoder (U3, MM74C922)

| U3 pin | Connects to |
|---|---|
| X1-X4 | keypad columns 1-4 |
| Y1-Y4 | keypad rows D, C, B, A (bottom row = Y1) |
| OE | GND |
| KBM | C1 10 uF to GND |
| OSC | C2 1 uF to GND |
| A, B, C, D | U1 PA4-PA7 |
| DA | U1 PB2 |

### 4.3 MCU2 (U2) wiring

| U2 pin | Net / connects to |
|---|---|
| PA0-PA3 | LCD2 D4-D7 |
| PA4 | LCD2 RS |
| PA5 | LCD2 E |
| PB0 | `IN1` to L293D pin 2 |
| PB1 | `IN2` to L293D pin 7 |
| PB3 (OC0) | `PWM` to L293D pin 1 (EN1,2) |
| PD2 (INT0) | `Channel_A` |
| PD3 (INT1) | `Channel_B` |
| PC0 / PC1 | `SCL` / `SDA` |
| RESET | 10k to VCC, push button to GND |
| AVCC | VCC |

LCD2 is wired like LCD1.

### 4.4 Motor driver (U4, L293D) and motor

| U4 pin | Connects to |
|---|---|
| 16 (VSS) | VCC |
| 8 (VS) | `MOTOR_VS` (B1, 12 V) |
| GND | GND |
| 3 (OUT1) / 6 (OUT2) | motor top lead / bottom lead |
| 9 (EN2), 10 (IN3), 15 (IN4) | GND |

### 4.5 I2C bus

```
 VCC ---[R3 4.7k]---+--- SCL ---- U1 PC0 ---- U2 PC0
 VCC ---[R4 4.7k]---+--- SDA ---- U1 PC1 ---- U2 PC1
```

One pull-up per line for the whole bus. The resistors sit beside the bus, not in series with it.

---

## 5. How it works

### 5.1 Protocol (`Common/protocol.h`)

Every message is a 3-byte frame: command, value low byte, value high byte.

```c
#ifndef PROTOCOL_H
#define PROTOCOL_H
/* Shared by Master (MCU1) and Slave (MCU2) so the two sides can never disagree. */

#define SLAVE_ADDR   0x20      /* 7-bit I2C address of MCU2 */

/* Every message is a 3-byte frame: [command][value low byte][value high byte] */
#define FRAME_LEN    3
#define CMD_SPEED    0         /* value = target RPM */
#define CMD_POSITION 1         /* value = revolutions to turn (relative) */
#define CMD_EMERGENCY 2        /* value ignored */

#endif
```

### 5.2 MCU1: keypad and sender

The keypad ISR only records the key; all LCD and I2C work runs in `main()`, so an interrupt can never corrupt a transfer in progress.

```c
ISR(INT2_vect)
{
	char key = KEY_mappings[KEY_read()];

	if (key == KEY_EMERGENCY) {
		emergency = 1;
		return;
	}
	uint8_t next = (qHead + 1) % QSIZE;
	if (next != qTail) {
		queue[qHead] = key;
		qHead = next;
	}
}
```

```c
int main(void)
{
	LCD_init();
	KEY_init();
	I2C_init();
	UI_init();
	sei();

	for (;;) {
		if (emergency) {
			emergency = 0;
			cli(); qTail = qHead; sei();      /* drop any queued keys */
			handleEmergency();
		}
		if (qTail != qHead) {
			char key = queue[qTail];
			qTail = (qTail + 1) % QSIZE;
			handleKey(key);
		}
	}
}
```

Sending a frame. The I2C driver has timeouts, so a missing slave can never hang the master, and on failure the TWI status is kept in `i2cError`:

```c
#include <avr/io.h>
#include <util/twi.h>
#include "handler.h"
#include "i2c.h"
#include "protocol.h"

#define SLAVE_W (SLAVE_ADDR << 1)

uint8_t i2cError;    /* TWI status of the last failure, 255 = timed out */

/* One 3-byte frame: command, value low byte, value high byte. */
uint8_t sendSlave(uint8_t command, int16_t data)
{
	uint8_t ok = I2C_start(SLAVE_W);
	if (ok) {
		ok = I2C_write(command)
		  && I2C_write((uint8_t)(data & 0xFF))
		  && I2C_write((uint8_t)((uint16_t)data >> 8));
	}
	if (!ok)
		i2cError = (TWCR & (1 << TWINT)) ? TW_STATUS : 255;
	I2C_stop();
	return ok;
}
```

Key handling and the emergency path:

```c
void handleKey(char c)
{
	switch (c) {
	case KEY_MODE:
		mode ^= 1;
		len = 0; sent = 0;
		redraw();
		return;

	case KEY_BACKSPACE:
		startNewEntryIfSent();
		if (len) len--;
		redraw();
		return;

	case KEY_ENTER: {
		if (len == 0) return;
		int16_t value = 0;
		for (uint8_t i = 0; i < len; i++)
			value = value * 10 + (digits[i] - '0');

		if (sendSlave(mode == M_SPEED ? CMD_SPEED : CMD_POSITION, value)) {
			sent = 1;
			LCD_cmd(DISPLAY_ON_CURSOR_OFF);
		} else {
			LCD_cmd(DISPLAY_ON_CURSOR_OFF);
			LCD_stringBox("MCU2 not found!", 0, 0, 16);
			LCD_stringBox("Code:", 1, 0, 16);
			LCD_intHere(i2cError, 1, 6);
			_delay_ms(4000);
			redraw();
		}
		return;
	}

	default:
		if (c >= '0' && c <= '9') {
			startNewEntryIfSent();
			if (len < MAX_DIGITS) {
				digits[len++] = c;
				redraw();
			}
		}
	}
}
```

```c
void handleEmergency(void)
{
	LCD_cmd(DISPLAY_ON_CURSOR_OFF);
	LCD_stringBox("Emergency!", 0, 0, 16);
	LCD_stringBox("Sending stop...", 1, 0, 16);

	/* Keep trying: the stop must get through. */
	for (uint8_t i = 0; i < 200; i++) {
		if (sendSlave(CMD_EMERGENCY, 0)) break;
		_delay_ms(5);
	}
	LCD_stringBox("Stop!", 1, 0, 16);
	_delay_ms(1500);

	len = 0; sent = 0;
	redraw();
}
```

### 5.3 I2C error codes

When a send fails, LCD1 shows `MCU2 not found!` and `Code: N` for 4 seconds. `N` is the raw TWI status:

| Code | Meaning | Usual cause |
|---|---|---|
| 32 | address sent, not acknowledged | MCU2 not on the bus, wrong address, SCL/SDA not joined |
| 48 | address accepted, data byte rejected | MCU2 not receiving properly |
| 56 | arbitration lost | bus contention |
| 255 | timed out | bus stuck low, or pull-ups missing |

### 5.4 MCU2: interrupt-driven receiver

The slave receives commands in the TWI interrupt so the main loop is free to run the control loop. An emergency frame stops the motor right there in the ISR and sets a latch that nothing but a reset can clear.

```c
ISR(TWI_vect)
{
	switch (TW_STATUS) {
	case TW_SR_SLA_ACK:                 /* addressed, write */
	case TW_SR_ARB_LOST_SLA_ACK:
		idx = 0;
		break;

	case TW_SR_DATA_ACK:                /* data byte received */
	case TW_SR_DATA_NACK:
		if (idx < FRAME_LEN) rx[idx++] = TWDR;
		break;

	case TW_SR_STOP:                    /* STOP or repeated START: frame finished */
		if (idx == FRAME_LEN) {
			int16_t v = (int16_t)((uint16_t)rx[1] | ((uint16_t)rx[2] << 8));
			if (rx[0] == CMD_EMERGENCY) {
				g_estop = 1;            /* latch + cut the motor right here */
				MOT_stop();
			} else if (!g_estop) {
				pendCmd = rx[0];
				pendVal = v;
				newCmd = 1;
			}
		}
		idx = 0;
		break;

	default:
		break;
	}
	TWCR = TWI_ARM;
}
```

### 5.5 MCU2: encoder and control loop

Quadrature decoding counts every edge on both channels (x4). With 24 pulses per revolution that is **96 counts per revolution**.

```c
static inline void encoderUpdate(void)
{
	uint8_t cur = (CHANNEL_PIN >> 2) & 0x03;
	position += ENC_SIGN * qem[(prevAB << 2) | cur];
	prevAB = cur;
}
```

A 50 Hz control tick (Timer1, CTC) runs the loop. Speed is measured over the last 5 ticks (100 ms) to reduce quantisation.

```c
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
```

The PID uses derivative on the measurement (no kick when the target changes) and stops integrating while the output is saturated:

```c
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
```

### 5.6 Tuning values (`Slave/src/slave.c`, `motor.h`)

| Constant | Value | Meaning |
|---|---|---|
| `SPEED_KP / KI / KD` | 0.30 / 1.50 / 0.00 | PWM counts per RPM of error |
| `POS_KP / KI / KD` | 2.00 / 0.50 / 0.05 | PWM counts per encoder count of error |
| `POS_TOL` | 2 counts | inside this the motor is stopped |
| `ENC_PPR` | 24 | pulses per revolution on one channel |
| `ENC_SIGN` | 1 | set to -1 if the count falls while the motor runs forward |

These gains are starting values. Tune them in the simulation.

---

## 6. Operating it

| Step | You do | You see |
|---|---|---|
| 1 | start the simulation | LCD1 `Mode: M-Speed` / `Speed: ___ RPM`; LCD2 `Waiting for` / `command...` |
| 2 | press `1` `2` `0` | digits fill in on LCD1 |
| 3 | press `ON/C` | LCD2 `M-Speed->120 RPM`; motor runs |
| 4 | press `-` | backspace |
| 5 | press `+` | LCD1 `Mode: M-Pos` |
| 6 | press `3`, `ON/C` | motor turns 3 revolutions and holds; LCD2 `Cur:` counts up |
| 7 | press `X` | LCD2 `Emergency!` / `Stop!`; motor stops, ignores everything |
| 8 | press MCU2's reset button | MCU2 recovers |

Limits: entry is up to 3 digits (0-999). The motor's zero-load speed is 360 RPM, so speed targets above about 300 RPM cannot be reached.

---

## 7. Verification status

_Update this table as you test._

| Check | Status |
|---|---|
| Build, no warnings | done |
| LCD1 shows mode screen | done |
| LCD2 shows idle screen | done |
| Keypad entry on LCD1 | done |
| I2C frame accepted by MCU2 (LCD2 changes) | done |
| Speed control to target | not yet verified |
| Position control, relative | not yet verified |
| Emergency stop and latch | not yet verified |

---

## 8. Troubleshooting

| Symptom | Check |
|---|---|
| Nets look connected but nothing arrives | terminals are `TESTPOINT` type; replace with DEFAULT terminals |
| `MCU2 not found!` + `Code: N` on LCD1 | see the error-code table in 5.3 |
| LCD blank | program file loaded, clock set to 8 MHz, RS/E reach the LCD (pin colours not grey) |
| Keys do nothing | U3 DA reaches PB2; hold a key for about a second (slow debounce) |
| Speed `Cur:` negative | set `ENC_SIGN` to -1 in `Slave/include/motor.h` and rebuild |
| Motor oscillates or is sluggish | tune the PID gains |
| Garbled text in Proteus popups under Wine | install fonts, e.g. `winetricks corefonts` |

**Hardware note:** the motor's 12 ohm coil gives about 1 A at stall, above the L293D's 600 mA continuous rating. Fine for simulation; a real build needs a stronger driver.
