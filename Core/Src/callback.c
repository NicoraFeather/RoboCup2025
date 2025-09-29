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
extern uint8_t Task_Flag;

int i = 0; // 时间计数变量

/**
 * 将一个float类型变量转换为一条can消息
 * @param val 待转换变量
 * @param id can消息ID
 */
void Float_PutOne(float val, uint32_t id)
{
    uint8_t buf[8] = {0};
    memcpy(buf, &val, 4);
    CanTxFifo_Put(id, buf, 8);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) //定时器回调函数
{
    if (htim->Instance == GAP_TIM.Instance) //1ms间隔定时器中断，计算速度、调整速度、发送参数
    {
        i++;
        if (i >= 50)
        {
            i = 0;

            uint8_t msg[128] = "Ultrasonic";
            HAL_UART_Transmit(&huart5, msg, strlen(msg), HAL_MAX_DELAY); //发送任意下降沿开始超声测距

            // sprintf(msg, "%d %d %d %d\r\n", Ultrasonic_t.ch1, Ultrasonic_t.ch2, Ultrasonic_t.ch3, Ultrasonic_t.ch4);
            // HAL_UART_Transmit(&huart2, msg, strlen(msg), HAL_MAX_DELAY); //通过串口发送数据，调试用

            Float_PutOne((float)Ultrasonic_t.ch1 * 0.001f, 0x040);
            Float_PutOne((float)Ultrasonic_t.ch2 * 0.001f, 0x041);
            Float_PutOne((float)Ultrasonic_t.ch3 * 0.001f, 0x042);
            Float_PutOne((float)Ultrasonic_t.ch4 * 0.001f, 0x043); //将处理的数据塞进can的软件FIFO

            CAN_SendFromFifo(&hcan1); //发送can
        }
    }
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart->Instance == UART5)
    {
        USART_Parse_Message(Ultrasonic_Rx_Buff); //当接收到超声信息时处理信息

        HAL_UARTEx_ReceiveToIdle_DMA(&huart5, Ultrasonic_Rx_Buff, 128);
        __HAL_DMA_DISABLE_IT(&hdma_uart5_rx, DMA_IT_HT);
    }
    if (huart->Instance == USART2)
    {
        //HAL_UART_Transmit(&huart2, NUC_Uart_Rx_Buff, Size, HAL_MAX_DELAY); //回显接收到的命令
        Task_Flag = 1;


        HAL_UARTEx_ReceiveToIdle_DMA(&huart2, NUC_Uart_Rx_Buff, LARGE_SIZE);
        __HAL_DMA_DISABLE_IT(&hdma_usart2_rx, DMA_IT_HT);
    }

}