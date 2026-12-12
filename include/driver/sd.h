#ifndef _SD1_H_
#define _SD1_H_

#include <SD.h>
#include <FS.h>
#include <SPI.h>
#include <hardware_config.h>
#include <project_debug.h>

#define SD_TAG "SD_DEBUG"

typedef enum {
    sd_ok = 0,
    sd_fail = 1,
    sd_mount_fail = 2,
    sd_open_fail = 3,
    sd_not_dir = 4
} SD_LOG;


bool init_sd();
void end_sd();
bool sd_begin();
uint8_t get_card_type_sd();
uint64_t get_card_size_sd();
uint64_t get_total_space_sd();
uint64_t get_use_space_sd();
uint8_t list_dir_sd(const String &dirname, uint8_t levels);
uint8_t create_dir_sd(String path);
uint8_t remove_dir_sd(const String &path);
uint8_t rename_file_sd(const String &path1, const String &path2);
uint8_t delete_file_sd(const String &path);
uint8_t read_file_sd(String path, uint8_t (*callbackFuncReadFile)(File*));
uint8_t get_file_sd(File *file, String path);
uint8_t append_file_txt_sd(String path, String data);

uint8_t read_file8_t(File *file);
uint16_t read_file16_t(File *file);
uint32_t read_file32_t(File *file);
uint64_t read_file64_t(File *file);
size_t read_file_buff(File *file, uint8_t *buff, size_t size);


#endif