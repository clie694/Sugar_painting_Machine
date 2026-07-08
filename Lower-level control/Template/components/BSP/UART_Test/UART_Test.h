#ifndef __UART_TEST_H__
#define __UART_TEST_H__

#include <stdint.h>

#define USART2_BAUDRATE 115200

void USART2_Config(void);
void USART2_SendByte(uint8_t Data);
void USART2_Printf(char* format,...);

#endif /*__UART_TEST_H__*/
