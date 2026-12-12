#ifndef _PROJECT_DEBUG_H_
#define _PROJECT_DEBUG_H_

#include <stdio.h>
#include <project_config.h>
#include "esp_log.h"

#if DEBUG_MODE
#define CDT_DEBUG(level, tag, format, ...)                              ESP_LOG_LEVEL(level, tag, format, ##__VA_ARGS__)
#define ERROR_LOG                                                       ESP_LOG_ERROR
#define WARNING_LOG                                                     ESP_LOG_WARN
#define INFO_LOG                                                        ESP_LOG_INFO
#define DEBUG_LOG                                                       ESP_LOG_DEBUG
#else
#define CDT_DEBUG(level, tag, format, ...)
#endif

#endif