//
// Created by lak19 on 2025/7/29.
//

#include "irrigation.h"

_Pump_Derection_e Pump_Derection_e = PUMP_LEFT; //水泵方向

/**
 * 浇水初始化，用来时水管完全充满水
 */
void Irrigation_Init(void)
{
    HAL_GPIO_TogglePin(Relay_L_GPIO_Port,Relay_L_Pin);
    HAL_GPIO_TogglePin(Relay_R_GPIO_Port,Relay_R_Pin);
    HAL_Delay(TIME_PUMP_INIT); // 等待水泵初始化,保证水泵充满水
    HAL_GPIO_TogglePin(Relay_L_GPIO_Port,Relay_L_Pin);
    HAL_GPIO_TogglePin(Relay_R_GPIO_Port,Relay_R_Pin);
}

/**
 * 浇水任务函数
 * @param Pump_Direction_e
 * @param state
 */
void Pump_Task(_Pump_Derection_e Pump_Direction_e, DroughtLevel_e state)
{
    if (Pump_Direction_e==PUMP_LEFT)
    {
        if (state == DROUGHT_LIGHT)
        {
            HAL_GPIO_TogglePin(Relay_L_GPIO_Port,Relay_L_Pin);
            HAL_Delay(TIME_PUMP_TASK);
            HAL_GPIO_TogglePin(Relay_L_GPIO_Port,Relay_L_Pin);
        }
        else if (state == DROUGHT_MODERATE)
        {
            HAL_GPIO_TogglePin(Relay_L_GPIO_Port,Relay_L_Pin);
            HAL_Delay(TIME_PUMP_TASK);
            HAL_GPIO_TogglePin(Relay_L_GPIO_Port,Relay_L_Pin);
            HAL_Delay(TIME_PUMP_TASK);
            HAL_GPIO_TogglePin(Relay_L_GPIO_Port,Relay_L_Pin);
            HAL_Delay(TIME_PUMP_TASK);
            HAL_GPIO_TogglePin(Relay_L_GPIO_Port,Relay_L_Pin);
        }
        else if (state == DROUGHT_SEVERE)
        {
            HAL_GPIO_TogglePin(Relay_L_GPIO_Port,Relay_L_Pin);
            HAL_Delay(TIME_PUMP_TASK);
            HAL_GPIO_TogglePin(Relay_L_GPIO_Port,Relay_L_Pin);
            HAL_Delay(TIME_PUMP_TASK);
            HAL_GPIO_TogglePin(Relay_L_GPIO_Port,Relay_L_Pin);
            HAL_Delay(TIME_PUMP_TASK);
            HAL_GPIO_TogglePin(Relay_L_GPIO_Port,Relay_L_Pin);
            HAL_Delay(TIME_PUMP_TASK);
            HAL_GPIO_TogglePin(Relay_L_GPIO_Port,Relay_L_Pin);
            HAL_Delay(TIME_PUMP_TASK);
            HAL_GPIO_TogglePin(Relay_L_GPIO_Port,Relay_L_Pin);
        }
    }

    else
    {
        if (state == DROUGHT_LIGHT)
        {
            HAL_GPIO_TogglePin(Relay_R_GPIO_Port,Relay_R_Pin);
            HAL_Delay(TIME_PUMP_TASK);
            HAL_GPIO_TogglePin(Relay_R_GPIO_Port,Relay_R_Pin);
        }
        else if (state == DROUGHT_MODERATE)
        {
            HAL_GPIO_TogglePin(Relay_R_GPIO_Port,Relay_R_Pin);
            HAL_Delay(TIME_PUMP_TASK);
            HAL_GPIO_TogglePin(Relay_R_GPIO_Port,Relay_R_Pin);
            HAL_Delay(TIME_PUMP_TASK);
            HAL_GPIO_TogglePin(Relay_R_GPIO_Port,Relay_R_Pin);
            HAL_Delay(TIME_PUMP_TASK);
            HAL_GPIO_TogglePin(Relay_R_GPIO_Port,Relay_R_Pin);
        }
        else if (state == DROUGHT_SEVERE)
        {
            HAL_GPIO_TogglePin(Relay_R_GPIO_Port,Relay_R_Pin);
            HAL_Delay(TIME_PUMP_TASK);
            HAL_GPIO_TogglePin(Relay_R_GPIO_Port,Relay_R_Pin);
            HAL_Delay(TIME_PUMP_TASK);
            HAL_GPIO_TogglePin(Relay_R_GPIO_Port,Relay_R_Pin);
            HAL_Delay(TIME_PUMP_TASK);
            HAL_GPIO_TogglePin(Relay_R_GPIO_Port,Relay_R_Pin);
            HAL_Delay(TIME_PUMP_TASK);
            HAL_GPIO_TogglePin(Relay_R_GPIO_Port,Relay_R_Pin);
            HAL_Delay(TIME_PUMP_TASK);
            HAL_GPIO_TogglePin(Relay_R_GPIO_Port,Relay_R_Pin);
        }
    }
}
