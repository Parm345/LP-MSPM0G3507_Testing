#include "light_sensor.h"

#define DEVICE_ADDR (0x44)
#define RX_PACKET_SIZE (2) 

static I2C_Regs *lightSensor;

volatile static enum I2cControllerStatus {
    I2C_STATUS_IDLE = 0,
    I2C_STATUS_TX_STARTED,
    I2C_STATUS_TX_INPROGRESS,
    I2C_STATUS_TX_COMPLETE,
    I2C_STATUS_RX_STARTED,
    I2C_STATUS_RX_INPROGRESS,
    I2C_STATUS_RX_COMPLETE,
    I2C_STATUS_ERROR,
} controllerStatus;
    
// len is the number of bytes in the msg sent/recv
// count is the number of bytes placed in the FIFO
volatile uint32_t txLen, txCount; // count is
volatile uint32_t rxLen, rxCount;

uint8_t *txDataBuffer;
uint8_t configData[3] = {0x01, 0xCE, 0x10}; // config reg, auto scale + 800ms sample time + continous conversion, latch field
uint8_t dataReg[1] = {0x00};

volatile uint8_t rxPacket[2];
volatile uint8_t exponent;
volatile uint8_t fractionalResult;

void initLightSensor(I2C_Regs *_lightSensor){
    controllerStatus = I2C_STATUS_IDLE;

    lightSensor = _lightSensor;

    // transmit config data
    txDataBuffer = configData;
    txLen = 3;
    txCount = DL_I2C_fillControllerTXFIFO(lightSensor, txDataBuffer, 3); // fill FIFO
    controllerStatus = I2C_STATUS_TX_STARTED; 
    if(txCount < txLen) DL_I2C_enableInterrupt(lightSensor, DL_I2C_INTERRUPT_CONTROLLER_TXFIFO_TRIGGER);
    else DL_I2C_disableInterrupt(lightSensor, DL_I2C_INTERRUPT_CONTROLLER_TXFIFO_TRIGGER);

    DL_I2C_startControllerTransfer(lightSensor, DEVICE_ADDR, DL_I2C_CONTROLLER_DIRECTION_TX, txLen); // transmit config data
    while((controllerStatus != I2C_STATUS_TX_COMPLETE) && (controllerStatus != I2C_STATUS_ERROR)); // wait for transmit to compleete

    // while(DL_I2C_getControllerStatus(lightSensor) & DL_I2C_CONTROLLER_STATUS_BUSY);
    delay_cycles(10000);

    // transmit partial write to enable read mode
    txDataBuffer = dataReg;
    txLen = 1;
    txCount = DL_I2C_fillControllerTXFIFO(lightSensor, txDataBuffer, txLen);
    controllerStatus = I2C_STATUS_TX_STARTED; 
    if(txCount < txLen) DL_I2C_enableInterrupt(lightSensor, DL_I2C_INTERRUPT_CONTROLLER_TXFIFO_TRIGGER);
    else DL_I2C_disableInterrupt(lightSensor, DL_I2C_INTERRUPT_CONTROLLER_TXFIFO_TRIGGER);

    DL_I2C_startControllerTransfer(lightSensor, DEVICE_ADDR, DL_I2C_CONTROLLER_DIRECTION_TX, txLen); // transmit config data
    while((controllerStatus != I2C_STATUS_TX_COMPLETE) && (controllerStatus != I2C_STATUS_ERROR)); // wait for transmit to compleete
}

double_t getLuxValue(){
    rxLen = RX_PACKET_SIZE;
    rxCount = 0;
    controllerStatus = I2C_STATUS_RX_STARTED;
    DL_I2C_startControllerTransfer(lightSensor, DEVICE_ADDR, DL_I2C_CONTROLLER_DIRECTION_RX, rxLen);
    while (controllerStatus != I2C_STATUS_RX_COMPLETE); 

    exponent = rxPacket[0] >> 4;
    fractionalResult = rxPacket[1] | ((rxPacket[0] & 0x0F) << 8);
    uint16_t lsb_size = 1 << exponent; 
    return 0.01 * lsb_size * fractionalResult;
}

void handleI2CInterrupt(){
    switch (DL_I2C_getPendingInterrupt(lightSensor)) {
        case DL_I2C_IIDX_CONTROLLER_RX_DONE:
            controllerStatus = I2C_STATUS_RX_COMPLETE;
            break;
        case DL_I2C_IIDX_CONTROLLER_TX_DONE:
            controllerStatus = I2C_STATUS_TX_COMPLETE;
            break;
        case DL_I2C_IIDX_CONTROLLER_RXFIFO_TRIGGER:
            controllerStatus = I2C_STATUS_RX_INPROGRESS;
            /* Receive all bytes from target */
            while (DL_I2C_isControllerRXFIFOEmpty(lightSensor) != true) {
                if (rxCount < rxLen) {
                    rxPacket[rxCount++] = DL_I2C_receiveControllerData(lightSensor);
                } else {
                    /* Ignore and remove from FIFO if the buffer is full */
                    DL_I2C_receiveControllerData(lightSensor);
                }
            }
            break;
        case DL_I2C_IIDX_CONTROLLER_TXFIFO_TRIGGER:
            controllerStatus = I2C_STATUS_TX_INPROGRESS;
            /* Fill TX FIFO with next bytes to send */
            if (txCount < txLen) {
                txCount += DL_I2C_fillControllerTXFIFO(lightSensor, &txDataBuffer[txCount], txLen - txCount);
            }
            break;
            /* Not used for this example */
        case DL_I2C_IIDX_CONTROLLER_ARBITRATION_LOST:
        case DL_I2C_IIDX_CONTROLLER_NACK:
            if ((controllerStatus == I2C_STATUS_RX_STARTED) || (controllerStatus == I2C_STATUS_TX_STARTED)) {
                /* NACK interrupt if I2C Target is disconnected */
                controllerStatus = I2C_STATUS_ERROR;
            }
        case DL_I2C_IIDX_CONTROLLER_RXFIFO_FULL:
        case DL_I2C_IIDX_CONTROLLER_TXFIFO_EMPTY:
        case DL_I2C_IIDX_CONTROLLER_START:
        case DL_I2C_IIDX_CONTROLLER_STOP:
        case DL_I2C_IIDX_CONTROLLER_EVENT1_DMA_DONE:
        case DL_I2C_IIDX_CONTROLLER_EVENT2_DMA_DONE:
        default:
            break;
    }
}