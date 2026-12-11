# Toolchain
PREFIX = arm-none-eabi-
CC = $(PREFIX)gcc
OBJCOPY = $(PREFIX)objcopy

# --- Centralized Driver Path ---
DRIVERS = ../../my_reusable_drivers

INCLUDES = -I. -I${DRIVERS}/core -I${DRIVERS}/osal -I${DRIVERS}/periph/systick -I${DRIVERS}/periph/spi -I${DRIVERS}/periph/i2c -I${DRIVERS}/devices/bmp280 -I${DRIVERS}/periph/uart/ring_buffer -I${DRIVERS}/devices/mcp2515 -I${DRIVERS}/periph/uart -I${DRIVERS}/periph/encoder -I${DRIVERS}/periph/motor -I${DRIVERS}/utils/queue -I${DRIVERS}/utils/crc16 -I${DRIVERS}/utils/ema -I${DRIVERS}/utils/pid

# Compiler flags (same for all STM32F411 projects)
CFLAGS = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard -nostartfiles -g3 -O0 --specs=nano.specs --specs=nosys.specs -lc -DUSE_APP_CONFIG
LDFLAGS = -T stm32f411.ld

# Project files (CHANGE THIS FOR EACH PROJECT)
SRC = startup_stm32f411ceux.s ${DRIVERS}/osal/time_baremetal.c ${DRIVERS}/periph/systick/systick.c ${DRIVERS}/periph/i2c/i2c.c ${DRIVERS}/devices/bmp280/bmp280.c ${DRIVERS}/periph/uart/ring_buffer/ring_buffer.c ${DRIVERS}/periph/motor/motor.c ${DRIVERS}/periph/encoder/encoder.c ${DRIVERS}/utils/ema/ema.c ${DRIVERS}/utils/crc16/crc16.c ${DRIVERS}/utils/queue/queue.c ${DRIVERS}/utils/pid/pid.c ${DRIVERS}/periph/spi/spi.c ${DRIVERS}/devices/mcp2515/mcp2515.c ${DRIVERS}/periph/uart/uart.c main.c
ELF = program.elf
BIN = program.bin

# Default target
all: $(BIN)

# Link: .c and .s -> .elf
$(ELF): $(SRC)
	$(CC) $(CFLAGS) $(INCLUDES) $(LDFLAGS) $(SRC) -o $(ELF)

# Convert: .elf -> .bin
$(BIN): $(ELF)
	$(OBJCOPY) -O binary $(ELF) $(BIN)

# Flash using ST-LINK
flash: $(BIN)
	STM32_Programmer_CLI -c port=SWD -w $(BIN) 0x08000000 -v -rst

# Flash using st-flash (alternative)
flash-st: $(BIN)
	st-flash --reset write $(BIN) 0x08000000

# Clean build artifacts
clean:
	rm -f $(ELF) $(BIN)

# Mark these as not real files
.PHONY: all flash flash-st clean