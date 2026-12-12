
#include <driver\lora.h>
#include <project_debug.h>
#include <driver/system.h>
#include <service/lora_service.h>

lora_service_instruction_t ins = {0};
bool init_lora()
{
    LORA *lora = &device.lora;
    lora->spi.begin(LORA_SCK, LORA_MISO, LORA_MOSI);
    lora->lora->setSPI(lora->spi);
    lora->lora->setPins(LORA_CS, LORA_RST, LORA_IRQ);
    
    if(lora->lora->begin(LORA_FREQUENCY)) {
        // CDT_DEBUG(ERROR_LOG, LORA_TAG, "init lora: success");
        lora->lora->onReceive(onReceive);
        lora->lora->receive();
        lora->ok = true;
        CDT_DEBUG(WARNING_LOG, LORA_TAG, "Lora init: %d", 1);
        return true;
    } else {
        // CDT_DEBUG(ERROR_LOG, LORA_TAG, "init lora: fail");
        lora->ok = false;
        CDT_DEBUG(WARNING_LOG, LORA_TAG, "Lora init: %d", 0);
        return false;
    }
}

void LoRa_rxMode()
{
    LORA *lora = &device.lora;
    // lora->lora->enableInvertIQ();                // active invert I and Q signals
    lora->lora->receive();                       // set receive mode
}
void LoRa_txMode()
{
    LORA *lora = &device.lora;
    // lora->lora->idle();                          // set standby mode
    // lora->lora->enableInvertIQ();                // active invert I and Q signals
}

bool sendMassageLora(buff_message_lora_t *mes)
{
    LORA *lora = &device.lora;
    if(!lora->lora->beginPacket()) return false;
    lora->lora->write(mes->r.header.buf, SIZE_HEADER);
    lora->lora->write(mes->r.message.buf, mes->r.header.r.length + 32 + 2);
    bool ret = lora->lora->endPacket();
    lora->lora->receive();
    return ret;
}

void onReceive(int packetSize) {
    ins = {0};
    int i = 0;
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    while(device.lora.lora->available()) {
        ins.mes.buf[i++] = (uint8_t)device.lora.lora->read();
    }
    ins.mes.r.rssi = device.lora.lora->rssi();

    service_t *lora_service = get_service(LORA_SERVICE);
    ins.type = LORA_RECEIVE_SERVICE;
    ins.task_id = LORA_SERVICE;
    
    if (uxQueueSpacesAvailable(lora_service->queue) == 0) {
        lora_service_instruction_t oldData;
        xQueueReceiveFromISR(lora_service->queue, &oldData, &xHigherPriorityTaskWoken);
    }
    xQueueSendToBackFromISR(lora_service->queue, &ins, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}