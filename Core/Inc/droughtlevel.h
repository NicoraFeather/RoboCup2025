//
// Created by lak19 on 2025/9/30.
//

#ifndef DROUGHTLEVEL_H
#define DROUGHTLEVEL_H

typedef enum
{
    DROUGHT_LIGHT = 1,  // 轻微干旱
    DROUGHT_MODERATE,   // 一般干旱
    DROUGHT_SEVERE,     // 严重干旱
    DROUGHT_NONE = 0,    // 无干旱
    OK = 4,  //识别成功
    READY = 5 //准备就绪
} DroughtLevel_e;

#endif //DROUGHTLEVEL_H
