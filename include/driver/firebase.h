#ifndef _FIREBASE_DRIVE_H_
#define _FIREBASE_DRIVE_H_

#include <Arduino.h>
#include <Firebase_ESP_Client.h>


typedef struct 
{
    FIREBASE_CLASS *firebase;
    FirebaseData fbdo;
    FirebaseAuth auth;
    FirebaseConfig config;
} firebase_t;

typedef struct {
    char version[8];
    char time_reset_pzem[26];
} info_get_server_t;

extern firebase_t fb;

void update_client();
bool init_firebase();
bool send_data_to_firebase(char *path, char *data);
info_get_server_t get_info_from_firebase(char *path);
#endif