////////////////////////////////////////////////////////////////////////
//
// COPYRIGHT(C)		: Top Wave Co. Ltd, 2020 -2030
//						ALL RIGHTS RESERVED
//
// FILENAME			: adc_mcp3021.c
//
//
// DESCRIPTION		: C Source 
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

#include"liben.h"


// Method to access i2c bus
#define ACCESS_WIRINGPI		0
#define ACCESS_CLASSIC		1

#define METHOD_I2C			(ACCESS_WIRINGPI)


#if (METHOD_I2C == ACCESS_WIRINGPI)


#if (SLOT_TEST)
typedef struct _i2c_opened
{
	int	allocated;
	char name_dev_bus[12];
}sI2COpened;

sI2COpened i2c_opened[10];

int find_free_slot(int fd)
{
	int i;

	for(i = 0; i < 10; i++)
	{
		if(i2c_opened[i].allocated == 0)
			return i;		// find free slot
	}
	return -1;	// slot is full
}

void allocate_i2c_slot(int slot, char* name, int fd)
{
	i2c_opened[slot].allocated = fd;
	strcpy(i2c_opened[slot].name_dev_bus, name);
}

char *find_slot_name(int fd)
{
	int i;

	for(i = 0; i < 10; i++)
	{
		if(i2c_opened[i].allocated == fd)
			return i2c_opened[i].name_dev_bus;
	}
	return NULL;
}


void clear_slot_by_fd(int fd)
{
	i2c_opened[fd].allocated = 0;
	strcpy(i2c_opened[fd].name_dev_bus, "");
}

void clear_slot(void)
{
	int i;

	for(i = 0; i < 10; i++)
		clear_slot_by_fd(i);
}
#endif


int adc_open(const char* dev_bus, int slave_addr)
{
	int fd;
	int slot = 0;

	if((fd = wiringPiI2CSetupInterface(dev_bus, slave_addr)) < 0)
	{
		printf("%s (Addr : 0x%x) Error : Not open\n", dev_bus, slave_addr);
		return -1;
	}
#if (SLOT_TEST)	
	if((slot = find_free_slot(fd)) < 0)
	{
		printf("%s (Addr : 0x%x) Error : Slot Full\n", dev_bus, slave_addr);
		return -1;
	}
	allocate_i2c_slot(slot, (char *)dev_bus, fd);
#endif

	printf("%s (Addr : 0x%x) opened. slot(%d)\n", dev_bus, slave_addr, slot);
	return fd;
}


int adc_write(int fd)
{

	return 1;
}


/* :: i2c ADC (MCP3021)
	---- data order (MSB first) ----
	|-----------  byte[0]  ---------|		|------------- byte[1] ---------|
	|	|	|	|	|	|	|	|	|  ACK	|	|	|	|	|	|	|	|	|
					  9	  8	  7	  6			  5	  4   3   2   1   0
	==> byte[0] << 6 | byte[1] >> 2

	0 0 0 0 0 0 9 8 7 6 0 0 0 0 0 0 
|	0 0 0 0 0 0 0 0 0 0 5 4 2 2 1 0 
-------------------------------------
	0 0 0 0 0 0 9 8 7 6 5 4 2 2 1 0 
*/


int adc_read(int fd)
{
	unsigned char buf[2];
    int16_t val;

	if(read(fd, buf, 2) != 2)
	{
#if (SLOT_TEST)	
		printf("%s  Error : Read\n", find_slot_name(fd));
#else
		printf("I2C Error : Read\n");
#endif		
		return -1;	
	}
	//printf("0x%x, 0x%x ", buf[0], buf[1]);
    val = ((int16_t)buf[0] << 6) | ((int16_t)buf[1] >> 2);
	return (int)val;
}

void adc_close(int fd)
{
#if (SLOT_TEST)	
	clear_slot_by_fd(fd);
#else

#endif
	return;
}

#if (SLOT_TEST)	
void adc_first_initialization(void)
{
	clear_slot();
}
#endif

#else
 	//classic method
#endif
