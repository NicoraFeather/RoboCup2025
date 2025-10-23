//
// Created by lak19 on 2025/8/5.
//

#include "callback.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include "main.h"
#include "can.h"
#include "tim.h"
#include "can_fifo.h"

//#define modbus //使用modbus配置超声波
//#define debug //debug模式

extern DMA_HandleTypeDef hdma_uart5_rx;
extern DMA_HandleTypeDef hdma_uart4_rx;
extern DMA_HandleTypeDef hdma_usart2_rx;
extern uint8_t NUC_Uart_Rx_Buff[LARGE_SIZE]; //接收串口2的数据缓存数组
extern uint8_t Ultrasonic_Rx_Buff[LARGE_SIZE]; //接收串口5的数据缓存数组
extern uint8_t Daplink_Rx_Buff[LARGE_SIZE]; //接收串口4的数据缓存数组
extern ultrasonic_uart_t Ultrasonic_t;
extern uint8_t Task_Flag;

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
uint8_t rxData[8];
int16_t actul_pos, actul_speed, actul_cur;

int i = 0; // 时间计数变量
float DT35_Data[4] = {1.0f, 1.0f, 1.0f, 1.0f}; // 4 路 DT35 的初始化数据
//float Test_Data = 0.0f;
/**
 * 将一个float类型变量转换为一条can消息
 * @param val 待转换变量
 * @param id can消息ID
 */
void Float_PutOne(float val, uint32_t id)
{
    if (val == 0)
        return;
    uint8_t buf[8] = {0};
    memcpy(buf, &val, 4);
    CanTxFifo_Put(id, buf, 8);
}

/**
 * CAN消息解析函数
 * @param rxData 接受到的CAN数据指针
 * @param out 输出数据的指针
 */
void unpack_can_float(const uint8_t rxData[8], float *out)
{
    uint32_t u32 = ((uint32_t) rxData[0] << 0) |
                   ((uint32_t) rxData[1] << 8) |
                   ((uint32_t) rxData[2] << 16) |
                   ((uint32_t) rxData[3] << 24);

    float tmp;
    memcpy(&tmp, &u32, sizeof(float));

    /* 临时滤波：绝对值小于 0.001 视为无效，直接抛弃 */
    if (fabsf(tmp) < 0.001f) return;

    *out = tmp;
}

/**
 * 定时器中断回调函数
 * @param htim 定时器句柄
 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == GAP_TIM.Instance) //2ms间隔定时器中断，计算速度、调整速度、发送参数
    {
        i++;
        if (i >= 50)
        {
            i = 0;
#if defined(debug) && !defined(modbus) //预编译处理
            uint8_t msg[LARGE_SIZE] = {0};
            sprintf(msg, "%d %d %d %d\r\n", Ultrasonic_t.ch1, Ultrasonic_t.ch2, Ultrasonic_t.ch3, Ultrasonic_t.ch4);
            HAL_UART_Transmit(&huart2, msg, strlen(msg), HAL_MAX_DELAY); //通过串口发送数据，调试用

             sprintf(msg, "%f %f %f %f\r\n", DT35_Data[0], DT35_Data[1], DT35_Data[2], DT35_Data[3]);
             HAL_UART_Transmit(&huart2, msg, strlen(msg), HAL_MAX_DELAY);
            //
            // sprintf(msg, "%d %d %d\r\n", actul_pos, actul_speed, actul_cur);
            // HAL_UART_Transmit(&huart2, msg, strlen(msg), HAL_MAX_DELAY);
#endif

            Float_PutOne((float) Ultrasonic_t.ch1 * 0.001f, 0x040);
            Float_PutOne((float) Ultrasonic_t.ch2 * 0.001f, 0x041);
            Float_PutOne((float) Ultrasonic_t.ch3 * 0.001f, 0x042);
            Float_PutOne((float) Ultrasonic_t.ch4 * 0.001f, 0x043); //将处理的数据塞进can的软件FIFO

            CAN_SendFromFifo(&hcan1); //发送can
        }
    }
}

/**
 * 串口空闲中断回调函数
 * @param huart 句柄
 * @param Size 大小
 * @note 定义modbus，则可通过UART2向UART5转发数据，反之则解析数据；定义debug，则开启调试模式，uart2会打印数据，使用时请关闭
 */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart->Instance == UART5)
    {
#ifndef modbus
        USART_Parse_Message(Ultrasonic_Rx_Buff); //当接收到超声信息时处理信息
#endif
#ifdef modbus
        HAL_UART_Transmit(&huart2, Ultrasonic_Rx_Buff, Size, HAL_MAX_DELAY);
#endif

        HAL_UARTEx_ReceiveToIdle_DMA(&huart5, Ultrasonic_Rx_Buff, 128);
        __HAL_DMA_DISABLE_IT(&hdma_uart5_rx, DMA_IT_HT);
    }
    if (huart->Instance == USART2)
    {
        HAL_UART_Transmit(&huart4, NUC_Uart_Rx_Buff, 10, HAL_MAX_DELAY); //实时监听数据
        // HAL_UART_Transmit(&huart4, "\n", 1, HAL_MAX_DELAY);
        //HAL_UART_Transmit(&huart4, "\n", 1, HAL_MAX_DELAY);
        // if (strcmp(NUC_Uart_Rx_Buff, "reset") == 0) //串口调试，复位单片机
        // {
        //     uint8_t *rsp = "\r\nSystem reset now...\r\n";
        //     HAL_UART_Transmit(&huart2, rsp, strlen(rsp), HAL_MAX_DELAY);
        //
        //     HAL_NVIC_SystemReset();
        // }
#ifndef modbus
        //HAL_UART_Transmit(&huart2, NUC_Uart_Rx_Buff, Size, HAL_MAX_DELAY); //回显接收到的命令
        Task_Flag = 1;
#endif
#ifdef modbus
        HAL_UART_Transmit(&huart5, NUC_Uart_Rx_Buff, Size, HAL_MAX_DELAY);
#endif
        HAL_UARTEx_ReceiveToIdle_DMA(&huart2, NUC_Uart_Rx_Buff, LARGE_SIZE);
        __HAL_DMA_DISABLE_IT(&hdma_usart2_rx, DMA_IT_HT);
        //HAL_UART_Transmit(&huart2, "nextDMA", 8, HAL_MAX_DELAY); //调试用

    }
    if (huart->Instance == UART4)
    {
        Task_Flag = 2;
        HAL_UART_Transmit(&huart4, Daplink_Rx_Buff, 10, HAL_MAX_DELAY); //实时监听数据
        // HAL_UART_Transmit(&huart4, "\n", 1, HAL_MAX_DELAY);

        HAL_UARTEx_ReceiveToIdle_DMA(&huart4, Daplink_Rx_Buff, LARGE_SIZE);
        __HAL_DMA_DISABLE_IT(&hdma_uart4_rx, DMA_IT_HT);
    }
}

//接收中断回调函数
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    if (hcan->Instance == CAN1)
    {
        HAL_CAN_GetRxMessage(&hcan1, CAN_RX_FIFO0, &rxHeader, rxData);

        if (rxHeader.StdId == 0x060)
        {
                unpack_can_float(rxData, &DT35_Data[0]);
        }
        else if (rxHeader.StdId == 0x061)
        {
                unpack_can_float(rxData, &DT35_Data[1]);
        }
    }
}


// // 接收中断回调函数
// void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
// {
//     if (hcan->Instance == CAN1)
//     {
//         HAL_CAN_GetRxMessage(&hcan1, CAN_RX_FIFO0, &rxHeader, rxData);
//         if (rxHeader.StdId == 0x201) // 1号电调反馈报文id
//         {
//             // 大疆C610通信协议举例
//             actul_pos = (rxData[0] << 8) | rxData[1];
//             actul_speed = (int16_t)(rxData[2] << 8) | rxData[3];
//             actul_cur = (rxData[4] << 8) | rxData[5];
//         }
//     }
// }
