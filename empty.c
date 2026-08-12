/*
 * Copyright (c) 2021, Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "ti_msp_dl_config.h"
#include "stdio.h"
#include "main.h"
#include "uart_interface.h"
#include "lcd.h"
#include "light_sensor.h"


bool dataRecieved = false;
uint8_t txData = 0, rxData = 0;

char rxBuffer[32];

volatile uint16_t joyVert = 0;
volatile uint16_t joyHorz = 0;

volatile uint8_t circleX = 64;
volatile uint8_t circleY = 64;

bool joySelPressed = false;
bool s2Pressed = false;
bool moveCircleMode = false;



int main(void)
{
    SYSCFG_DL_init();

    NVIC_ClearPendingIRQ(UART0_INT_IRQn);
    NVIC_EnableIRQ(UART0_INT_IRQn);
    NVIC_EnableIRQ(JOY_VERTICAL_INST_INT_IRQN);
    NVIC_EnableIRQ(JOY_HORIZONTAL_INST_INT_IRQN);
    NVIC_EnableIRQ(BUTTON_INT_IRQN);
    NVIC_EnableIRQ(I2C_0_INST_INT_IRQN);

    dataRecieved = false;
    
    // need to start at every loop
    DL_ADC12_startConversion(JOY_HORIZONTAL_INST);
    DL_ADC12_startConversion(JOY_VERTICAL_INST);

    Initialize_LCD();
    
    // //Fill display with a given RGB value
    Fill_LCD(0x00,0x00,0x00);
  
    //Draw a cyan circle
    LCD_Circle(64, 64, 63,0x00,0xFF,0xFF);
    //Draw a green circle
    LCD_Circle(21, 64, 20,0x00,0xFF,0x00);
    //Draw a white circle
    LCD_Circle(64, 64, 20,0xFF,0xFF,0xFF);
    //Draw a red circle
    LCD_Circle(107, 64, 20,0xFF,0x00,0x00);
    //Draw a purple circle
    LCD_Circle(64, 107, 16,0xFF,0x00,0xFF);
    //Draw a orange circle
    LCD_Circle(64, 21, 14,0xFF,0xA5,0x00);

    initLightSensor(I2C_0_INST);

    while (1) {
        char msg[32];

        sprintf(msg, "JOY Pressed\r\n");
        if(joySelPressed){
            uartPrint(UART0, msg);
            joySelPressed = false;
        }
            
        sprintf(msg, "S2 Pressed\r\n");
        if(s2Pressed){
            uartPrint(UART0, msg);
            s2Pressed = false;
            moveCircleMode = true;
            Fill_LCD(0x00,0x00,0x00);
        }

        // if(moveCircleMode){
        //     LCD_Circle(circleX, circleY, 0xFF, 0xFF, 0xFF);
        // }

        if(dataRecieved){
            dataRecieved = false;

            sprintf(msg, "\r\nHORZ = %u\r\n", joyHorz);
            uartPrint(UART0, msg);

            sprintf(msg, "VERT = %u\r\n", joyVert);
            uartPrint(UART0, msg);

            sprintf(msg, "LUX = %f\r\n", getLuxValue());
            uartPrint(UART0, msg);

            switch (*rxBuffer) {
                case 'R':
                case 'r':
                    DL_GPIO_togglePins(LED_CHANNEL_PORT, LED_CHANNEL_R_PIN);
                    DL_GPIO_togglePins(BOOSTER_LED_CHANNEL_R_PORT, BOOSTER_LED_CHANNEL_R_PIN);
                    break;
                case 'B':
                case 'b':
                    DL_GPIO_togglePins(LED_CHANNEL_PORT, LED_CHANNEL_B_PIN);
                    DL_GPIO_togglePins(BOOSTER_LED_CHANNEL_B_PORT, BOOSTER_LED_CHANNEL_B_PIN);
                    break;
                case 'G':
                case 'g':
                    DL_GPIO_togglePins(LED_CHANNEL_PORT, LED_CHANNEL_G_PIN);
                    DL_GPIO_togglePins(BOOSTER_LED_CHANNEL_G_PORT, BOOSTER_LED_CHANNEL_G_PIN);
                    break;
                case 't':
                    if(!DL_TimerG_isRunning(BUZZER_PWM_INST)){
                        DL_TimerG_startCounter(BUZZER_PWM_INST);
                    }
                    else {
                        DL_TimerG_stopCounter(BUZZER_PWM_INST);
                    }
                    break;
            }

        }
        delay_cycles(10000);
    }
}

// Interrupt Handlers

void UART_0_INST_IRQHandler(void) {
    switch (DL_UART_getPendingInterrupt(UART0)) {
        case DL_UART_MAIN_IIDX_RX:
            rxData = DL_UART_receiveDataBlocking(UART0);
            *rxBuffer = rxData;
            DL_UART_transmitData(UART0, rxData);
            dataRecieved = true;
            break;
        default:
            break;
    }
}

void JOY_VERTICAL_INST_IRQHandler(void){
    switch (DL_ADC12_getPendingInterrupt(JOY_VERTICAL_INST)) {
        case DL_ADC12_IIDX_MEM0_RESULT_LOADED:
            joyVert = DL_ADC12_getMemResult(JOY_VERTICAL_INST, DL_ADC12_MEM_IDX_0);
            DL_ADC12_enableConversions(JOY_VERTICAL_INST); // need to enable each time
            DL_ADC12_startConversion(JOY_VERTICAL_INST); // need to start each time
            break;
        default:
            break;
    }

}

void JOY_HORIZONTAL_INST_IRQHandler(void){
    switch (DL_ADC12_getPendingInterrupt(JOY_HORIZONTAL_INST)) {
        case DL_ADC12_IIDX_MEM0_RESULT_LOADED:
            joyHorz = DL_ADC12_getMemResult(JOY_HORIZONTAL_INST, DL_ADC12_MEM_IDX_0);
            DL_ADC12_enableConversions(JOY_HORIZONTAL_INST);
            DL_ADC12_startConversion(JOY_HORIZONTAL_INST);
            break;
        default:
            break;
    }
}

void GROUP1_IRQHandler(void){
    switch (DL_GPIO_getPendingInterrupt(BUTTON_PORT)) {
        case BUTTON_JOY_SELECT_IIDX:
            if(DL_GPIO_readPins(BUTTON_PORT, BUTTON_JOY_SELECT_PIN)){
                joySelPressed = true;
            }
            break;
        case BUTTON_S2_IIDX:
            if(DL_GPIO_readPins(BUTTON_PORT, BUTTON_S2_PIN)){
                s2Pressed = true;
            }
            break;
        default:
            break;
    }
}

void I2C_0_INST_IRQHandler(void){
    handleI2CInterrupt();
}