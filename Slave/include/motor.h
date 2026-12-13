#ifndef MOTOR_H
#define MOTOR_H
#include <avr/io.h>
#include <stdint.h>

/* ---- Encoder ---------------------------------------------------------
 * ENC_PPR : pulses per revolution on ONE channel (check the Proteus motor).
 * Both edges of both channels are counted (x4).
 * ENC_SIGN: set to -1 if the count goes DOWN while the motor runs forward. */
#define ENC_PPR        24
#define COUNTS_PER_REV (ENC_PPR * 4L)
#define ENC_SIGN       1

#define CHANNEL_A   (1 << PD2)      /* INT0 */
#define CHANNEL_B   (1 << PD3)      /* INT1 */
#define CHANNEL_DDR DDRD
#define CHANNEL_PIN PIND

/* ---- H-bridge direction pins (PWM comes from OC0 / PB3) -------------- */
#define IN1     (1 << PB0)
#define IN2     (1 << PB1)
#define IN_DDR  DDRB
#define IN_PORT PORTB

void    MOT_init(void);
int32_t MOT_position(void);          /* signed encoder counts since power-up */
void    MOT_forward(void);           /* direction that makes the count rise */
void    MOT_reverse(void);
void    MOT_stop(void);              /* both inputs low, PWM 0 */
#endif
