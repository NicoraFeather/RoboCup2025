//
// Created by lak19 on 2025/8/4.
//

#ifndef SRC_CONTROL_H
#define SRC_CONTROL_H

#include "main.h"
#include "droughtlevel.h"

void Src_Send_End();
void Src_Change_Color(uint8_t region, uint8_t num, DroughtLevel_e state);
void Src_Change_Num(uint8_t region, uint8_t num, DroughtLevel_e state);
void Src_Reset();
#endif //SRC_CONTROL_H
