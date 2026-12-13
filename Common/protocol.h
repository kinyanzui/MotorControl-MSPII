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
