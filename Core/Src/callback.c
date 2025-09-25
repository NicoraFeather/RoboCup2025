//
// Created by lak19 on 2025/8/5.
//

#include "callback.h"

#include <stdio.h>
#include <string.h>
#include "main.h"
#include "can.h"
#include "tim.h"
#include "can_fifo.h"

int i = 0; // 时间计数变量
uint8_t PC_message[100] = ""; // 用于存储发送给上位机的消息
uint8_t rxData[8];
float actul_pos_l, actul_speed_l, actul_cur_l;
float actul_pos_r, actul_speed_r, actul_cur_r;

uint8_t uartflag = 0;

extern DMA_HandleTypeDef hdma_usart2_rx, hdma_uart5_rx;
extern uint8_t NUC_Uart_Rx_Buff[LARGE_SIZE]; //接收串口2的数据缓存数组
extern uint8_t Ultrasonic_Rx_Buff[SMALL_SIZE]; //接收串口5的数据缓存数组

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) //定时器回调函数
{
    if (htim->Instance == GAP_TIM.Instance) //1ms间隔定时器中断，计算速度、调整速度、发送参数
    {
        i++;
        if (i >= 100)
        {
            i = 0;
            // uint8_t msg[8] = {0x30,0x40,0x50};
            // // for (uint8_t j = 0; j < 4; j++)
            // //     CanTxFifo_Put(0x030 + i, msg, 8);
            // CAN_SendMessage(&hcan2, 0x60, msg, 8);

            uint8_t test[64] = {0};
            sprintf(test, "Hello World!\r\n");
            HAL_UART_Transmit(&huart2, test, strlen(test), HAL_MAX_DELAY);

        }
    }
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart->Instance == USART2)
    {
        HAL_UART_Transmit(&huart2, NUC_Uart_Rx_Buff, Size, HAL_MAX_DELAY); //回显接收到的命令
        USART_Parse_Command(NUC_Uart_Rx_Buff);

        HAL_UARTEx_ReceiveToIdle_DMA(huart, NUC_Uart_Rx_Buff, LARGE_SIZE);
        __HAL_DMA_DISABLE_IT(&hdma_usart2_rx, DMA_IT_HT);
    }
    if (huart->Instance == UART5)
    {
        USART_Parse_Command(Ultrasonic_Rx_Buff);

        HAL_UARTEx_ReceiveToIdle_DMA(&huart5, Ultrasonic_Rx_Buff, 128);
        __HAL_DMA_DISABLE_IT(&hdma_uart5_rx, DMA_IT_HT);
    }
}

// 定义为全局变量方便调用
/*定义CAN接收头信息*/
CAN_RxHeaderTypeDef rxHeader;
/*
  uint32_t StdId;   // 标准标识符
  uint32_t ExtId;   // 扩展标识符
  uint32_t IDE;     // 指示使用标准标识符还是扩展标识符
  uint32_t RTR;     // 远程传输请求位
  uint32_t DLC;     // 数据长度码
  uint32_t FMI;     // 错误标志标识符
  uint32_t Timestamp; // 时间戳
*/
/*定义接收数据缓冲区*/

// 接收中断回调函数