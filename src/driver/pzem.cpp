#include <driver/pzem.h>
#include <driver/system.h>

#define PZEM_TAG "PZEM"

bool init_pzem()
{
    PZEM *pzem = &device.pzem;
    if(pzem) {
        sys.sys_reg.r.pzem = 1;
        update_register();
        CDT_DEBUG(WARNING_LOG, PZEM_TAG, "PZEM004T initialized");
        return true;
    } else {
        sys.sys_reg.r.pzem = 0;
        update_register();
        CDT_DEBUG(WARNING_LOG, PZEM_TAG, "PZEM004T not initialized");
        return false;
    }
}

bool reset_pzem()
{
    PZEM *pzem = &device.pzem;
    xSemaphoreTake(sync_system.pzem, portMAX_DELAY);
    bool ret = pzem->resetEnergy();
    xSemaphoreGive(sync_system.pzem);
    if(ret) {
        CDT_DEBUG(WARNING_LOG, PZEM_TAG, "Reset energy success");
        return true;
    } else {
        CDT_DEBUG(WARNING_LOG, PZEM_TAG, "Reset energy failed");
        return false;
    }
}

bool get_data_pzem(PZEM_DATA *pzem_data)
{
    PZEM *pzem = &device.pzem;
    xSemaphoreTake(sync_system.pzem, portMAX_DELAY);
    pzem_data->volt = pzem->voltage();
    pzem_data->current = pzem->current();
    pzem_data->power = pzem->power();   
    pzem_data->energy = pzem->energy();
    pzem_data->frequency = pzem->frequency();
    pzem_data->pf = pzem->pf();
    xSemaphoreGive(sync_system.pzem);
    pzem_data->time = get_time_str();
    memcpy(pzem_data->mac, sys.mac, 6);

    if(isnan(pzem_data->volt)||isnan(pzem_data->current)||isnan(pzem_data->power)||isnan(pzem_data->energy)\
        ||isnan(pzem_data->frequency)||isnan(pzem_data->pf)) {
            pzem_data->volt = 0;
            pzem_data->current = 0;
            pzem_data->power = 0;
            pzem_data->energy = 0;
            pzem_data->frequency = -1;
            pzem_data->pf = -1;
// #if DEBUG_MODE
//             return true;
// #endif
            return false;
        }

    return true;
}

pzem_data_str_t convert_pzem_data_str(PZEM_DATA *data) {
    pzem_data_str_t str;

    sprintf((char*)str.buf, "{V:%.1fV C:%.1fA P:%.1fW E:%.1fWh F:%.1fHz PF:%.1f T:%s MAC:%02X:%02X:%02X:%02X:%02X:%02X\n}", 
        data->volt, data->current, data->power, data->energy, data->frequency, data->pf, data->time.buf, data->mac[0], data->mac[1], data->mac[2], data->mac[3], data->mac[4], data->mac[5]);

    return str;
}