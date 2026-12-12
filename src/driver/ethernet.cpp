#include <project_config.h>
#include <project_debug.h>
#include <hardware_config.h>
#include <driver/ethernet.h>
#include <driver/system.h>
#include <esp_mac.h>

bool init_ethernet()
{
    ethernet_t *eth = &device.eth;
    // WiFi may not be started yet when this runs, so sys.mac can still be
    // all zeros. Read the factory MAC from efuse before DHCP.
    if(!check_mac(sys.mac)) {
        esp_read_mac(sys.mac, ESP_MAC_WIFI_STA);
    }
    eth->eth->init(ETHERNET_CS);
    eth->eth_client.setTimeout(1000);
    if(eth->eth->begin(sys.mac, 1000, 5000) == 0) {
        CDT_DEBUG(INFO_LOG, ETH_TAG, "Failed to configure Ethernet using DHCP");
        if(eth->eth->hardwareStatus() == EthernetNoHardware) {
            CDT_DEBUG(ERROR_LOG, ETH_TAG, "Ethernet shield was not found.  Sorry, can't run without hardware. :(");
        }
        if(eth->eth->linkStatus() == LinkOFF) {
            CDT_DEBUG(ERROR_LOG, ETH_TAG, "Ethernet cable is not connected.");
        }
        sys.sys_reg.r.ethenet = 0;
        update_register();
        return false;
    } else {
        *(uint32_t*)sys.ip = (uint32_t) eth->eth->localIP();
        CDT_DEBUG(INFO_LOG, ETH_TAG, "DHCP assigned IP: %d:%d:%d:%d", sys.ip[0], sys.ip[1], sys.ip[2], sys.ip[3]);
        sys.sys_reg.r.ethenet = 1;
        update_register();
        return true;
    }
}

bool is_ethernet_connected() {
    // xSemaphoreTake(sync_system.spi1_lan_sd, portMAX_DELAY);
    ethernet_t *eth = &device.eth;
    bool ret = (eth->eth->linkStatus() == LinkON);
    // xSemaphoreGive(sync_system.spi1_lan_sd);
    return ret;
}
