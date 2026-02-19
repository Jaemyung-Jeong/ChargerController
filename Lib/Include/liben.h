////////////////////////////////////////////////////////////////////////
//
// COPYRIGHT(C)		: Top Wave Co. Ltd, 2020 -2030
//						ALL RIGHTS RESERVED
//
// FILENAME			: liben.h
//
//
// DESCRIPTION		: Header EN Library
//
// VERSION & DATE	: 2025.09.01
//
// ENVIRONMENT		: 
//
// Comment		: 
//
//				
////////////////////////////////////////////////////////////////////////

#ifndef _LIBEN_H_
#define _LIBEN_H_


// General -------------------------------------------------------------
//// Control : GPIO
//// Related HW : CM4
// GPIO를 사용하기 위해 제일 처음, 한번만 Call한다.
extern int gpio_initialise(void);


// ADC -----------------------------------------------------------------
//// Control : I2C
//// Related HW : MCP3021

#define SLOT_TEST	(0)

extern int adc_open(const char* dev_bus, int slave_addr);
extern int adc_read(int fd);
extern void adc_close(int fd);


// FAN -----------------------------------------------------------------
//// Control : Classic I/O (open-read-write-close)
//// Related HW : EMC2301

extern int fan_open(const char* dev_bus, int slave_addr);
extern void fan_close(int fd);

extern int fan_get_rpm(int fd);
extern void fan_set_step(int fd, int step);


// GPIO-Expand ---------------------------------------------------------
//// Control : I2C
//// Related HW : EMC2301

// GPIO Pin order
#define GPIO_12V_OUT	0
#define GPIO_LED_R		1
#define GPIO_LED_G		2
#define GPIO_LED_B		3

#define GPIO_LED		4
#define GPIO_RY_MC		5
#define GPIO_RY_OUT		6
#define GPIO_RY_RESET	7

#define GPIO_RSV_0		8
#define GPIO_RSV_1		9
#define GPIO_RSV_2		10

#define GPIO_STS_LED_0	11
#define GPIO_STS_LED_1	12

#define GPIO_HW_VER_0	13
#define GPIO_HW_VER_1	14
#define GPIO_HW_VER_2	15

// Pin Direction
#define MCP23017_INPUT    1
#define MCP23017_OUTPUT   0

// Pin Value
#define MCP23017_LOW      0
#define MCP23017_HIGH     1

// APIs
extern int gpio_exp_open(const char* dev_bus, int addr, int initial_value);
extern int gpio_exp_direction(int pin, int mode);
extern int gpio_exp_write(int pin, int value);
extern int gpio_exp_read(int pin);
extern int gpio_exp_read_all(void);
extern int gpio_exp_read_HW_Version(void);


// GPIO-in ---------------------------------------------------------
//// Control : generic gpio of Raspberry pi CM4
//// Related HW : CM4 gpio

// GPIO.input No ====================================
#define i_EMERGENCY			17
#define i_RY_MC_STATE		25
#define i_RY_OUT_STATE		16
#define i_USER_BUT2			6
#define i_USER_BUT1			23

#define i_RESVD0			26
#define i_RESVD1			27

// GPIO input & ouput definition
#define	INPUT				0
#define	OUTPUT			    1
// Pull-up, pull-down definition
#define	PUD_OFF			 	0
#define	PUD_DOWN		 	1
#define	PUD_UP			 	2

// Interrupt Condition definition
#define	INT_EDGE_SETUP		0
#define	INT_EDGE_FALLING	1
#define	INT_EDGE_RISING		2
#define	INT_EDGE_BOTH		3


extern int gpio_in_open(void);
extern void gpio_in_setup(int gpio_pin, int pull_up_down);

extern int gpio_in_register_ISR(int gpio_pin, int condition, void (*handle)(void));
extern int gpio_in_read(int gpio_pin);

extern void gpio_out_setup(int gpio_pin, int pull_up_down);
extern void gpio_out_write(int gpio_pin, int value);



// GPIO-PWM ---------------------------------------------------------
//// Control : gpio-HWed PWM of Raspberry pi CM4
//// Related HW : CM4 gpio-HWed PWM

extern int pwm_open(int pwm0_pin, int pwm1_pin);
extern int pwm_set_frequency(int frequency);
extern int pwm_set_duty(int pwm_pin ,int percent);


// RS-485 ---------------------------------------------------------
//// Control : UART <-> Tranceiver(MAX13487)
//// Related HW : UART <-> Tranceiver(MAX13487) : Mode change(Rx/Tx) is automatically performed 

extern int rs485_open(const char *rs485_bus, int bps, int blocking_read);
extern void rs485_close(int fd);
extern int rs485_read(int fd, char *buf, int len);
extern int rs485_write(int fd, char *data, int len);


// RS-232 ---------------------------------------------------------
//// Control : UART <-> Tranceiver(MAX3232)
//// Related HW : UART <-> Tranceiver(MAX3232)  
//// All functionalities are same to RS-485

#define rs232_open 		rs485_open
#define rs232_close		rs485_close
#define rs232_read		rs485_read
#define rs232_write		rs485_write



// CAN ---------------------------------------------------------
//// Control : use socketCAN 
//// Related HW : UART <-> Tranceiver(MCP2515)
#include <linux/can.h>
#include <linux/can/raw.h>

extern int can_open(const char *can_bus, int id_filtering, int your_id);
extern void can_close(int sock);
extern int can_read(int sock, struct can_frame *frame, int len);
extern int can_write(int sock, struct can_frame *frame, int len);
//extern void can_set_option(int req_id_filtering, int want_id);



///////////////////////////////////////////////////////////////////////////////
// RTC ---------------------------------------------------------
//// Control : I2C 
//// Related HW : i2c <-> RC3028  
extern int rtc_open(const char* dev_bus, int slave_addr);
extern void rtc_close(int fd);
extern int rtc_read(int fd, unsigned char *data);
extern void rtc_write(int fd, unsigned char *data);



#endif // #ifndef _LIBEN_H_


