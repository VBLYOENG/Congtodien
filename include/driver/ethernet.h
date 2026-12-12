#ifndef _ETHERNET_H_
#define _ETHERNET_H_

#include <Ethernet.h>
#include <EthernetClient.h>

#define ETH_TAG "ETH"

typedef struct {
    EthernetClass *eth;
    EthernetClient eth_client;
} ethernet_t;


bool init_ethernet();
bool is_ethernet_connected();


#endif