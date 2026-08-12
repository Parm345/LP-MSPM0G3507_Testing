#include "uart_interface.h"

void uartPrint(UART_Regs *uart, char *msg){
    for (int i = 0; msg[i] != '\0'; i++) {
        DL_UART_transmitDataBlocking(uart, msg[i]);
    }
}