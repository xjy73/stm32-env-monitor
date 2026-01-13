#ifndef __BSP_SG90_H
#define __BSP_SG90_H

#include "stm32f10x.h"

#define SG90_MIN 500                       // 舵机脉宽最小值，对应 -90°  
#define SG90_MAX 2500                      // 舵机脉宽最大值，对应 90°  
#define SG90_DEFAULT_ANGLE -90             // 舵机默认角度，初始化时为 -90°
/********************* 新增：遮光舵机参数 *********************/
#define SG90_LIGHT_MIN 500                 // 遮光舵机脉宽最小值，对应 0°（无遮挡）
#define SG90_LIGHT_MAX 2500                // 遮光舵机脉宽最大值，对应 90°（完全遮挡）
#define SG90_LIGHT_DEFAULT_ANGLE 0         // 遮光舵机默认角度：初始无遮挡

/************ 函数声明 ************/
void SG90_Init(void);
void SG90_SetAngle(int16_t angle_deg);

// 新增：遮光舵机函数
void SG90_Light_Init(void);               // 遮光舵机初始化
void SG90_Light_SetAngle(int16_t angle_deg); // 遮光舵机角度设置
void SG90_LIGHT_PWM_Init(void);
#endif /* __BSP_SG90_H  */
