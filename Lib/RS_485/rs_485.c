////////////////////////////////////////////////////////////////////////
//
// COPYRIGHT(C)		: Top Wave Co. Ltd, 2020 -2030
//						ALL RIGHTS RESERVED
//
// FILENAME			: fan_test.c
//
//
// DESCRIPTION		: C Source for testing ADC MCP3021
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

#include <signal.h>
#include <pthread.h>

#include <fcntl.h>
#include <termios.h>

#include "liben.h"




int rs485_open(const char *rs485_bus, int bps, int blocking_read)
{
    //int fd = open(rs485_bus, O_RDWR | O_NOCTTY | O_NDELAY);
    int fd = open(rs485_bus, O_RDWR | O_NOCTTY);
    if (fd < 0) 
    {
        printf("RS-485(%s) Open : ERROR\n", rs485_bus);
        return -1;
    }

    struct termios options;
    tcgetattr(fd, &options);

    cfsetispeed(&options, bps);
    cfsetospeed(&options, bps);

  	options.c_cflag |= CS8;     						// 8 data bits
  	options.c_cflag &= ~PARENB; 						// No parity
    options.c_cflag &= ~CSTOPB; 						// 1 stop bit
    options.c_cflag |= CREAD | CLOCAL;					// acivate receive, ignore modem control line
    //options.c_cflag &= ~CSIZE;
    
    options.c_lflag = 0; 								// LF receive filter unused
  	options.c_iflag = IGNPAR; 							// No parity
    options.c_oflag = 0; 								// Raw output

	if(blocking_read)
	{
	    options.c_cc[VMIN] = 1;							// [VMIN, VTIME] = [1,0] = {blocking read, wiat 1 byte at least} **
	    options.c_cc[VTIME] = 0;							
	}
	else
	{
	    options.c_cc[VMIN] = 0;							// [VMIN, VTIME] = [0,0] = {return no delay even if no revecie data} **
	    options.c_cc[VTIME] = 0;							
    }

    tcflush (fd, TCIFLUSH );							// Initialize serial port
    tcsetattr(fd, TCSANOW, &options);					// save parameter to serial port

    //printf("RS-485(%s:%d) Opened(fd :%d)\n", rs485_bus, bps, fd);
    return fd;			
}

void rs485_close(int fd)
{
	close(fd);
}


/*
	MAX13487 : Don't need mode change 
			 : Mode change(Rx/Tx) is automatically performed
*/

// rx(read) function ======================================
int rs485_read(int fd, char *buf, int len)
{
	int n;
	
    n = read(fd, buf, len);
    if(n > 0) 
    {
        buf[n] = '\0';
	}
	return n;		// n>0 : read n byte, else : read error
}


// tx(write) function ======================================
int rs485_write(int fd, char *data, int len)
{
	int n;

     n = write(fd, data, len);
	tcdrain(fd);

	return n;
}


