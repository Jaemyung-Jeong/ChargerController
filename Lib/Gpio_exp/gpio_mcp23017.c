////////////////////////////////////////////////////////////////////////
//
// COPYRIGHT(C)		: Top Wave Co. Ltd, 2020 -2030
//						ALL RIGHTS RESERVED
//
// FILENAME			: gpio_mcp23017.c
//
//
// DESCRIPTION		: C Source for gpio extender to be controlled by i2c
//
// VERSION & DATE	: 2025.09.01
//
// ENVIRONMENT		: 
//
// Comment		: 
//
//				
////////////////////////////////////////////////////////////////////////


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h> 
#include <assert.h>

#include <unistd.h>
#include <linux/i2c-dev.h>  
#include <sys/ioctl.h>

#include <wiringPi.h>
#include <wiringPiI2C.h>

#include "liben.h"

// i2c register for mcp23017 gpio expander
#define MCP23017_IODIRA   0x00		// A port direction
#define MCP23017_IODIRB   0x01		// B port direction
#define MCP23017_GPIOA    0x12		// A port input value
#define MCP23017_GPIOB    0x13		// B port input value 
#define MCP23017_OLATA    0x14		// A port output value
#define MCP23017_OLATB    0x15		// B port output value


static int gpio_fd;
static unsigned char iodirA = 0x00; // Default is input
static unsigned char iodirB = 0xE0;

static unsigned char olatA = 0x00;  // save ouput latch
static unsigned char olatB = 0x00;

// for output(write output) not used but use olatA, olatB, 
// for input(read value) used.

int gpio_exp_open(const char* dev_bus, int addr, int initial_value) 
{
    gpio_fd = wiringPiI2CSetupInterface(dev_bus, addr);
    if (gpio_fd < 0) 
    {
        printf("[MCP23017] gpio(%s) Error : Not open\n", dev_bus);
        return -1;
    }

    // Initial direction
    iodirA = initial_value & 0xFF;
    iodirB = (initial_value & 0xFF00) >> 8;
    
    wiringPiI2CWriteReg8(gpio_fd, MCP23017_IODIRA, iodirA);
    wiringPiI2CWriteReg8(gpio_fd, MCP23017_IODIRB, iodirB);
    return 0;
}


int gpio_exp_direction(int pin, int mode) 
{
    if (pin < 0 || pin > 15) 
    	return -1;

    if (pin < 8) 
    {
        if (mode == MCP23017_OUTPUT) 
        	iodirA &= ~(1 << pin);
        else 
        	iodirA |= (1 << pin);
        	
        wiringPiI2CWriteReg8(gpio_fd, MCP23017_IODIRA, iodirA);
    } 
    else 
    {
        int bit = pin - 8;
        if (mode == MCP23017_OUTPUT) 
        	iodirB &= ~(1 << bit);
        else 
        	iodirB |= (1 << bit);
        	
        wiringPiI2CWriteReg8(gpio_fd, MCP23017_IODIRB, iodirB);
    }
    return 1;
}


int gpio_exp_write(int pin, int value) 
{
    if (pin < 0 || pin > 15) 
    	return -1;

    if (pin < 8) 
    {
        if (value == MCP23017_HIGH) 
        	olatA |= (1 << pin);
        else 
        	olatA &= ~(1 << pin);
        	
        wiringPiI2CWriteReg8(gpio_fd, MCP23017_OLATA, olatA);
    } 
    else 
    {
        int bit = pin - 8;
        if (value == MCP23017_HIGH) 
        	olatB |= (1 << bit);
        else 
        	olatB &= ~(1 << bit);

        wiringPiI2CWriteReg8(gpio_fd, MCP23017_OLATB, olatB);
    }
    return 1;
}

int gpio_exp_read(int pin) 
{
    int val;
    if (pin < 0 || pin > 15) 
    	return -1;

    if (pin < 8) 
    {
        val = wiringPiI2CReadReg8(gpio_fd, MCP23017_GPIOA);
        return (val >> pin) & 0x01;
    } 
    else 
    {
        int bit = pin - 8;
        val = wiringPiI2CReadReg8(gpio_fd, MCP23017_GPIOB);
        return (val >> bit) & 0x01;
    }
}

int gpio_exp_read_all(void)
{
	return ((wiringPiI2CReadReg8(gpio_fd, MCP23017_GPIOB) << 8) | wiringPiI2CReadReg8(gpio_fd, MCP23017_GPIOA));
}


int gpio_exp_read_HW_Version(void)
{
	return ((gpio_exp_read_all() & 0xE000) >> 12);

}

