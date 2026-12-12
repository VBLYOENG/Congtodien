#include <driver/rtc.h>
#include <driver/system.h>

#define RTC_TAG "RTC"

bool init_rtc()
{
    RTC *rtc = &device.rtc;
    rtc->Begin();
    rtc->GetIsRunning();
    sys.sys_reg.r.rtc = !rtc->LastError();
    update_register();
    uint8_t ret =  !rtc->LastError();
    CDT_DEBUG(WARNING_LOG, RTC_TAG, "rtc init: %d", ret);
    return ret;
}

hour_t get_hour_str()
{
    
    RTC *rtc = &device.rtc;
    hour_t h = {0};
    system_reg_t *reg = get_system_reg();
    RtcDateTime now;
    
    if(reg->r.rtc) {
        xSemaphoreTake(sync_system.rtc, portMAX_DELAY);
        now = rtc->GetDateTime();
        xSemaphoreGive(sync_system.rtc);
        
        snprintf_P(h.buf, 
            countof(h.buf),
            "%02u:%02u",
            now.Hour(),
            now.Minute());
    }
    return h;
    
}

day_t get_day_str()
{
    RTC *rtc = &device.rtc;
    day_t d = {0};
    system_reg_t *reg = get_system_reg();
    RtcDateTime now;

    if(reg->r.rtc) {
        xSemaphoreTake(sync_system.rtc, portMAX_DELAY);
        now = rtc->GetDateTime();
        xSemaphoreGive(sync_system.rtc);
        
        snprintf_P(d.buf, 
            countof(d.buf),
            "%02u-%02u-%04u",
            now.Month(),
            now.Day(),
            now.Year());
    }
    return d;

}

time_str_t get_time_str() 
{
    
    system_reg_t *reg = get_system_reg();
    RTC *rtc = &device.rtc;
    time_str_t t = {0};
    RtcDateTime now;
    if(reg->r.rtc) {
        // CDT_DEBUG(INFO_LOG, "RTC", "");
        xSemaphoreTake(sync_system.rtc, portMAX_DELAY);
        now = rtc->GetDateTime();
        xSemaphoreGive(sync_system.rtc);
        
        snprintf_P(t.buf, 
            countof(t.buf),
            "%02u-%02u-%04u %02u:%02u:%02u",
            now.Day(),
            now.Month(),
            now.Year(),
            now.Hour(),
            now.Minute(),
            now.Second());
    } else {
        sprintf(t.buf, "00:00 00/00/0000");
    }
    return t;
    
}

RtcDateTime get_rtc_date_time() 
{
    xSemaphoreTake(sync_system.rtc, portMAX_DELAY);
    RTC *rtc = &device.rtc;
    RtcDateTime now = rtc->GetDateTime();
    xSemaphoreGive(sync_system.rtc);
    return now;
    
}

void set_rtc_date_time(RtcDateTime now) 
{
    xSemaphoreTake(sync_system.rtc, portMAX_DELAY);
    RTC *rtc = &device.rtc;
    rtc->SetDateTime(now);
    xSemaphoreGive(sync_system.rtc);
}