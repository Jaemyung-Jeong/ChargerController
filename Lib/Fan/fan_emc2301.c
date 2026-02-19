////////////////////////////////////////////////////////////////////////
//
// COPYRIGHT(C)		: Top Wave Co. Ltd, 2020 -2030
//						ALL RIGHTS RESERVED
//
// FILENAME			: fan_emc2301.c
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

#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>

#include <unistd.h>
#include <linux/i2c-dev.h>  
#include <sys/ioctl.h>

#include"liben.h"

#define EMC2301_PRODUCT_ID              (0xFD)	
#define EMC2301_MANUFACTURER_ID         (0xFE)	
#define EMC2301_FANSETTING            	(0x30)
#define EMC2301_FANCONFIG1             	(0x32)
#define EMC2301_FANCONFIG2             	(0x33)
#define EMC2301_TACHREADMSB            	(0x3E)
#define EMC2301_TACHREADLSB            	(0x3F)


#define FACT_PRODUCT_ID					(0x37)		// value of product_id
#define FACT_MANUFACTURER_ID			(0x5d)		// value of manufacture_id

#define EDGES							(5) 		//(typically 5 for a 2 pole fan)

#define TACHO_FREQUENCY					(32768)

#define	MULTIPLIER			 			(1)
#define POLES				 			(2)



void fan_write(int fd, unsigned char addr, unsigned char value)
{
	char wbuf[2]={addr, value};
	
    write(fd, wbuf, 2);
}



int fan_read(int fd, unsigned char addr)
{
    char rbuf[2]={0};
    unsigned char temp[1] = {addr};
    
    write(fd, temp, 1); 
	if(read(fd, rbuf, 1) != 1)
	{
		printf("I2C Error : Read\n");
		return -1;	
	}
	return (int)rbuf[0];
}


int fan_check_HW(int fd)
{
	int P_ID = fan_read(fd, EMC2301_PRODUCT_ID);
	int M_ID = fan_read(fd, EMC2301_MANUFACTURER_ID);
	
	if(P_ID == FACT_PRODUCT_ID && M_ID == FACT_MANUFACTURER_ID)
		return 1;
	else
	{
		printf("FAN :ID Error, Product id(%x:%x), Manuf_id(%x:%x)\n", FACT_PRODUCT_ID, P_ID, FACT_MANUFACTURER_ID, M_ID);
		return -1;
	}	
}


int fan_open(const char* dev_bus, int slave_addr)
{
	int fd;
	
    if((fd = open(dev_bus, O_RDWR)) < 0)  
    { 
        printf("FAN : i2c Error : open\n");
        return -1;
    } 
        
    if(ioctl(fd, I2C_SLAVE, slave_addr) < 0)  
    {  
        printf("FAN : i2c Error : ioctl\n");
        return -1;
    }

    if((fan_check_HW(fd) < 0))
    {
        printf("FAN : Error : ID is different!\n");
        return -2;
    }
    	
	printf("FAN : i2c opened!\n");
    return fd;
}

void fan_close(int fd)
{
	close(fd);
	return;
}



// Read tacho meter reading
// Tacho meter Ragne : 480 -- 16000 RPM
/*
FAN_SPEED = ((EDGES - 1) * MULTIPLIER * TACHO_FREQUENCY * 60) / (POLES * count);

	EDGES : no of edges = 5
	MULTIPLIER : multiplier defined by RANGE bit 
	FREQUENCY : 32768
	POLES : no of poles on the fan = 2

*/
int fan_get_rpm(int fd)
{
	int rpm;
	int count = 0;
	unsigned char tachoCount_MSB = fan_read(fd, EMC2301_TACHREADMSB);
	unsigned char tachoCount_LSB = fan_read(fd, EMC2301_TACHREADLSB);	

	
	count = tachoCount_MSB << 5 | tachoCount_LSB >> 3;
	
	rpm = ((EDGES - 1) * MULTIPLIER * TACHO_FREQUENCY * 60) / (POLES * count);

	// compensation rpm : 480
	rpm -= 480;
	if(rpm < 0)
		rpm = 0;

	//printf("count : %d\r\n", count);
	return rpm;
}


void fan_set_step(int fd, int step)
{
	fan_write(fd, EMC2301_FANCONFIG2, 0x40);
	fan_write(fd, EMC2301_FANCONFIG1, 0x00); 
	fan_write(fd, EMC2301_FANSETTING, step);
}


