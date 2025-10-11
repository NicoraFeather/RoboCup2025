//
// Created by lak19 on 2025/9/29.
//

#include "../Inc/ultrasonic.h"

extern DMA_HandleTypeDef hdma_uart5_rx;
extern uint8_t Ultrasonic_Rx_Buff[LARGE_SIZE]; //接收串口5的数据缓存数组

ultrasonic_uart_t Ultrasonic_t;

void Ultrasonic_Init(void)
{
    uint8_t pattern[] = {0x01, 0x06, 0x02, 0x02, 0x00, 0x01, 0xE8, 0x72}; //modbus指令(01 06 02 02 00 01 E8 72)，开启自动模式
    HAL_UARTEx_ReceiveToIdle_DMA(&huart5, Ultrasonic_Rx_Buff, LARGE_SIZE);
    __HAL_DMA_DISABLE_IT(&hdma_uart5_rx, DMA_IT_HT);
    //HAL_Delay(5);
#ifndef modbus
    HAL_UART_Transmit(&huart5, pattern, 8, HAL_MAX_DELAY);
#endif

}

/**
 * 超声波数据解析函数
 * @param data 超声波返回数值
 * @note 超声波数据帧的格式是head+data+sum
 */
void USART_Parse_Message(uint8_t *data)
{
    uint16_t sum = 0;
    for (uint8_t i = 0; i < 9; i++)
        sum += data[i];
    sum =(uint8_t) (sum & 0x00FF);

    if (data[0] != 0xFF)           // 帧头检查
        return;

    if (data[9] != sum)
        return;                      // 校验失败

    Ultrasonic_t.ch1 = (data[1] << 8) | data[2];
    Ultrasonic_t.ch2 = (data[3] << 8) | data[4];
    Ultrasonic_t.ch3 = (data[5] << 8) | data[6];
    Ultrasonic_t.ch4 = (data[7] << 8) | data[8];
}