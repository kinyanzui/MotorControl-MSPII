MCU = atmega32
F_CPU = 8000000UL
BUILD_DIR = build

CC = avr-gcc
OBJCOPY = avr-objcopy
CFLAGS = -mmcu=$(MCU) -DF_CPU=$(F_CPU) -Os -Wall -Wextra -gdwarf-2 -gstrict-dwarf -ICommon

## Master (MCU1)
MASTER_DIR = Master
MASTER_TARGET = $(BUILD_DIR)/master
MASTER_SRCS = $(wildcard $(MASTER_DIR)/src/*.c)
MASTER_HDRS = $(wildcard $(MASTER_DIR)/include/*.h) $(wildcard Common/*.h)

## Slave (MCU2)
SLAVE_DIR = Slave
SLAVE_TARGET = $(BUILD_DIR)/slave
SLAVE_SRCS = $(wildcard $(SLAVE_DIR)/src/*.c)
SLAVE_HDRS = $(wildcard $(SLAVE_DIR)/include/*.h) $(wildcard Common/*.h)

all: $(MASTER_TARGET).hex $(SLAVE_TARGET).hex

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

master: $(MASTER_TARGET).hex

slave: $(SLAVE_TARGET).hex

# Headers are prerequisites (so edits rebuild) but are not passed to the compiler.
$(MASTER_TARGET).elf: $(MASTER_SRCS) $(MASTER_HDRS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(MASTER_DIR)/include $(MASTER_SRCS) -o $@

$(SLAVE_TARGET).elf: $(SLAVE_SRCS) $(SLAVE_HDRS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(SLAVE_DIR)/include $(SLAVE_SRCS) -o $@

# Convert .elf to .hex
%.hex: %.elf
	$(OBJCOPY) -O ihex -R .eeprom $< $@

size: all
	avr-size --mcu=$(MCU) -C $(MASTER_TARGET).elf $(SLAVE_TARGET).elf

clean:
	rm -f $(SLAVE_TARGET).elf $(SLAVE_TARGET).hex
	rm -f $(MASTER_TARGET).elf $(MASTER_TARGET).hex
