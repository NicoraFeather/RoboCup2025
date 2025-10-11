//
// Created by lak19 on 2025/7/29.
//

#ifndef IRRIGATION_H
#define IRRIGATION_H
#include "main.h"

#define TIME_PUMP_INIT 5000 //ms
#define TIME_PUMP_TASK 1000 //ms

typedef enum {
    PUMP_LEFT = 0,
    PUMP_RIGHT,
} _Pump_Derection_e;
void Irrigation_Init(void);
void Pump_Task(_Pump_Derection_e Pump_Direction_e, DroughtLevel_e state);

#endif //IRRIGATION_H
