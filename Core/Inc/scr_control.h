//
// Created by lak19 on 2025/8/4.
//

#ifndef SRC_CONTROL_H
#define SRC_CONTROL_H

#include "main.h"
#include "droughtlevel.h"

void Scr_Send_End();
void Scr_Change_Color(uint8_t region, uint8_t num, DroughtLevel_e state);
void Scr_Change_Num(uint8_t region, uint8_t num, DroughtLevel_e state);
void Scr_Reset();
void Scr_Change_Queue(uint8_t num, uint8_t value);
#endif //SRC_CONTROL_H
