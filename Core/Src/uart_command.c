//
// Created by lak19 on 2025/8/5.
//

#include "../Inc/uart_command.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "C610.h"
#include "usart.h"
#include "irrigation.h"

#define TIME_C610 1600  //C610完全到位的时间
#define TIME_IRRIGATION 1000  //单次灌溉间隙的时间

uint8_t src_complete_flag = 0;
uint8_t irrigation_complete_flag = 0;
uint8_t index_UART = 0; //用于记录是否到达B区域
uint8_t C_Queue[6] = {0}; //记录C区二维码的顺序，从上到下
extern float DT35_Data[4];

/**
 * CRC32校验函数
 * @param frame 原始数据
 * @param data_len 原始帧的data字节数
 * @return 通过返回1，不通过返回0
 * @note 关于究竟算不算帧头，需要在本函数更改
 */
int crc32_check(uint8_t *frame, size_t data_len)
{
    // 取出帧尾前的 4 字节 CRC（小端序）
    uint32_t recv_crc = ((uint32_t) frame[data_len + 1] << 0) |
                        ((uint32_t) frame[data_len + 2] << 8) |
                        ((uint32_t) frame[data_len + 3] << 16) |
                        ((uint32_t) frame[data_len + 4] << 24);

    uint32_t calc_crc = crc32(frame, data_len + 1); // 计算 CRC，包含帧头和数据部分
    // uint8_t message[32] = {0};
    // sprintf(message, "%08"PRIX32"\n", calc_crc); //回传CRC
    // HAL_UART_Transmit(&huart4, message, strlen(message), HAL_MAX_DELAY); //调试用
    if (calc_crc == recv_crc)
    {
        return 1;
    } else
    {
        return 0;
    }
}

/**
 * 解析上位机发送的消息
 * @param command 上位机发送的消息
 */
void USART_Parse_Command(uint8_t *command)
{
    if (command[0] == '+') //帧头检查
    {
        if (command[9] == '*') //帧尾检查
        {
            //HAL_UART_Transmit(&huart2, "Test_OK", 9, HAL_MAX_DELAY); //测试用
            if (crc32_check(command, 4) == 1)
            {
                //HAL_UART_Transmit(&huart2, "Test_OK", 9, HAL_MAX_DELAY);
                //对取出的cmd进行小端序重排，得到一般的uint32_t 类型数据
                //HAL_UART_Transmit(&huart4, "CRCOK\n", 6, HAL_MAX_DELAY);
                uint32_t data;
                memcpy(&data, command + 1, 4); //取出32位数据
                Task_Parse(data);
            }
        }
    }
    else if (command[0] == '-') //进行次序解析的帧头
    {

        if (command[11] == '*')
        {
            if (crc32_check(command, 6) == 1)
            {
                HAL_UART_Transmit(&huart4, "CRCOK\n", 6, HAL_MAX_DELAY);
                memcpy(&C_Queue, command + 1, 6); //取出6个数组数据
                Queue_Parse(C_Queue);
            }
        }
    }
}

void Queue_Parse(uint8_t *data)
{
    Speaker_Active(OK); //表示接收到数据，播放识别成功
    HAL_Delay(10); //保证天问模块读取到GPIO变化
    Speaker_Reset(); //天问模块复位，停止发声
    for (int i = 0; i < 6; i++)
    {
        Scr_Change_Queue(i + 1, data[i]);
    }
    HAL_Delay(100); //等待屏幕刷新完成
    HAL_UART_Transmit(&huart2, "Irrigation_Complete", 20, HAL_MAX_DELAY); //ACK
   // HAL_UART_Transmit(&huart4, "Irrigation_Complete_", 21, HAL_MAX_DELAY); //ACK
}

void Task_Parse(uint32_t data)
{
    uint8_t data_array[32] = {0}; // 用于存储解析后的数据
    for (int i = 0; i < 32; ++i)
    {
        data_array[i] = (data >> i) & 1u; // 从最低位开始存储，将32位数据拆成0和1，方便理解，虽然用位运算更快
    }
    if (data_array[0] == 0) //执行屏幕显示操作
    {
        //HAL_UART_Transmit(&huart2, data_array, sizeof(data_array), HAL_MAX_DELAY);
        /*第1和2位来判断区域类别*/
        uint8_t region = 'B'; //初始化
        if (data_array[1] == 0 && data_array[2] == 0)
        {
            region = 'A';
            //HAL_UART_Transmit(&huart2, "regionA", 9, HAL_MAX_DELAY);
        } else if (data_array[1] == 0 && data_array[2] == 1)
        {
            region = 'B';
            //HAL_UART_Transmit(&huart2, "regionB", 9, HAL_MAX_DELAY);
        } else if (data_array[1] == 1 && data_array[2] == 1)
        {
            region = 'C';
            //HAL_UART_Transmit(&huart2, "regionC", 9, HAL_MAX_DELAY);
        }
        if (region == 'A' || region == 'B')
        {
            Speaker_Active(OK); //表示接收到数据，播放识别成功
            HAL_Delay(10); //保证天问模块读取到GPIO变化
            Speaker_Reset(); //天问模块复位，停止发声
        }
        //遍历之后的12位，判断各个点位的干旱情况并且发送消息
        for (int i = 3; i < 15; i += 2)
        {
            uint8_t num = i / 2;
            DroughtLevel_e state = 0;

            if (data_array[i] == 0 && data_array[i + 1] == 0)
            {
                state = DROUGHT_LIGHT; // 轻微干旱
                Scr_Change_Num(region, num, state);
                Scr_Change_Color(region, num, state);
            } else if (data_array[i] == 0 && data_array[i + 1] == 1)
            {
                state = DROUGHT_MODERATE; // 一般干旱
                Scr_Change_Num(region, num, state);
                Scr_Change_Color(region, num, state);
            } else if (data_array[i] == 1 && data_array[i + 1] == 1)
            {
                state = DROUGHT_SEVERE; // 严重干旱
                Scr_Change_Num(region, num, state);
                Scr_Change_Color(region, num, state);
            } else if (data_array[i] == 1 && data_array[i + 1] == 0)
            {
                state = DROUGHT_NONE; // 无干旱
                Scr_Change_Num(region, num, state);
            }
        }
        HAL_Delay(100); //等待屏幕刷新完成
        HAL_UART_Transmit(&huart2, "Irrigation_Complete", 20, HAL_MAX_DELAY); //ACK
      //  HAL_UART_Transmit(&huart4, "Irrigation_Complete_\n", 22, HAL_MAX_DELAY); //ACK
    } else
    {
        //index_UART ++;
        DroughtLevel_e state = 0;
        uint8_t direction = 0; // 方向0为左，1为右
        //首先判断左右
        direction = data_array[1];

        //然后判断旱情程度
        if (data_array[2] == 0 && data_array[3] == 0)
        {
            state = DROUGHT_LIGHT;
        } else if (data_array[2] == 0 && data_array[3] == 1)
        {
            state = DROUGHT_MODERATE;
        } else if (data_array[2] == 1 && data_array[3] == 1)
        {
            state = DROUGHT_SEVERE;
        } else if (data_array[2] == 1 && data_array[3] == 0)
        {
            state = DROUGHT_NONE;
        }
        uint8_t message[16] = {0};
        if (direction == 0)
            sprintf(message, "%d left\n", (uint8_t)state);
        else
            sprintf(message, "%d right\n", (uint8_t)state);
        HAL_UART_Transmit(&huart4, message, strlen(message), HAL_MAX_DELAY);
        memset(message, 0, sizeof(message));

        Speaker_Active(state); //语音播报
        HAL_Delay(250);
        Speaker_Reset();

        int deg = (DT35_Data[direction] - 0.17) / 0.027 / 3.14 * 180; //由DT35测得的距离换算成角度，后续还要加上距离
        if (deg > 460) deg = 460; //最大转动角度限制
        if (deg < 0) deg = 0; //最小转动角
        C610_Control_UART(direction, deg);

        int t_base = deg * TIME_C610 / 460; //计算C610到位时间
        HAL_Delay(t_base); // 等待完全伸出
        if (direction == 0)
        {
            Pump_Task(PUMP_LEFT, state);
        } else
        {
            Pump_Task(PUMP_RIGHT, state);
        }
        HAL_Delay(1000); //等待最后一次灌溉完成

        C610_Control_UART(direction, 0);

        // uint8_t msg[32] = {0};
        // sprintf(msg, "Return to 0 from %d\r\n", deg);
        // HAL_UART_Transmit(&huart2, msg, strlen(msg), HAL_MAX_DELAY);
        HAL_Delay(t_base / 2); // 在收回之前发送ACK
        HAL_UART_Transmit(&huart2, "Irrigation_Complete", 20, HAL_MAX_DELAY);
       // HAL_UART_Transmit(&huart4, "Irrigation_Complete_\n", 22, HAL_MAX_DELAY);
    }
}


//规定 0 无干旱，1 轻微干旱，2 一般干旱，3 严重干旱，4 识别成功
/*

B区data
230120
从低到高
00101111 00001100 00000000 00000000
真正的uint32_t数据
00000000 00000000 00110000 11110100
即0x000030F4
2B 00 00 30 F4 15 A5 E9 FE

小端重排
2B F4 30 00 00
CRC 5D5C8D68
再次小端重排
2B F4 30 00 00 68 8D 5C 5D 2A

01111101 01010100 00000000 00000000
00000000 00000000 00101010 10111110
0x00002ABE
小端重排
2B BE 2A 00 00
CRC B8441397
再次小端重排
2B BE 2A 00 00 97 13 44 88

A区data
00000011 10001110 00000000 00000000
真正的uint32_t数据
00000000 00000000 01110001 11000000
即0x000071C0
小端重排
2B C0 71 00 00
CRC 534D0569

再次小端重排
2B C0 71 00 00 69 05 4D 53 2A

C区data
333111
01111111 10000000 00000000 00000000
真正的uint32_t数据
00000000 00000000 00000001 11111110
即0x000001FE
小端重排
2B FE 01 00 00
CRC 1748E2AB
再次小端重排
2B FE 01 00 00 AB E2 48 17 2A
*/


//最终测试数据
//2B C0 71 00 00 69 05 4D 53 2A
//2B F4 30 00 00 68 8D 5C 5D 2A
//2B FE 01 00 00 AB E2 48 17 2A


/*下面是语音播报和C610的测试推导
右一般
11010000 00000000 00000000 00000000
真正的uint32_t数据
00000000 00000000 00000000 00001011
即0x0000000B
小端重排
2B 0B 00 00 00
CRC A7 32 6E 09
再次小端重排
2B 0B 00 00 00 09 6E 32 A7 2A
左一般
10010000 00000000 00000000 00000000
000000   00001001
2B 09 00 00 00
0D3BA682
2B 09 00 00 00 82 A6 3B 0D 2A
左轻微
10000000 00000000 00000000 00000000
真正的uint32_t数据
00000000 00000000 00000000 00000001
// 即0x00000001
小端重排
2B 01 00 00 00
CRC C8 8F 8E 6D
再次小端重排
2B 01 00 00 00 6D 8E 8F C8 2A

左严重
10110000 00000000 00000000 00000000
真正的uint32_t数据
00000000 00000000 00000000 00001101
// 即0x0000000D
小端重排
2B 0D 00 00 00
CRC 82 59 31 D5
再次小端重排
2B 0D 00 00 00 D5 31 59 82 2A
*/

/*
次序123456
对应十六进制
01 02 03 04 05 06
加上帧头
2D 01 02 03 04 05 06
CRC 033251A5
再次小端重排
2D 01 02 03 04 05 06 A5 52 32 03 2A
*/

// https://www.ip33.com/crc.html CRC校验在线计算
