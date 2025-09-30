//
// Created by lak19 on 2025/9/29.
//

#ifndef ULTRASONIC_H
#define ULTRASONIC_H

#include "main.h"
typedef struct {
    uint16_t ch1;
    uint16_t ch2;
    uint16_t ch3;
    uint16_t ch4;
} ultrasonic_uart_t;

void Ultrasonic_Init(void);

#endif //ULTRASONIC_H
