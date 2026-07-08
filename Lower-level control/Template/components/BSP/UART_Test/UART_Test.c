#include "UART_Test.h"

#include "Configuration.h"

#include "driver/uart.h"

#include <stdio.h>
#include <stdarg.h>

static const uart_port_t BSP_TestUARTPort = UART_NUM_2;

/**
  * @brief     测试串口初始化，调试时使用
  * @param     无
  * @retval    无
  */
void USART2_Config(void)
{
    uart_config_t UARTConfig = {
        .baud_rate = USART2_BAUDRATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    uart_driver_install(BSP_TestUARTPort,512,0,0,NULL,0);
    uart_param_config(BSP_TestUARTPort,&UARTConfig);
    uart_set_pin(BSP_TestUARTPort,TEST_TX_GPIO,TEST_RX_GPIO,UART_PIN_NO_CHANGE,UART_PIN_NO_CHANGE);
}

/**
  * @brief     测试串口发送一个字节
  * @param     Data 字节数据
  * @retval    无
  */
void USART2_SendByte(uint8_t Data)
{
    uart_write_bytes(BSP_TestUARTPort,&Data,1);
}

/**
  * @brief     测试串口printf
  * @param     format 格式化字符串
  * @retval    无
  */
void USART2_Printf(char* format,...)
{
    char Buffer[256];
    va_list Args;
    int Length = 0;

    va_start(Args,format);
    Length = vsnprintf(Buffer,sizeof(Buffer),format,Args);
    va_end(Args);

    if(Length > 0)
    {
        uart_write_bytes(BSP_TestUARTPort,Buffer,Length);
    }
}
