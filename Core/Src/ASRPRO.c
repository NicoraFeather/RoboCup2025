//
// Created by lak19 on 2025/8/8.
//

#include "ASRPRO.h"

//报文规定
// 000 无干旱，不播报
// 111 识别成功
// 001 轻微干旱，播报“轻微干旱”
// 010 一般干旱，播报“一般干旱”
// 011 严重干旱，播报“严重干旱”

/**
 * 喇叭复位，保证不发声
 */
void Speaker_Reset(void)
{
    HAL_GPIO_WritePin(Speak_0_GPIO_Port, Speak_0_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(Speak_1_GPIO_Port, Speak_1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(Speak_2_GPIO_Port, Speak_2_Pin, GPIO_PIN_RESET);
}

/**
 * 语音播报函数
 * @param state 干旱状况或其他状态
 */
void Speaker_Active(DroughtLevel_e state)
{
    if (state == DROUGHT_NONE) //无干旱，语音播报沉默
    {
        HAL_GPIO_WritePin(Speak_0_GPIO_Port, Speak_0_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(Speak_1_GPIO_Port, Speak_1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(Speak_2_GPIO_Port, Speak_2_Pin, GPIO_PIN_RESET);
    }
    else if (state == DROUGHT_LIGHT) //轻微干旱
    {
        HAL_GPIO_WritePin(Speak_0_GPIO_Port, Speak_0_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(Speak_1_GPIO_Port, Speak_1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(Speak_2_GPIO_Port, Speak_2_Pin, GPIO_PIN_SET);
    }
    else if (state == DROUGHT_MODERATE) //一般干旱
    {
        HAL_GPIO_WritePin(Speak_0_GPIO_Port, Speak_0_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(Speak_1_GPIO_Port, Speak_1_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(Speak_2_GPIO_Port, Speak_2_Pin, GPIO_PIN_RESET);
    }
    else if (state == DROUGHT_SEVERE) //严重干旱
    {
        HAL_GPIO_WritePin(Speak_0_GPIO_Port, Speak_0_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(Speak_1_GPIO_Port, Speak_1_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(Speak_2_GPIO_Port, Speak_2_Pin, GPIO_PIN_SET);
    }
    else if (state == READY) //准备就绪
    {
        HAL_GPIO_WritePin(Speak_0_GPIO_Port, Speak_0_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(Speak_1_GPIO_Port, Speak_1_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(Speak_2_GPIO_Port, Speak_2_Pin, GPIO_PIN_SET);
    }
    else if (state == OK) //识别成功
    {
        HAL_GPIO_WritePin(Speak_0_GPIO_Port, Speak_0_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(Speak_1_GPIO_Port, Speak_1_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(Speak_2_GPIO_Port, Speak_2_Pin, GPIO_PIN_RESET);
    }
}


