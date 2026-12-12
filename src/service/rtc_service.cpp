#include <service/rtc_service.h>
#include <driver/rtc.h>
#include <driver/system.h>
void update_rtc_service(void *pv) {
    struct tm timeinfo;
    RtcDateTime now;
    system_reg_t *reg;


    while (true) {
        now = get_rtc_date_time();
        reg = get_system_reg();
        if(reg->r.wifi || reg->r.ethenet) { // update rtc with internet 
            getLocalTime(&timeinfo);
            if(timeinfo.tm_year+1900 > 2024) {
                set_rtc_date_time(RtcDateTime(timeinfo.tm_year+1900,timeinfo.tm_mon+1,
                    timeinfo.tm_mday,timeinfo.tm_hour,timeinfo.tm_min,timeinfo.tm_sec));
                now = get_rtc_date_time();

                CDT_DEBUG(INFO_LOG, RTC_SERVICE_TAG, " UpdateRTC: %d-%d-%d %d:%d:%d", now.Year(), now.Month(), 
                now.Day(), now.Hour(), now.Minute(), now.Second());
                
                if(now.Year() >= 2024) {
                    vTaskDelete(NULL);
                }
            }
        } else {
            if(sys.ap.used) {   // update rtc with lora

            }
        }
        
        vTaskDelay(10000);
    }
}