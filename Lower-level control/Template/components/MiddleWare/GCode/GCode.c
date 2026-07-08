#include "GCode.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/********************************************G代码解析器初始化函数********************************************/

/**
  * @brief     上位机串口初始化函数
  * @param     RingBufferStructure 上位机串口接收缓冲区结构体
  * @retval    无
  */
static void GCodeResolver_UpComputerSerialPortInit(RingBufferTypedef* RingBufferStructure)
{
    USART1_Config();                        // 串口初始化
    RingBuffer_Init(RingBufferStructure);   // 上位机串口接收缓冲区初始化
}

/**
  * @brief     将ESP32-P4串口收到的数据转存到环形缓冲区中
  * @param     RingBufferStructure 上位机串口接收缓冲区结构体
  * @retval    无
  */
static void GCodeResolver_StoreRxData(RingBufferTypedef* RingBufferStructure)
{
    uint8_t ch = 0;

    while(USART1_ReadByte(&ch) > 0)
    {
        RingBuffer_StoreChar(RingBufferStructure,ch);
    }
}

/**
  * @brief     G代码解析器结构体初始化
  * @param     GCodeBufferStructure G代码解析器结构体
  * @retval    无
  */
void GCodeResolver_Init(GCodeBufferTypedef* GCodeBufferStructure)
{
    uint8_t i = 0;
    uint8_t j = 0;

    GCodeResolver_UpComputerSerialPortInit(&GCodeBufferStructure->UpComputerRxBuffer);//上位机串口和接收缓冲区初始化

    for(i = 0;i < COMMAND_SIZE;i++)//命令初始化
    {
        for(j = 0;j < CONTENT_SIZE;j++)//内容初始化
        {
            GCodeBufferStructure->Buffer[i][j] = 0;
        }
    }
    GCodeBufferStructure->BufferCommandCount = 0;//命令个数
    GCodeBufferStructure->BufferCommandReadIndex = 0;//读索引
    GCodeBufferStructure->BufferCommandWriteIndex = 0;//写索引

    GCodeBufferStructure->ContentCount = 0;          // 当前命令长度
    GCodeBufferStructure->ContentMode = GCODE;       // 当前解析模式
    GCodeBufferStructure->ContentStrchrPointer = NULL;

    GCodeBufferStructure->LastNNumber = 0;   // 上一次N行号
    GCodeBufferStructure->NNumber = 0;       // 当前N行号
}

/********************************************G代码解析器外部调用函数********************************************/

/**
  * @brief     上位机串口使能函数
  * @param     无
  * @retval    无
  */
void GCodeResolver_UpComputerSerialPortBegin(void)
{
    USART1_Begin();
}

/**
  * @brief     上位机串口停止函数
  * @param     GCodeBufferStructure G代码解析器结构体
  * @retval    无
  */
void GCodeResolver_UpComputerSerialPortEnd(GCodeBufferTypedef* GCodeBufferStructure)
{
    USART1_End();
    RingBuffer_FlushBuffer(&GCodeBufferStructure->UpComputerRxBuffer);
}

/**
  * @brief     清空G代码缓冲区和串口缓冲区
  * @param     GCodeBufferStructure G代码解析器结构体
  * @retval    无
  */
void GCodeResolver_ClearBuffer(GCodeBufferTypedef* GCodeBufferStructure)
{
    uint8_t i = 0;
    uint8_t j = 0;

    RingBuffer_FlushBuffer(&GCodeBufferStructure->UpComputerRxBuffer);
    for(i = 0;i < COMMAND_SIZE;i++)
    {
        for(j = 0;j < CONTENT_SIZE;j++)
        {
            GCodeBufferStructure->Buffer[i][j] = 0;
        }
    }
    GCodeBufferStructure->BufferCommandCount = 0;
    GCodeBufferStructure->BufferCommandReadIndex = 0;
    GCodeBufferStructure->BufferCommandWriteIndex = 0;
    GCodeBufferStructure->ContentCount = 0;
    GCodeBufferStructure->ContentMode = GCODE;
    GCodeBufferStructure->ContentStrchrPointer = NULL;
}

/********************************************寻址函数********************************************/

/**
  * @brief     判断G代码缓冲区中是否存在某个字符，并将其地址存储到ContentStrchrPointer
  * @param     GCodeBufferStructure G代码解析器结构体
  * @param     Index 读取命令索引
  * @param     ch 目标字符
  * @retval    true 找到
  * @retval    false 未找到
  */
bool GCodeResolver_SeenGCode(GCodeBufferTypedef* GCodeBufferStructure,uint16_t Index,char ch)
{
    if(Index == ReadIndex)
    {
        GCodeBufferStructure->ContentStrchrPointer = strchr((const char*)GCodeBufferStructure->Buffer[GCodeBufferStructure->BufferCommandReadIndex],ch);
    }
    else
    {
        GCodeBufferStructure->ContentStrchrPointer = strchr((const char*)GCodeBufferStructure->Buffer[GCodeBufferStructure->BufferCommandWriteIndex],ch);
    }

    if(GCodeBufferStructure->ContentStrchrPointer != NULL)
    {
        return true;
    }
    return false;
}

/**
  * @brief     获取指定字符后面的浮点数参数
  * @param     GCodeBufferStructure G代码解析器结构体
  * @retval    浮点数参数
  */
double GCodeResolver_GetDoubleValue(GCodeBufferTypedef* GCodeBufferStructure)
{
    return strtod(GCodeBufferStructure->ContentStrchrPointer + 1,NULL);
}

/**
  * @brief     获取指定字符后面的整型参数
  * @param     GCodeBufferStructure G代码解析器结构体
  * @retval    整型参数
  */
uint32_t GCodeResolver_GetLongValue(GCodeBufferTypedef* GCodeBufferStructure)
{
    return strtol(GCodeBufferStructure->ContentStrchrPointer + 1,NULL,10);
}

/********************************************G代码接收与初步解析********************************************/

/**
  * @brief     清空当前串口数据，并请求上位机重发当前行
  * @param     GCodeBufferStructure G代码解析器结构体
  * @retval    无
  */
static void GCodeResolver_FlushSerialRequestResend(GCodeBufferTypedef* GCodeBufferStructure)
{
    RingBuffer_FlushBuffer(&GCodeBufferStructure->UpComputerRxBuffer);

    UpComputerSerialPort_Printf("Resend:N:%d\r\n",GCodeBufferStructure->LastNNumber + 1);
    UpComputerSerialPort_Printf("ok\r\n");
}

/**
  * @brief     读取GCode，并按原工程格式写入G代码缓冲区
  * @param     GCodeBufferStructure G代码解析器结构体
  * @retval    无
  */
void GCodeResolver_GetCommand(GCodeBufferTypedef* GCodeBufferStructure)
{
    uint8_t UpComputerSerialCh = 0;  // 从上位机串口缓冲区中读取的数据

    uint8_t CheckCount = 0;          // 校验计数器
    uint16_t TempCheckSum = 0;       // 临时校验和
    uint16_t CheckSum = 0;           // 校验和

    GCodeResolver_StoreRxData(&GCodeBufferStructure->UpComputerRxBuffer);

    while(GCodeBufferStructure->UpComputerRxBuffer.AvailableNumber > 0 && GCodeBufferStructure->BufferCommandCount < (COMMAND_SIZE - 1))
    {
        UpComputerSerialCh = RingBuffer_ReadChar(&GCodeBufferStructure->UpComputerRxBuffer);

        if(UpComputerSerialCh == '\r' || UpComputerSerialCh == '\n'
            || (UpComputerSerialCh == ':' && GCodeBufferStructure->ContentMode == GCODE)
            || GCodeBufferStructure->ContentCount >= (CONTENT_SIZE - 1))
        {
            if(!GCodeBufferStructure->ContentCount)//空行直接丢弃，避免占用一条GCode缓冲
            {
                GCodeBufferStructure->ContentMode = GCODE;
                GCodeBufferStructure->ContentCount = 0;
                return;
            }

            GCodeBufferStructure->Buffer[GCodeBufferStructure->BufferCommandWriteIndex][GCodeBufferStructure->ContentCount] = 0;

            if(GCodeBufferStructure->ContentCount != 0)
            {
                GCodeBufferStructure->ContentMode = GCODE;

                /*******************************************GCode校验*******************************************/

                if(GCodeResolver_SeenGCode(GCodeBufferStructure,WriteIndex,'N') == true)
                {
                    GCodeBufferStructure->NNumber = GCodeResolver_GetLongValue(GCodeBufferStructure);

                    if((GCodeBufferStructure->NNumber != GCodeBufferStructure->LastNNumber + 1)
                        && (strstr((const char*)GCodeBufferStructure->Buffer[GCodeBufferStructure->BufferCommandWriteIndex],"M110") == NULL))
                    {
                        UpComputerSerialPort_Printf("Error:N\r\n");
                        GCodeResolver_FlushSerialRequestResend(GCodeBufferStructure);

                        GCodeBufferStructure->ContentCount = 0;
                        return;
                    }

                    if(GCodeResolver_SeenGCode(GCodeBufferStructure,WriteIndex,'*') == true)
                    {
                        CheckSum = 0;
                        CheckCount = 0;

                        while(GCodeBufferStructure->Buffer[GCodeBufferStructure->BufferCommandWriteIndex][CheckCount] != '*')
                        {
                            CheckSum = CheckSum ^ GCodeBufferStructure->Buffer[GCodeBufferStructure->BufferCommandWriteIndex][CheckCount];
                            CheckCount++;
                        }

                        TempCheckSum = CheckSum;
                        CheckSum = 0;
                        CheckCount = 0;

                        if((uint16_t)GCodeResolver_GetLongValue(GCodeBufferStructure) != TempCheckSum)
                        {
                            UpComputerSerialPort_Printf("Error:*\r\n");
                            GCodeResolver_FlushSerialRequestResend(GCodeBufferStructure);

                            GCodeBufferStructure->ContentCount = 0;
                            return;
                        }
                    }
                    else
                    {
                        UpComputerSerialPort_Printf("Error:NYes *No\r\n");
                        GCodeResolver_FlushSerialRequestResend(GCodeBufferStructure);

                        GCodeBufferStructure->ContentCount = 0;
                        return;
                    }
                    GCodeBufferStructure->LastNNumber = GCodeBufferStructure->NNumber;
                }
                else
                {
                    if(GCodeResolver_SeenGCode(GCodeBufferStructure,WriteIndex,'*') == true)
                    {
                        UpComputerSerialPort_Printf("Error:NNo *Yes\r\n");
                        GCodeResolver_FlushSerialRequestResend(GCodeBufferStructure);
                        GCodeBufferStructure->ContentCount = 0;
                        return;
                    }
                }

                /**********************************************************************************************/

                if(GCodeResolver_SeenGCode(GCodeBufferStructure,WriteIndex,'G') == true)
                {
                    switch((uint16_t)GCodeResolver_GetLongValue(GCodeBufferStructure))
                    {
                        case 0:
                        case 1:
                        case 2:
                        case 3:
                        {
                            if(System.XYZ.Stop == false)
                            {
                                UpComputerSerialPort_Printf("ok\r\n");
                            }
                            else
                            {
                                UpComputerSerialPort_Printf("Error:Stop\r\n");
                            }
                            break;
                        }

                        case 1001:
                        {
                            if(GCodeResolver_SeenGCode(GCodeBufferStructure,WriteIndex,'U') == true)
                            {
                                switch((uint16_t)GCodeResolver_GetLongValue(GCodeBufferStructure))
                                {
                                    case HANDSHAKE:
                                    {
                                        if(GCodeResolver_SeenGCode(GCodeBufferStructure,WriteIndex,'H') == true)
                                        {
                                            if((uint16_t)GCodeResolver_GetLongValue(GCodeBufferStructure) == 0)
                                            {
                                                UpComputerSerialPort_Printf("G1001 L0 H0\r\n");
                                            }
                                        }
                                        break;
                                    }
                                    case MOVEMENT:
                                    {
                                        break;
                                    }
                                    default:
                                        break;
                                }
                            }
                            break;
                        }
                        case 1002:
                        {
                            if(System.XYZ.Stop == false)
                            {
                                UpComputerSerialPort_Printf("ok\r\n");
                            }
                            else
                            {
                                UpComputerSerialPort_Printf("Error:Stop\r\n");
                            }
                            break;
                        }
                        default:
                            break;
                    }
                }
                GCode_Test(GCodeBufferStructure);

                GCodeBufferStructure->BufferCommandWriteIndex = (GCodeBufferStructure->BufferCommandWriteIndex + 1) % COMMAND_SIZE;
                GCodeBufferStructure->BufferCommandCount++;
            }
            GCodeBufferStructure->ContentCount = 0;
        }
        else
        {
            if(UpComputerSerialCh == ';')//';'之后视为注释，不再存储
            {
                GCodeBufferStructure->ContentMode = ANNOTATION;
            }
            if(GCodeBufferStructure->ContentMode == GCODE)
            {
                GCodeBufferStructure->Buffer[GCodeBufferStructure->BufferCommandWriteIndex][GCodeBufferStructure->ContentCount++] = UpComputerSerialCh;
            }
        }
    }
}

/**************************************测试代码**************************************/
void GCode_Test(GCodeBufferTypedef* GCodeBufferStructure)
{
    uint32_t i = 0;

    for(i = 0;i < GCodeBufferStructure->ContentCount;i++)
    {
        printf("%c",GCodeBufferStructure->Buffer[GCodeBufferStructure->BufferCommandWriteIndex][i]);
    }
    printf("\r\n");
}
