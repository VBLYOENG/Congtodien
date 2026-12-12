#include <service/lora_service.h>
#include <service/send_data_service.h>
#include <driver/system.h>
#include <crypt/rsa.h>
#include <crypt/sha.h>
#include <crypt/crc16.h>

uint8_t scan = 0;
uint8_t connect = 0;
uint8_t key = 0;
uint8_t mac_v[6];
lora_info_t *sta = NULL;
lora_info_t *ap = &sys.ap;
int rssi = -9999;

void send_handle_lora(void *pv) {
    service_t *service = get_service(SEND_HANDLE_LORA);
    service_t *lora_service = get_service(LORA_SERVICE);
    lora_service_instruction_t ins_send;
    lora_service_instruction_t ins_recei;
    header_message_lora_t *header = &ins_send.mes.r.header;
    content_message_lora_t *content = &ins_send.mes.r.message;
    
    

    while(true) {
        if(xQueueReceive(service->queue, &ins_recei, portMAX_DELAY) == pdPASS) {
            
            switch (ins_recei.type)     // check command received
            {
            case SEND_HANDLE_SCAN:  // gateway received command scan
                if(!sys.ap.used && !scan && !connect && setting.r.sta_lora) {
                    ins_send.mes = {0};
                    ins_send.task_id = SEND_HANDLE_LORA;
                    ins_send.type = LORA_SEND_SERVICE;

                    header->r.type = TYPE_SCAN;

                    xQueueSend(lora_service->queue, &ins_send, TIME_DELAY_QUEUE);
                    CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "SEND_HANDLE_SCAN");
                    scan = 1;
                    rssi = -9999;
                    memset(mac_v, 0, sizeof(mac_v));
                }
                ins_recei = {0};
                break;
            
            case SEND_DATA_SCAN :   // station send command scan
                
                ins_send.mes = {0};
                ins_send.task_id = SEND_HANDLE_LORA;
                ins_send.type = LORA_SEND_SERVICE;

                memcpy(header->r.dist, ins_recei.mes.r.header.r.addr, 6);
                memcpy(header->r.addr, sys.mac, 6);
                
                header->r.type = TYPE_DATA_SCAN;

                xQueueSend(lora_service->queue, &ins_send, TIME_DELAY_QUEUE);
                CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "SEND_DATA_SCAN");

                ins_recei = {0};
                break;
                
            case SEND_HANLDE_CONNECT:   // station send command connect
                scan = 0;
                ins_send = {0};
                
                ins_send.task_id = SEND_HANDLE_LORA;
                ins_send.type = LORA_SEND_SERVICE;

                memcpy(header->r.dist, ins_recei.mes.r.header.r.addr, 6);

                header->r.type = TYPE_REQUEST_CONNECT;
                // set_key
                free_key_rsa_str(&ap->key_str);
                // 
                xQueueSend(lora_service->queue, &ins_send, TIME_DELAY_QUEUE);
                CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "SEND_HANDLE_CONNECT");
                connect++;
                ins_recei = {0};
                
            break;
                
            case SEND_DATA_CONNECT:     // gateway send key
                ins_send = {0}; 
                ins_send.task_id = SEND_HANDLE_LORA;
                ins_send.type = LORA_SEND_SERVICE;

                memcpy(header->r.dist, ins_recei.mes.r.header.r.addr, 6);

                header->r.type = TYPE_RSA_KEY_E;

                // generate key
                sta = create_lora_sta();
                if(sta != NULL) {
                    free_rsa(&sta->rsa);
                    free_key_rsa(&sta->key);
                    free_key_rsa_str(&sta->key_str);
                    init_rsa(&sta->rsa);
                    init_key_rsa(&sta->key);
                    generate_key_rsa(&sta->rsa, &sta->key);
                    convert_key_to_str(&sta->key, &sta->key_str, 1);
                    CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "KEY N: %s", sta->key_str.N.buf);
                    CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "KEY E: %s", sta->key_str.E.buf);

                    strncpy((char*)content->r.message, sta->key_str.N.buf, 128);
                    CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "SEND KEY N1: %s", content->r.message);
                    header->r.length = strlen((char*)content->r.message);
                    xQueueSend(lora_service->queue, &ins_send, TIME_DELAY_QUEUE);

                    strcpy((char*)content->r.message, sta->key_str.N.buf+128);
                    CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "SEND KEY N2: %s", content->r.message);
                    header->r.length = strlen((char*)content->r.message);
                    xQueueSend(lora_service->queue, &ins_send, TIME_DELAY_QUEUE);

                    CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "SEND_DATA_CONNECT: KEY N");
                }

                ins_recei = {0};
                break;

            case SEND_HANDLE_CONNECTED:     // station received key và send command connected
                
                if(key == 0 ) {     // Receiver 1/2 key (key 256 byte)
                    free_rsa(&ap->rsa);
                    free_key_rsa(&ap->key);
                    free_key_rsa_str(&ap->key_str);
                    init_rsa(&ap->rsa);
                    init_key_rsa(&ap->key);
                    sprintf(ap->key_str.N.buf, "%s", ins_recei.mes.r.message.r.message);
                    // memcpy(ap->key_str.N.buf, ins_recei.mes.r.message.r.message, 128);
                    sprintf(ap->key_str.E.buf, "010001");
                    // convert_str_to_key(&ap->key_str, &ap->key, 0);
                    CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "RECEIVER KEY1: %s", ap->key_str.N.buf);
                    key++;
                } else if(key == 1) {       // Receiver 1/2 key (key 256 byte)
                    sprintf(ap->key_str.N.buf, "%s%s", ap->key_str.N.buf, ins_recei.mes.r.message.r.message);
                    memcpy(&ap->key_str.N.buf[128], ins_recei.mes.r.message.r.message, 128);
                    CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "RECEIVER KEY: %s", ap->key_str.N.buf);
                    convert_str_to_key(&ap->key_str, &ap->key, 0);
                    
                    ins_send = {0};
                    ins_send.task_id = SEND_HANDLE_LORA;
                    ins_send.type = LORA_SEND_SERVICE;

                    memcpy(header->r.dist, ins_recei.mes.r.header.r.addr, 6);

                    header->r.type = TYPE_CONNECTED;

                    sys.ap.used = 1;
                    memcpy(sys.ap.mac, ins_recei.mes.r.header.r.addr, 6);

                    xQueueSend(lora_service->queue, &ins_send, TIME_DELAY_QUEUE);
                    CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "SEND_HANDLE_CONNECTED");
                    key = 0;
                }
                
                

                ins_recei = {0};
                break;

            case SEND_HANDLE_CONNECT_ERROR:     // send command connect error if error
                ins_send = {0};
                ins_send.task_id = SEND_HANDLE_LORA;
                ins_send.type = LORA_SEND_SERVICE;

                memcpy(header->r.addr, sys.mac, 6);
                memcpy(header->r.dist, ins_recei.mes.r.header.r.addr, 6);
                header->r.type = TYPE_CONNECT_ERROR;

                xQueueSend(lora_service->queue, &ins_send, TIME_DELAY_QUEUE);
                CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "SEND_HANDLE_CONNECT_ERROR");
                
                ins_recei = {0};
                break;

            case SEND_DATA:         // send data if connected
                ins_send = {0};
                ins_send.task_id = SEND_HANDLE_LORA;
                ins_send.type = LORA_SEND_SERVICE;

                memcpy(header->r.dist, sys.ap.mac, 6);
                header->r.type = TYPE_DATA;

                memcpy(content->r.message, ins_recei.mes.r.message.r.message, sizeof(content->r.message));
                if(sys.ap.used) {
                    xQueueSend(lora_service->queue, &ins_send, TIME_DELAY_QUEUE);
                    CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "SEND_DATA");
                } else {
                    CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "SEND_DATA: fail no ap!");
                }

                ins_recei = {0};

            default:
                break;
            }
        }
    }
}

void manager_handle_lora(void *pv) {        // Manage handle
    service_t *service = get_service(MANAGER_HANDLE_LORA);
    service_t *service_dist = get_service(LORA_SERVICE);
    lora_service_instruction_t ins_send;
    lora_service_instruction_t ins_recei;
    send_service_instruction_t send_service_ins;
    header_message_lora_t *header = &ins_send.mes.r.header;
    content_message_lora_t *content = &ins_send.mes.r.message;
    system_reg_t *reg;
    lora_info_t *sta1;
    

    while (true)
    {
        if(xQueueReceive(service->queue, &ins_recei, TIME_OUT_LORA) == pdPASS) {
            switch (ins_recei.mes.r.header.r.type)
            {
            case TYPE_SCAN:
                ins_recei.type = RECEIVE_HANDLE_SCAN;
                break;
            
            case TYPE_DATA_SCAN:
                ins_recei.type = RECEIVE_DATA_SCAN;
                break;

            case TYPE_REQUEST_CONNECT:
                ins_recei.type = RECEIVE_HANLDE_CONNECT;
                break;

            case TYPE_RSA_KEY_E:
            case TYPE_RSA_KEY_D:
                ins_recei.type = RECEIVE_DATA_CONNECT;
                break;

            case TYPE_CONNECTED:
                ins_recei.type = RECEIVE_HANDLE_CONNECTED;
                break;
            
            case TYPE_DATA:
                ins_recei.type = RECEIVE_DATA;
                break;

            case TYPE_CONNECT_ERROR:
                ins_recei.type = RECEIVE_CONNECT_ERROR;
                break;

            default:
                break;
            }
            
            switch (ins_recei.type)
            {
                case RECEIVE_HANDLE_SCAN:
                    reg = get_system_reg();
                    if(setting.r.sta_lora == 0 || (reg->r.wifi == 0 && reg->r.ethenet == 0))
                    {
                        CDT_DEBUG(WARNING_LOG, LORA_SERVICE_TAG, "Dont gatway!");;
                    } else {
                    
                        ins_send = {0};
                        service_dist = get_service(SEND_HANDLE_LORA);
                        if(ins_recei.mes.r.header.r.type == TYPE_SCAN) {
                            ins_send.mes = {0};

                            ins_send.task_id = MANAGER_HANDLE_LORA;
                            ins_send.type = SEND_DATA_SCAN;

                            memcpy(&ins_send.mes, &ins_recei.mes, sizeof(ins_send.mes));
                            if(create_lora_sta() != NULL && !scan && !connect) {
                                xQueueSend(service_dist->queue, &ins_send, TIME_DELAY_QUEUE);
                                CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "RECEIVE_HANDLE_SCAN");
                            }
                        }
                    }
                    ins_recei = {0};
                    break;
                
                case RECEIVE_DATA_SCAN:
                    if(ins_recei.mes.r.rssi > rssi && scan == 1) {
                        memcpy(ap->mac, ins_recei.mes.r.header.r.addr, 6);
                        CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "RECEIVE_DATA_SCAN");
                    }
                    ins_recei = {0};
                    break;

                case RECEIVE_HANLDE_CONNECT:
                    if(!scan && !connect) {
                        connect = 1;

                        sta1 = search_lora_sta(ins_recei.mes.r.header.r.addr);
                        if(sta1 != NULL) {
                            sta1->used = 0;
                        }

                        ins_send = {0};
                        service_dist = get_service(SEND_HANDLE_LORA);
                        if(ins_recei.mes.r.header.r.type == TYPE_REQUEST_CONNECT) {
                            ins_send.task_id = MANAGER_HANDLE_LORA;
                            ins_send.type = SEND_DATA_CONNECT;
                            
                            memcpy(&ins_send.mes, &ins_recei.mes, sizeof(ins_send.mes));

                            xQueueSend(service_dist->queue, &ins_send, TIME_DELAY_QUEUE);
                            CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "RECEIVE_HANDLE_CONNECT");
                            ins_recei = {0};
                        }
                    }
                    break;

                case RECEIVE_DATA_CONNECT:
                    if(!scan && (connect || key == 1)) {
                        
                        ins_send = {0};
                        service_dist = get_service(SEND_HANDLE_LORA);
                        if(ins_recei.mes.r.header.r.type == TYPE_RSA_KEY_E)  {
                            ins_send.task_id = MANAGER_HANDLE_LORA;
                            ins_send.type = SEND_HANDLE_CONNECTED;
                            memcpy(&ins_send.mes, &ins_recei.mes, sizeof(ins_send.mes));
                            xQueueSend(service_dist->queue, &ins_send, TIME_DELAY_QUEUE);
                            connect = 0;
                        }
                    }
                    ins_recei = {0};
                    break;

                case RECEIVE_HANDLE_CONNECTED:
                    ins_send = {0};

                    if(ins_recei.mes.r.header.r.type == TYPE_CONNECTED) {
                        sta->used = 1;
                        sta->time = xTaskGetTickCount()/configTICK_RATE_HZ;
                        connect = 0;
                        CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "Connected");
                    }
                break;
                
                case RECEIVE_DATA:
                    
                    CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "RECEIVE_DATA: %s", ins_recei.mes.r.message.r.message);
                    
                    if(uxQueueSpacesAvailable(service_dist->queue) <= 0) {
                        xQueueReceive(service_dist->queue, &send_service_ins ,TIME_DELAY_QUEUE);
                    }
                    send_service_ins = {0};

                    send_service_ins.task_id = MANAGER_HANDLE_LORA;
                    strcpy((char*)send_service_ins.data.buf, (char*)ins_recei.mes.r.message.r.message);
                    service_dist = get_service(SEND_DATA_SERVICE);

                    xQueueSend(service_dist->queue, &send_service_ins, TIME_DELAY_QUEUE);
                    break;

                case RECEIVE_CONNECT_ERROR:
                    ins_send = {0};
                    sys.ap.used = 0;
                    service_dist = get_service(SEND_HANDLE_LORA);
                    ins_send.type = SEND_HANDLE_SCAN;
                    xQueueSend(service_dist->queue, &ins_send, TIME_DELAY_QUEUE);
                    CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "RECEIVE ERROR CONNECT");

                    break;
                default:
                    break;
            }
        } else if(scan == 1) {
            ins_send = {0};
            service_dist = get_service(SEND_HANDLE_LORA);
            ins_send.task_id = MANAGER_HANDLE_LORA;
            ins_send.type = SEND_HANLDE_CONNECT;

            if(!connect && !sys.ap.used && check_mac(ap->mac)) {
                xQueueSend(service_dist->queue, &ins_send, TIME_DELAY_QUEUE);
            }
            scan = 0;
        } else {
            scan = 0;
            connect = 0;
            key = 0;
            sta = NULL;
            CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "Time out lora");
        }
    }
    
}
void lora_service(void *pv) {       // mã hóa và giải mã và thêm các header cho bản tin
    lora_service_instruction_t ins;
    service_t *lora_service = get_service(LORA_SERVICE);
    service_t *service;
    header_message_lora_t *h = &ins.mes.r.header;
    content_message_lora_t *c = &ins.mes.r.message;
    lora_info_t *sta = NULL;
    message_t in = {0}, out = {0};
    uint8_t hash[32];
    uint32_t *vhash;
    uint16_t crc;

    while (true) {
        if(xQueueReceive(lora_service->queue, &ins, portMAX_DELAY) == pdPASS) {
            switch (ins.type)
            {
            case LORA_SEND_SERVICE:     // gửi
                
                memcpy(h->r.addr, sys.mac, 6);
                CDT_DEBUG(INFO_LOG, LORA_TAG, "--------------------------Lora Send---------------------------");
                CDT_DEBUG(INFO_LOG, LORA_TAG, "Task Type: %d", ins.type);
                CDT_DEBUG(INFO_LOG, LORA_TAG, "Type: %d", h->r.type);
                CDT_DEBUG(INFO_LOG, LORA_TAG, "MAC : %02X:%02X:%02X:%02X:%02X:%02X", 
                    h->r.addr[0], h->r.addr[1], h->r.addr[2], h->r.addr[3], h->r.addr[4], h->r.addr[5]);
                CDT_DEBUG(INFO_LOG, LORA_TAG, "MAC dist: %02X:%02X:%02X:%02X:%02X:%02X", 
                    h->r.dist[0], h->r.dist[1], h->r.dist[2], h->r.dist[3], h->r.dist[4], h->r.dist[5]);
                CDT_DEBUG(INFO_LOG, LORA_TAG, "Rssi: %d", ins.mes.r.rssi);
                CDT_DEBUG(INFO_LOG, LORA_TAG, "Message: %s", c->r.message);
                CDT_DEBUG(INFO_LOG, LORA_TAG, "-------------------------------------------------------------");
                
                if(h->r.type == TYPE_DATA && !sys.ap.used) {
                    CDT_DEBUG(ERROR_LOG, LORA_SERVICE_TAG, "Error send data type: %d", h->r.type);
                    goto break_send;
                }
                if(h->r.type == TYPE_DATA && sys.ap.used) {

                    in = {0};
                    out = {0};
                    memcpy(&in.buff, &c->r.message, sizeof(c->r.message));
                    in.size = strlen((char*)in.buff);
                    CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "Content: %s len: %d", in.buff, in.size);
                    if(!encrypt_rsa(&sys.ap.rsa, &sys.ap.key, &in, &out)) {
                        CDT_DEBUG(ERROR_LOG, LORA_TAG, "Encrypt fail!");
                        goto break_send;
                    }
                    memcpy(&c->r.message, &out.buff, sizeof(c->r.message));
                    h->r.length = out.size;
                    h->r.OEM_hash = OEM_hash_key_h;

                    memset(hash, 0, sizeof(hash));
                    sha256(h->buf, sizeof(h->buf) - 4, hash);
                    vhash = (uint32_t*)hash;
                    h->r.hash = vhash[0] ^ vhash[1] ^ vhash[2] ^ vhash[3];
                    CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "Header hash: %08X", h->r.hash);

                    memset(hash, 0, sizeof(hash));
                    sha256(c->r.message, sizeof(c->r.message), hash);
                    memcpy(c->r.hash, hash, sizeof(hash));

                    c->r.crc = CRC16(c->r.message, h->r.length);

                    
                    CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "Encrypt: %s", c->r.message);
                    CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "Content hash: %02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X",
                         c->r.hash[0], c->r.hash[1], c->r.hash[2], c->r.hash[3], c->r.hash[4], c->r.hash[5], c->r.hash[6], c->r.hash[7], c->r.hash[8], c->r.hash[9], c->r.hash[10], c->r.hash[11], c->r.hash[12], c->r.hash[13], c->r.hash[14], c->r.hash[15],
                         c->r.hash[16], c->r.hash[17], c->r.hash[18], c->r.hash[19], c->r.hash[20], c->r.hash[21], c->r.hash[22], c->r.hash[23], c->r.hash[24], c->r.hash[25], c->r.hash[26], c->r.hash[27], c->r.hash[28], c->r.hash[29], c->r.hash[30], c->r.hash[31]);
                    CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "CRC: %04X", c->r.crc);
                }
                sendMassageLora(&ins.mes);
break_send:
                ins = {0};
                break;
            
            case LORA_RECEIVE_SERVICE:      // khi nhận

                service = get_service(MANAGER_HANDLE_LORA);

                if(h->r.type == TYPE_DATA) {

                    CDT_DEBUG(INFO_LOG, LORA_TAG, "--------------------------Lora Receiver---------------------------");
                    CDT_DEBUG(INFO_LOG, LORA_TAG, "Task Type: %d", ins.type);
                    CDT_DEBUG(INFO_LOG, LORA_TAG, "Type: %d", h->r.type);
                    CDT_DEBUG(INFO_LOG, LORA_TAG, "MAC : %02X:%02X:%02X:%02X:%02X:%02X", 
                        h->r.addr[0], h->r.addr[1], h->r.addr[2], h->r.addr[3], h->r.addr[4], h->r.addr[5]);
                    CDT_DEBUG(INFO_LOG, LORA_TAG, "MAC dist: %02X:%02X:%02X:%02X:%02X:%02X", 
                        h->r.dist[0], h->r.dist[1], h->r.dist[2], h->r.dist[3], h->r.dist[4], h->r.dist[5]);
                    CDT_DEBUG(INFO_LOG, LORA_TAG, "Rssi: %d", ins.mes.r.rssi);
                    CDT_DEBUG(INFO_LOG, LORA_TAG, "Message: %s", c->r.message);
                    CDT_DEBUG(INFO_LOG, LORA_TAG, "-------------------------------------------------------------");

                    sta = search_lora_sta(h->r.addr);
                    if(sta == NULL || !cmp_mac(sys.mac, h->r.dist)) {
                        CDT_DEBUG(ERROR_LOG, LORA_SERVICE_TAG, "Error receive data type: %d", h->r.type);
                        ins.mes.r.header.r.type = TYPE_CONNECT_ERROR;
                        ins.type = RECEIVE_CONNECT_ERROR;
                        if(service) {
                            xQueueSend(service->queue, &ins, TIME_DELAY_QUEUE);
                        }
                        goto break_receiver;
                    }

                    memset(hash, 0, sizeof(hash));
                    sha256(h->buf, sizeof(h->buf)-4, hash);
                    vhash = (uint32_t*)hash;
                    CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "Header hash: %08X", vhash[0]^vhash[1]^vhash[2]^vhash[3]);
                    if(h->r.hash != (vhash[0]^vhash[1]^vhash[2]^vhash[3])) {
                        CDT_DEBUG(ERROR_LOG, LORA_SERVICE_TAG, "Check hash header fail!");
                    }

                    crc = CRC16(c->r.message, h->r.length);
                    CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "CRC: %04X", crc);
                    if(crc != c->r.crc) {
                        CDT_DEBUG(ERROR_LOG, LORA_SERVICE_TAG, "Check CRC fail!");
                    }

                    memset(hash, 0, sizeof(hash));
                    sha256(c->r.message, sizeof(c->r.message), hash);
                    CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "Content hash: %02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X",
                         hash[0], hash[1], hash[2], hash[3], hash[4], hash[5], hash[6], hash[7], hash[8], hash[9], hash[10], hash[11], hash[12], hash[13], hash[14], hash[15],
                         hash[16], hash[17], hash[18], hash[19], hash[20], hash[21], hash[22], hash[23], hash[24], hash[25], hash[26], hash[27], hash[28], hash[29], hash[30], hash[31]);
                    if(memcmp(hash, c->r.hash, sizeof(hash)) != 0) {
                        CDT_DEBUG(ERROR_LOG, LORA_SERVICE_TAG, "Check content hash fail!");
                    }

                    if(h->r.type == TYPE_DATA) {
                        
                        in = {0};
                        out = {0};
                        memcpy(&in.buff, &c->r.message, sizeof(c->r.message));
                        in.size = strlen((char*)in.buff);
                        CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "Content: %s len: %d", in.buff, in.size); 
                        decrypt_rsa(&sta->rsa, &sta->key, &in, &out);
                        if(!memcpy(&c->r.message, &out.buff, sizeof(c->r.message))) {
                            CDT_DEBUG(ERROR_LOG, LORA_TAG, "Decrypt fail!");
                            goto break_receiver;
                        }
                        h->r.length = out.size;

                        
                        CDT_DEBUG(INFO_LOG, LORA_SERVICE_TAG, "Decrypt: %s", c->r.message);
                    }
                }
                
                if(service) {
                    xQueueSend(service->queue, &ins, TIME_DELAY_QUEUE);
                }
break_receiver:
                ins = {0};
                break;

            default:
                    CDT_DEBUG(ERROR_LOG, LORA_SERVICE_TAG, "Error type: %d", ins.type);
                break;
            }
        }
    }   
}

