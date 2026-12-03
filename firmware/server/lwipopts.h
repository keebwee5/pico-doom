#ifndef DOOM_SERVER_LWIPOPTS_H
#define DOOM_SERVER_LWIPOPTS_H

#define NO_SYS 1
#define LWIP_SOCKET 0
#define LWIP_NETCONN 0
#define LWIP_IPV4 1
#define LWIP_IPV6 0
#define LWIP_DHCP 1
#define MEM_ALIGNMENT 4
#define MEM_SIZE (16 * 1024)
#define PBUF_POOL_SIZE 16
#define MEMP_NUM_TCP_PCB 6
#define LWIP_HTTPD_CUSTOM_FILES 1
#define HTTPD_FSDATA_FILE "dashboard_fsdata.h"

/* API responses are allocated per request and freed when httpd closes the file. */
#define HTTP_IS_DATA_VOLATILE(hs) TCP_WRITE_FLAG_COPY

#endif
