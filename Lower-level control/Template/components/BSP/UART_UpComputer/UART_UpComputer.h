#ifndef __UART_UPCOMPUTER_H__
#define __UART_UPCOMPUTER_H__

#include <stdint.h>

void USART1_Config(void);
void USART1_Begin(void);
void USART1_End(void);
void USART1_SendByte(uint8_t Data);
void USART1_SendString(char* string);
void UpComputerSerialPort_Printf(char* format,...);
void USART1_SendLine(void);
void USART1_SendUnsignedDECNumber(uint32_t DecNumber);
void USART1_SendDECNumber(int32_t DecNumber);
void USART1_SendFloat(double number, uint8_t digits);
void USART1_Test(void);

int32_t USART1_ReadByte(uint8_t* Data);

#endif /*__UART_UPCOMPUTER_H__*/
