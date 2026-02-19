////////////////////////////////////////////////////////////////////////
//
// COPYRIGHT(C)		: Top Wave Co. Ltd, 2020 -2030
//						ALL RIGHTS RESERVED
//
// FILENAME			: can_test.c
//
//
// DESCRIPTION		: C Source for testing CAN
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

#include <sys/types.h>
#include <sys/socket.h>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <sys/ioctl.h>

#include "liben.h"


#if 1
int can_open(const char *can_bus, int id_filtering, int your_id)
{
    int sock;
    struct sockaddr_can addr;
    struct ifreq ifr;

    // create CAN Socket
    if ((sock = socket(PF_CAN, SOCK_RAW, CAN_RAW)) < 0) 
    {
        printf("[CAN].. Error : Socket Creation\n");
        return -1;
    }

	// specify CAN Interface Name (ex) "can0", "can1"
    strcpy(ifr.ifr_name, can_bus);
    if (ioctl(sock, SIOCGIFINDEX, &ifr) < 0) 
    {
        printf("[CAN].. Error : ioctl\n");
        close(sock);
        return -1;
    }

    // ID Filtering :: Id filtering is effective prio to bind()
    if(id_filtering)
    {
		struct can_filter id_filter;

		id_filter.can_id = your_id | CAN_EFF_FLAG;     // CAN_EFF_FLAG = 0x1FFFFFFFF
		id_filter.can_mask = CAN_EFF_MASK | CAN_EFF_FLAG;
		
		setsockopt(sock, SOL_CAN_RAW, CAN_RAW_FILTER, &id_filter, sizeof(id_filter));
    }

	// bind the socket to the CAN interface
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;
    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) 
    {
        printf("[CAN].. Error : bind\n");
        close(sock);
        return -1;
    }

    printf("[CAN] %s opened!\n", can_bus);
    return sock;
}
#else
int can_req_id_filter = 0;
struct can_filter id_filter;

int can_open(const char *can_bus)
{
    int sock;
    struct sockaddr_can addr;
    struct ifreq ifr;

    // create CAN Socket
    if ((sock = socket(PF_CAN, SOCK_RAW, CAN_RAW)) < 0) 
    {
        printf("[CAN].. Error : Socket Creation\n");
        return -1;
    }

	// specify CAN Interface Name (ex) "can0", "can1"
    strcpy(ifr.ifr_name, can_bus);
    if (ioctl(sock, SIOCGIFINDEX, &ifr) < 0) 
    {
        printf("[CAN].. Error : ioctl\n");
        close(sock);
        return -1;
    }

    if(can_req_id_filter)
    {
		setsockopt(sock, SOL_CAN_RAW, CAN_RAW_FILTER, &id_filter, sizeof(id_filter));
    }

	// bind the socket to the CAN interface
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;
    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) 
    {
        printf("[CAN].. Error : bind\n");
        close(sock);
        return -1;
    }

    printf("[CAN] %s opened!\n", can_bus);
    return sock;
}

void can_set_option(int req_id_filtering, int want_id)
{
	if(req_id_filtering)
	{
	    // ID Filtering :: Id filtering is effective prio to bind()
		id_filter.can_id = your_id | CAN_EFF_FLAG;     // CAN_EFF_FLAG = 0x1FFFFFFFF
		id_filter.can_mask = CAN_EFF_MASK | CAN_EFF_FLAG;
	}
	else
		memset(&id_filter, 0, sizeof(id_filter));
		
	can_req_id_filter = req_id_filtering;
}
#endif



void can_close(int sock)
{
	close(sock);
}	



int can_read(int sock, struct can_frame *frame, int len)
{
    int nbytes = read(sock, frame, len);
    if (nbytes < 0) 
    {
        printf("[CAN].. Error : read\n");
        return -1;
    }
    return nbytes;
}


int can_write(int sock, struct can_frame *frame, int len)
{
    int nbytes = write(sock, frame, len);
    if (nbytes < 0) 
    {
        printf("[CAN].. Error : write\n");
        return -1;
    }
    return nbytes;
}


