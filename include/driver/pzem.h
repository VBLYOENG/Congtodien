#ifndef _PZEM_H_
#define _PZEM_H_

#include <hardware_config.h>
#include <project_debug.h>
#include <PZEM004Tv30.h>
#include <driver/rtc.h>
#include <hardware_config.h>

typedef PZEM004Tv30 PZEM;
typedef struct {
    float volt, current, power, energy, frequency, pf;
    uint8_t mac[6];
    time_str_t time;
} PZEM_DATA;
typedef struct {uint8_t buf[128];} pzem_data_str_t;

bool init_pzem();
bool reset_pzem();
bool get_data_pzem(PZEM_DATA *pzem_data);
pzem_data_str_t convert_pzem_data_str(PZEM_DATA *data);

#endif