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

extern DMA_HandleTypeDef hdma_uart5_rx;
extern DMA_HandleTypeDef hdma_usart2_rx;
extern uint8_t NUC_Uart_Rx_Buff[LARGE_SIZE]; //接收串口2的数据缓存数组
extern uint8_t Ultrasonic_Rx_Buff[LARGE_SIZE]; //接收串口5的数据缓存数组
extern ultrasonic_uart_t Ultrasonic_t;

int i = 0; // 时间计数变量

static void Ultrasonic_PutOne(uint16_t value, uint32_t id)
{
    uint8_t buf[8] = {0};
    buf[0] = value & 0xFF;      // 低字节
    buf[1] = (value >> 8) & 0xFF; // 高字节

    CanTxFifo_Put(id, buf, 8);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) //定时器回调函数
{
    if (htim->Instance == GAP_TIM.Instance) //1ms间隔定时器中断，计算速度、调整速度、发送参数
    {
        i++;
        if (i >= 300)
        {
            i = 0;

            uint8_t msg[128] = "OK";
            HAL_UART_Transmit(&huart5, msg, strlen(msg), HAL_MAX_DELAY);

            sprintf(msg, "%d %d %d %d\r\n", Ultrasonic_t.ch1, Ultrasonic_t.ch2, Ultrasonic_t.ch3, Ultrasonic_t.ch4);
            HAL_UART_Transmit(&huart2, msg, strlen(msg), HAL_MAX_DELAY);

            // Ultrasonic_PutOne(Ultrasonic_t.ch1, 0x040);
            // Ultrasonic_PutOne(Ultrasonic_t.ch2, 0x041);
            // Ultrasonic_PutOne(Ultrasonic_t.ch3, 0x042);
            // Ultrasonic_PutOne(Ultrasonic_t.ch4, 0x043);
            //
            // CAN_SendFromFifo(&hcan1);

        }
    }
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart->Instance == UART5)
    {
        USART_Parse_Message(Ultrasonic_Rx_Buff);

        HAL_UARTEx_ReceiveToIdle_DMA(&huart5, Ultrasonic_Rx_Buff, 128);
        __HAL_DMA_DISABLE_IT(&hdma_uart5_rx, DMA_IT_HT);
    }
    if (huart->Instance == USART2)
    {
        //HAL_UART_Transmit(&huart2, NUC_Uart_Rx_Buff, Size, HAL_MAX_DELAY); //回显接收到的命令
        USART_Parse_Command(NUC_Uart_Rx_Buff);

        HAL_UARTEx_ReceiveToIdle_DMA(huart, NUC_Uart_Rx_Buff, LARGE_SIZE);
        __HAL_DMA_DISABLE_IT(&hdma_usart2_rx, DMA_IT_HT);
    }

}

// 定义为全局变量方便调用
/*定义CAN接收头信息*/
//CAN_RxHeaderTypeDef rxHeader;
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