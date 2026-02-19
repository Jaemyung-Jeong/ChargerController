////////////////////////////////////////////////////////////////////////
//
// COPYRIGHT(C)		: Top Wave Co. Ltd, 2020 -2030
//						ALL RIGHTS RESERVED
//
// FILENAME			: rtc_rv3028.c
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

#include <wiringPi.h>
#include <wiringPiI2C.h>

#include "liben.h"


int bcd2dec(int val) 
{
    return ((val / 16) * 10) + (val % 16);
}

int dec2bcd(int val) 
{
    return ((val / 10) * 16) + (val % 10);
}


int rtc_open(const char* dev_bus, int slave_addr)
{
	int fd;
	
    if((fd = wiringPiI2CSetupInterface(dev_bus, slave_addr)) < 0)  
    {
        printf("[RTC].. Error : open\n");
        return -1;
    } 
        
	printf("RTC(%d) : i2c(%s : 0x%x) opened!\n", fd, dev_bus, slave_addr);
    return fd;
}

void rtc_close(int fd)
{
	close(fd);
}



void rtc_write(int fd, unsigned char *data)
{
	wiringPiI2CWriteReg8(fd, 0x00, dec2bcd(*(data + 0)));			// sec
    wiringPiI2CWriteReg8(fd, 0x01, dec2bcd(*(data + 1)));			// min
    wiringPiI2CWriteReg8(fd, 0x02, dec2bcd(*(data + 2)));			// hour
    wiringPiI2CWriteReg8(fd, 0x04, dec2bcd(*(data + 4)));			// day
    wiringPiI2CWriteReg8(fd, 0x05, dec2bcd(*(data + 5)));			// month
    wiringPiI2CWriteReg8(fd, 0x06, dec2bcd(*(data + 6) % 100));		// year
}    



int rtc_read(int fd, unsigned char *data)
{
	*(data + 0) = bcd2dec(wiringPiI2CReadReg8(fd, 0x00));
	*(data + 1) = bcd2dec(wiringPiI2CReadReg8(fd, 0x01));
	*(data + 2) = bcd2dec(wiringPiI2CReadReg8(fd, 0x02));
	*(data + 4) = bcd2dec(wiringPiI2CReadReg8(fd, 0x04));
	*(data + 5) = bcd2dec(wiringPiI2CReadReg8(fd, 0x05));
	*(data + 6) = bcd2dec(wiringPiI2CReadReg8(fd, 0x06));
	
	return 1;
}


