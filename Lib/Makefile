
# Makefile : by Topwave

# ==============================
# Makefile for Library 
# ==============================

# Library suffix name & whole name
LIB_NAME = en
STATIC_LIB = lib$(LIB_NAME).a


# Source / Object files
SRC_LIB = ./Adc/adc_mcp3021.c ./Fan/fan_emc2301.c ./Gpio_exp/gpio_mcp23017.c ./Gpio_in/gpio_in.c ./Pwm/pwm_setup.c ./RS_485/rs_485.c ./Can/can_mcp2515.c ./Rtc/rtc_rv3028.c
OBJ_LIB = $(SRC_LIB:.c=.o)
INC_DIR = Include


# 컴파일러 및 옵션
CC = gcc
CFLAGS = -Wall -I$(INC_DIR)


# ==============================
# Basic build up
# ==============================
all: $(STATIC_LIB)

# Create static library
$(STATIC_LIB): $(OBJ_LIB)
	ar rcs $@ $^

# Create object file 
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# ==============================
# Install library for global useage
# ==============================
install:
	sudo cp $(STATIC_LIB) /usr/local/lib/
	sudo cp $(INC_DIR)/liben.h /usr/local/include/
	sudo ldconfig

# ==============================
# 정리
# ==============================
clean:
	rm -f *.o $(STATIC_LIB) $(TARGET)

