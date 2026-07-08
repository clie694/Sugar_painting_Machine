#ifndef __GCODE_H__
#define __GCODE_H__

#include "Systemparameter.h"
#include "UART_UpComputer.h"
#include "RingBuffer.h"
#include "Language.h"
#include "Configuration.h"

#include <stdbool.h>

/*enum*/
typedef enum
{
    ANNOTATION = 0,     // 注释
    GCODE               // G代码
}GCodeResolver_ContentMode; // G代码内容格式

typedef enum
{
    ReadIndex = 0,
    WriteIndex
}GCodeResolver_Index;   // G代码命令索引

/*struct*/
typedef struct GCODEBUFFER_T
{
    /*上位机接收缓冲区*/
    RingBufferTypedef UpComputerRxBuffer;       // 上位机接收数据缓冲区

    /*G代码缓冲区*/
    uint8_t Buffer[COMMAND_SIZE][CONTENT_SIZE]; // G代码缓冲区[命令个数][内容个数]
    uint8_t BufferCommandCount;                 // G代码缓冲区命令个数
    uint8_t BufferCommandWriteIndex;            // G代码缓冲区命令写索引
    uint8_t BufferCommandReadIndex;             // G代码缓冲区命令读索引

    /*内容参数*/
    GCodeResolver_ContentMode ContentMode;      // 数据模式：注释或代码
    uint16_t ContentCount;                      // 命令长度
    char* ContentStrchrPointer;                 // 命令字符索引，用于寻找G/M/X/Y/Z/I/J等参数

    /*N校验参数*/
    uint32_t NNumber;                           // 命令中N的行数
    uint32_t LastNNumber;                       // 命令中N的上一个行数
}GCodeBufferTypedef;

/*初始化函数*/
void GCodeResolver_Init(GCodeBufferTypedef* GCodeBufferStructure);
/*功能函数*/
void GCodeResolver_UpComputerSerialPortBegin(void);
void GCodeResolver_UpComputerSerialPortEnd(GCodeBufferTypedef* GCodeBufferStructure);
void GCodeResolver_ClearBuffer(GCodeBufferTypedef* GCodeBufferStructure);
/*寻址*/
bool GCodeResolver_SeenGCode(GCodeBufferTypedef* GCodeBufferStructure,uint16_t Index,char ch);
double GCodeResolver_GetDoubleValue(GCodeBufferTypedef* GCodeBufferStructure);
uint32_t GCodeResolver_GetLongValue(GCodeBufferTypedef* GCodeBufferStructure);
/*G代码解析器初步解析主体*/
void GCodeResolver_GetCommand(GCodeBufferTypedef* GCodeBufferStruct);
/*测试代码*/
void GCode_Test(GCodeBufferTypedef* GCodeBufferStructure);

#endif /*__GCODE_H__*/
