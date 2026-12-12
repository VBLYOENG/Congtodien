#ifndef _RTC_H_
#define _RTC_H_

#include <project_config.h>
#include <project_debug.h>
#include <Wire.h>
#include <RtcDS1307.h>

typedef RtcDS1307<TwoWire> RTC;
typedef struct { char buf[9]; } hour_t;
typedef struct { char buf[11]; } day_t;
typedef struct { char buf[26]; } time_str_t;


bool init_rtc();
hour_t get_hour_str();
day_t get_day_str();
time_str_t get_time_str();
RtcDateTime get_rtc_date_time();
void set_rtc_date_time(RtcDateTime now);

#endif