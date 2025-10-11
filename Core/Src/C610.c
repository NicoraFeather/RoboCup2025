//
// Created by lak19 on 2025/8/7.
//

#include "C610.h"

#include <stdio.h>
#include <string.h>

/**
 * 控制两个电机的电流
 * @param Current_l 左电机电流
 * @param Current_r 右电机电流
 * @note Proc类型函数，建议1ms内调用一次
 */
void C610_Control_can(int Current_l, int Current_r)
{
    uint8_t txData[8] ={0};
    //进行数据处理
    txData[0] = Current_l >> 8;   // 赋值高八位
    txData[1] = Current_l & 0xff; // 赋值低八位
    txData[2] = Current_r >> 8;   // 赋值高八位
    txData[3] = Current_r & 0xff; // 赋值低八位
    CAN_SendMessage(&hcan1, 0x200, txData, 8);
}

/**
 * 花1500ms时间进行初始化
 */
const uint8_t message1[25] = "motoron 1 2";
const uint8_t message2[25] = "multiposcfg 1 100";
const uint8_t message3[25] = "multiposctrl 2 100";
void C610_Init(void)
{
    HAL_UART_Transmit(&huart3, "motoron 1 2", 11, HAL_MAX_DELAY);
    HAL_Delay(500);
    HAL_UART_Transmit(&huart3, "multiposcfg 1 100", 17, HAL_MAX_DELAY);
    HAL_Delay(500);
    HAL_UART_Transmit(&huart3, "multiposcfg 2 100", 17, HAL_MAX_DELAY);
    HAL_Delay(500);
}

/**
 * 使用UART控制大疆板
 * @param direction 方向
 * @param deg 要转过的绝对角度
 */
void C610_Control_UART(uint8_t direction, int16_t deg)
{
    if (direction == 0)
    {
        uint8_t txData[128] ={0};
        sprintf(txData, "multiposctrl 1 %d", deg * 2);
        HAL_UART_Transmit(&huart3, txData, strlen(txData), HAL_MAX_DELAY);
    }
    else
    {
        uint8_t txData[128] ={0};
        sprintf(txData, "multiposctrl 2 %d", deg * 2);
        HAL_UART_Transmit(&huart3, txData, strlen(txData), HAL_MAX_DELAY);
    }
}
