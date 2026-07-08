#include "UART_UpComputer.h"

#include "Configuration.h"

#include "driver/uart.h"

#include <stdio.h>
#include <stdarg.h>
#include <stdbool.h>
#include <string.h>

static const uart_port_t BSP_UpComputerUARTPort = UART_NUM_1;
static bool BSP_UpComputerUARTIsInit = false;
static bool BSP_UpComputerUARTIsEnable = false;

/**
  * @brief     上位机串口初始化
  * @param     无
  * @retval    无
  */
void USART1_Config(void)
{
    uart_config_t UARTConfig = {
        .baud_rate = UPCOMPUTER_SERIAL_PORT_BAUDRATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    if(BSP_UpComputerUARTIsInit == true)
    {
        BSP_UpComputerUARTIsEnable = true;
        return;
    }

    uart_driver_install(BSP_UpComputerUARTPort,1024,0,0,NULL,0);
    uart_param_config(BSP_UpComputerUARTPort,&UARTConfig);
    uart_set_pin(BSP_UpComputerUARTPort,UPCOMPUTER_TX_GPIO,UPCOMPUTER_RX_GPIO,UART_PIN_NO_CHANGE,UART_PIN_NO_CHANGE);

    BSP_UpComputerUARTIsInit = true;
    BSP_UpComputerUARTIsEnable = true;
}

void USART1_Begin(void)
{
    BSP_UpComputerUARTIsEnable = true;
}

void USART1_End(void)
{
    BSP_UpComputerUARTIsEnable = false;
    uart_flush_input(BSP_UpComputerUARTPort);
}

/**
  * @brief     发送一个字节到上位机串口
  * @param     Data 字节数据
  * @retval    无
  */
void USART1_SendByte(uint8_t Data)
{
    uart_write_bytes(BSP_UpComputerUARTPort,&Data,1);
}

/**
  * @brief     发送字符串到上位机串口
  * @param     string 字符串
  * @retval    无
  */
void USART1_SendString(char* string)
{
    uart_write_bytes(BSP_UpComputerUARTPort,string,strlen(string));
}

/**
  * @brief     上位机串口printf
  * @param     format 格式化字符串
  * @retval    无
  */
void UpComputerSerialPort_Printf(char* format,...)
{
    char Buffer[256];
    va_list Args;
    int Length = 0;

    va_start(Args,format);
    Length = vsnprintf(Buffer,sizeof(Buffer),format,Args);
    va_end(Args);

    if(Length > 0)
    {
        uart_write_bytes(BSP_UpComputerUARTPort,Buffer,Length);
    }
}

void USART1_SendLine(void)
{
    USART1_SendString("\r\n");
}

void USART1_SendUnsignedDECNumber(uint32_t DecNumber)
{
    UpComputerSerialPort_Printf("%lu",(unsigned long)DecNumber);
}

void USART1_SendDECNumber(int32_t DecNumber)
{
    UpComputerSerialPort_Printf("%ld",(long)DecNumber);
}

void USART1_SendFloat(double number, uint8_t digits)
{
    UpComputerSerialPort_Printf("%.*f",digits,number);
}

void USART1_Test(void)
{
    UpComputerSerialPort_Printf("USART1 Test\r\n");
}

/**
  * @brief     从上位机串口读取一个字节
  * @param     Data 接收数据地址
  * @retval    读取到的字节数
  */
int32_t USART1_ReadByte(uint8_t* Data)
{
    if(BSP_UpComputerUARTIsEnable == false)
    {
        return 0;
    }

    return uart_read_bytes(BSP_UpComputerUARTPort,Data,1,0);
}
