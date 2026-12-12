#include <SD.h>
#include <FS.h>
#include <SPI.h>
#include <hardware_config.h>
#include <project_debug.h>
#include <driver/sd.h>
#include <driver/system.h>


bool init_sd()
{
    // bool ret = SD.begin(SD_CS);
    bool ret = 0;
    sys.sys_reg.r.sd = ret;
    update_register();
    CDT_DEBUG (WARNING_LOG, SD_TAG, "sd init: %d", ret);
    return ret;
}

bool sd_begin()
{
    
    bool ret = SD.begin(SD_CS);
    
    return ret;
}

void end_sd()
{
    
    SD.end();
    
}
uint8_t get_card_type_sd()
{
     
    uint8_t ret = SD.cardType();
    
    return ret;

}
uint64_t get_card_size_sd()
{
    
    uint64_t size = SD.cardSize()/ (1024 * 1024);
    
    return size;
}
uint64_t get_total_space_sd()
{
    
    uint64_t size = SD.totalBytes() / (1024 * 1024);
    
    return size;
}
uint64_t get_use_space_sd()
{
    
    uint64_t size = SD.usedBytes() / (1024 * 1024);
    
    return size;
}
uint8_t list_dir_sd(const String &dirname, uint8_t levels)
{
    CDT_DEBUG(INFO_LOG, SD_TAG, "Listing directory: %s\n", dirname);
     
    File root = SD.open(dirname);
    if(!root){
        CDT_DEBUG(ERROR_LOG, SD_TAG, "Failed to open directory");
        
        return sd_open_fail;
    }
    if(!root.isDirectory()){
        CDT_DEBUG(ERROR_LOG, SD_TAG, "Not a directory");
        
        return sd_not_dir;
    }

    File file = root.openNextFile();
    while(file){
        if(file.isDirectory()){
            CDT_DEBUG(INFO_LOG, SD_TAG, "  DIR : %s", file.name());
            if(levels){
                list_dir_sd(file.path(), levels -1);
            }
        } else {
            CDT_DEBUG(INFO_LOG, SD_TAG, "  FILE: %s", file.name());
            CDT_DEBUG(INFO_LOG, SD_TAG, "  SIZE: %d", file.size());
        }
        file = root.openNextFile();
    }
    
    return sd_ok;
}
uint8_t create_dir_sd(String path)
{
    CDT_DEBUG(INFO_LOG, SD_TAG, "Creating Dir: %s\n", path.c_str());
    
    if(SD.mkdir(path)){
        
        CDT_DEBUG(INFO_LOG, SD_TAG, "Dir created");
        return sd_ok;
    } else {
        
        CDT_DEBUG(ERROR_LOG, SD_TAG, "mkdir failed");
        return sd_fail;
    }
}
uint8_t remove_dir_sd(const String &path)
{
    CDT_DEBUG(INFO_LOG, SD_TAG, "Removing Dir: %s\n", path);
    
    if(SD.rmdir(path)){
        
        CDT_DEBUG(INFO_LOG, SD_TAG, "Dir removed");
        return sd_ok;
    } else {
        
        CDT_DEBUG(ERROR_LOG, SD_TAG, "rmdir failed");
        return sd_fail;
    }
}
uint8_t rename_file_sd(const String &path1, const String &path2)
{
    CDT_DEBUG(INFO_LOG, SD_TAG, "Renaming file %s to %s\n", path1, path2);
    
    if (SD.rename(path1, path2)) {
        
        CDT_DEBUG(INFO_LOG, SD_TAG, "File renamed");
        return sd_ok;
    } else {
        
        CDT_DEBUG(ERROR_LOG, SD_TAG, "Rename failed");
        return sd_fail;
    }
}
uint8_t delete_file_sd(const String &path)
{
    CDT_DEBUG(INFO_LOG, SD_TAG, "Deleting file: %s\n", path);
    
    if(SD.remove(path)){
        
        CDT_DEBUG(INFO_LOG, SD_TAG, "File deleted");
        return sd_ok;
    } else {
        
        CDT_DEBUG(ERROR_LOG, SD_TAG, "Delete failed");
        return sd_fail;
    }
}
uint8_t read_file_sd(String path, uint8_t (*callbackFuncReadFile)(File*))
{
    CDT_DEBUG(INFO_LOG, SD_TAG, "Reading file: %s\n", path);
    
    File file = SD.open(path);
    if(!file){
        
        CDT_DEBUG(ERROR_LOG, SD_TAG, "Failed to open file for reading");
        return sd_fail;
    }

    CDT_DEBUG(INFO_LOG, SD_TAG, "Read from file: %s\n", file.name());
    callbackFuncReadFile(&file);
    file.close();
    
    return sd_ok;
}
uint8_t get_file_sd(File *file, String path)
{
    
    File f = SD.open(path);
    if(!file){
        
        CDT_DEBUG(ERROR_LOG, SD_TAG, "Failed to open file for reading");
        return sd_fail;
    }
    file = &f;
    
    CDT_DEBUG(INFO_LOG, SD_TAG, "Open from file: %s\n", f.name());
    return sd_ok;
}
uint8_t append_file_txt_sd(String path, String data)
{
    
    File f = SD.open(path, FILE_APPEND, true);
    if(!f){
        if(SD.mkdir(path)) {    
            f = SD.open(path, FILE_WRITE, true);
        }
        if(!f) {
            
            // CDT_DEBUG(ERROR_LOG, SD_TAG, "Failed to open file for reading");
            return sd_fail;
        }
    }
    if(f.println(data) > 0) {
        f.close();
        return sd_ok;
    }
    
    // CDT_DEBUG(INFO_LOG, SD_TAG, "Append %s: %s\n", path.c_str(), data.c_str());
    return sd_fail;
}

uint8_t read_file8_t(File *file)
{
    
    if(!file){
        
        CDT_DEBUG(ERROR_LOG, SD_TAG, "Failed to open file for reading");
        return sd_fail;
    } else {
        uint8_t size = file->read();
        
        return size;
    }
}
uint16_t read_file16_t(File *file)
{
    
    if(!file){
        
        CDT_DEBUG(ERROR_LOG, SD_TAG, "Failed to open file for reading");
        return sd_fail;
    } else {
        uint16_t result;
        ((uint8_t *)&result)[0] = file->read(); // LSB
        ((uint8_t *)&result)[1] = file->read(); // MSB
        
        return result;
    }
}
uint32_t read_file32_t(File *file)
{
    
    if(!file){
        
        CDT_DEBUG(ERROR_LOG, SD_TAG, "Failed to open file for reading");
        return sd_fail;
    } else {
        uint32_t result;
        ((uint8_t *)&result)[0] = file->read(); // LSB
        ((uint8_t *)&result)[1] = file->read();
        ((uint8_t *)&result)[2] = file->read();
        ((uint8_t *)&result)[3] = file->read(); // MSB
        
        return result;
    }
}
uint64_t read_file64_t(File *file)
{
    
    if(!file){
        
        CDT_DEBUG(ERROR_LOG, SD_TAG, "Failed to open file for reading");
        return sd_fail;
    } else {
        uint64_t result;
        ((uint8_t *)&result)[0] = file->read(); // LSB
        ((uint8_t *)&result)[1] = file->read();
        ((uint8_t *)&result)[2] = file->read();
        ((uint8_t *)&result)[3] = file->read();
        ((uint8_t *)&result)[4] = file->read();
        ((uint8_t *)&result)[5] = file->read();
        ((uint8_t *)&result)[6] = file->read();
        ((uint8_t *)&result)[7] = file->read(); // MSB
        
        return result;
    }
}
size_t read_file_buff(File *file, uint8_t *buff, size_t size)
{
    
    if(!file){
        
        CDT_DEBUG(ERROR_LOG, SD_TAG, "Failed to open file for reading");
        return sd_fail;
    } else {
        size_t size = file->read(buff, size);
        
        return size;
    }
}