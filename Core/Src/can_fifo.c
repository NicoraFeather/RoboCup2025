//
// Created by lak19 on 2025/9/25.
//

#include "../Inc/can_fifo.h"

static CanSwTxFifo_t g_canTxFifo; // 我们的软件FIFO

/**
 * CAN软件FIFO入队函数
 * @param id CAN的ID
 * @param data 数据指针
 * @param len 数据长度，不得大于8
 * @return 入队成功返回0
 */
uint8_t CanTxFifo_Put(uint16_t id, const uint8_t *data, uint8_t len)
{
    if (g_canTxFifo.used >= CAN_SW_TX_FIFO_SIZE) return 1; //如果FIFO满了就返回1，但是一般不会满
    CanSwTxMsg_t *p = &g_canTxFifo.buf[g_canTxFifo.head]; //确定头指针的位置
    p->id = id; //新入队消息的ID
    p->len = len > 8 ? 8 : len; //新入队消息的长度，不能超过8
    memcpy(p->data, data, p->len); //复制内存

    g_canTxFifo.head = (g_canTxFifo.head + 1) % CAN_SW_TX_FIFO_SIZE; //重新定义头指针位置
    __disable_irq();
    g_canTxFifo.used++; //占用的位置数目++
    __enable_irq();
    return 0;
}

/**
 * CAN软件FIFO出队函数
 * @param out 出队的结构体指针
 * @return 出队成功返回0
 */
static uint8_t CanTxFifo_Get(CanSwTxMsg_t *out)
{
    if (g_canTxFifo.used == 0) return 1; //如果没有数据直接返回
    *out = g_canTxFifo.buf[g_canTxFifo.tail]; //找到尾指针的位置并赋值
    g_canTxFifo.tail = (g_canTxFifo.tail + 1) % CAN_SW_TX_FIFO_SIZE; //重新定义尾指针位置
    __disable_irq();
    g_canTxFifo.used--; //占用的位置数目--
    __enable_irq();
    return 0;
}

/**
 * CAN软件FIFO推送函数
 * @param hcan CAN操作句柄
 */
void CAN_SendFromFifo(CAN_HandleTypeDef *hcan)
{
    CanSwTxMsg_t msg; //定义要发送的消息结构体
    while (g_canTxFifo.used && HAL_CAN_GetTxMailboxesFreeLevel(hcan)) //循环，只要FIFO有数据、邮箱有空闲就发，没有空闲就跳过
    {
        if (CanTxFifo_Get(&msg))
            break; //如果出队失败，直接返回
        CAN_SendMessage(hcan, msg.id, msg.data, msg.len); //否则就塞邮箱
    }
}

/**
 * CAN发送完毕中断开启
 * @param hcan 操作句柄
 */
void MX_CAN_StartWithIT(CAN_HandleTypeDef *hcan) //开启CAN并开启CAN中断
{
    memset(&g_canTxFifo, 0, sizeof(g_canTxFifo)); //初始化
    HAL_CAN_ActivateNotification(hcan, CAN_IT_TX_MAILBOX_EMPTY);

}

//can邮箱空中断回调函数。只要任意一个发送完毕中断触发，立即塞消息
void HAL_CAN_TxMailbox0CompleteCallback(CAN_HandleTypeDef *hcan) { CAN_SendFromFifo(hcan); }
void HAL_CAN_TxMailbox1CompleteCallback(CAN_HandleTypeDef *hcan) { CAN_SendFromFifo(hcan); }
void HAL_CAN_TxMailbox2CompleteCallback(CAN_HandleTypeDef *hcan) { CAN_SendFromFifo(hcan); }
