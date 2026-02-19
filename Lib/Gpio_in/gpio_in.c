////////////////////////////////////////////////////////////////////////
//
// COPYRIGHT(C)		: Top Wave Co. Ltd, 2020 -2030
//						ALL RIGHTS RESERVED
//
// FILENAME			: gpio_in.c
//
//
// DESCRIPTION		: C Source for testing gpio input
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

#include <wiringPi.h>

#include "liben.h"

// global function
int gpio_initialized = 0;
int gpio_initialise(void)
{
	if(gpio_initialized == 0)
	{
	    // Initialize wiringPi with BCN No
	    if (wiringPiSetupGpio() == -1) 
	    { 
	        printf("PWM Error : wiringPiSetupGpio!\n");
	        return -1;
	    }
		gpio_initialized = 1;
	}
	return 1;
}


int gpio_in_open(void)
{
	if(gpio_initialized == 0)
	{
	    // Initialize wiringPi with BCN No
	    if (wiringPiSetupGpio() == -1) 
	    { 
	        printf("PWM Error : wiringPiSetupGpio!\n");
	        return -1;
	    }
		gpio_initialized = 1;
	}	    
	return 1;
}


void gpio_in_setup(int gpio_pin, int pull_up_down)
{
	pinMode(gpio_pin, INPUT);
	pullUpDnControl(gpio_pin, pull_up_down);
}

int gpio_in_register_ISR(int gpio_pin, int condition, void (*handle)(void))
{
	if(wiringPiISR(gpio_pin, condition, handle) < 0 )
	{
		//printf("[GPIO_i].. Error : setup ISR#\n");
		return -1;
	}
	return 1;
}


int gpio_in_read(int gpio_pin)
{
	return digitalRead(gpio_pin);
}

void gpio_out_setup(int gpio_pin, int pull_up_down)
{
	pinMode(gpio_pin, OUTPUT);
	pullUpDnControl(gpio_pin, pull_up_down);
}

void gpio_out_write(int gpio_pin, int value)
{
	return digitalWrite(gpio_pin, value);
}




