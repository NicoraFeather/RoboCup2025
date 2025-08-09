//
// Created by lak19 on 2025/8/7.
//

#ifndef C610_H
#define C610_H

#include "main.h"
void C610_Control_can(int Current_l, int Current_r);
void C610_Init(void);
void C610_Control_UART(uint8_t direction, uint16_t deg);
#endif //C610_H
