////////////////////////////////////////////////////////////////////////
//
// COPYRIGHT(C)		: Top Wave Co. Ltd, 2020 -2030
//						ALL RIGHTS RESERVED
//
// FILENAME			: pwm_test.c
//
//
// DESCRIPTION		: C Source for PWM Setup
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


extern int gpio_initialized;

int pwm_open(int pwm0_pin, int pwm1_pin)
{
	if(gpio_initialized == 0)
	{
	    // Initialize wiringPi with BCN No
	    if (wiringPiSetupGpio() == -1) 
	    { 
	        printf("PWM Error : setup!\n");
	        return -1;
	    }
		gpio_initialized = 1;
	}	    
	
	if((pwm0_pin == 12) || (pwm0_pin == 18))
    { 
	    // Set pin whth PWM OUTPUT mode
	    pinMode(pwm0_pin, PWM_OUTPUT);
        printf("[PWM0] Pin NO(%d) opened.\n", pwm0_pin);
    }
    else
    if(pwm0_pin == 0)
    {
        printf("[PWM0] disabled.\n");
    }
    else
    {
        printf("[PWM0] pin NO(%d) Error : Invalid\n", pwm0_pin);
        return -1;
    }    
    
	if((pwm1_pin == 13) || (pwm1_pin == 19))
    { 
	    // Set pin whth PWM OUTPUT mode
	    pinMode(pwm1_pin, PWM_OUTPUT);
        printf("[PWM1] Pin NO(%d) opened.\n", pwm1_pin);
    }
    else
    if(pwm1_pin == 0)
    {
        printf("[PWM1] disabled.\n");
    }
    else
    {
        printf("[PWM1] pin NO(%d) Error : Invalid\n", pwm1_pin);
        return -1;
    }    

    // set PWM mode [Set Mark-Space mode in HW PWM Mode, but in SW mode set Balanced mode]
    pwmSetMode(PWM_MODE_MS);

	return 1;
}	

#define PWM_RANGE		(100)	// [0..100] %
int pwm_set_frequency(int frequency)
{
    // Set Frequency
    // Equation :: frequency = 19.2MHz / Clock / Range
    //			   Clock = 19.2MHz / frequency / Range
    // (ex) assume range = 100, frequency = 1000Hz, then Clock = 19.2M / frequency / range = 192
    
    int clock = (int) (19200000 / frequency / PWM_RANGE); 
    
    pwmSetRange(PWM_RANGE);
    pwmSetClock(clock);
	return 1;
}


int pwm_set_duty(int pwm_pin ,int percent)
{
	if((pwm_pin !=12) && (pwm_pin != 18) && (pwm_pin !=13) && (pwm_pin != 19))
    { 
        printf("PWM port NO(%d) Error : Invalid\n", pwm_pin);
        return -1;
    }
	if((percent < 0) || (percent > 100))
    { 
        printf("PWM Duty(%d) Error : Invalid\n", percent);
        return -1;
    }

    pwmWrite(pwm_pin, percent);
    return 1;
}
