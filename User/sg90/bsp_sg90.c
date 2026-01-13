/**
  ******************************************************************************
  * @file       bsp_sg90.c
  * @author     embedfire
  * @version     V1.0
  * @date        2025
  * @brief      舵机（SG90）应用函数接口
  ******************************************************************************
  * @attention
  *
  * 实验平台  ：野火 STM32F103C8T6-STM32开发板 
  * 论坛      ：http://www.firebbs.cn
  * 官网      ：https://embedfire.com/
  * 淘宝      ：https://yehuosm.tmall.com/
  *
  ******************************************************************************
  */
	
#include "sg90/bsp_sg90.h"
#include "bsp_GeneralTim.h"
#include "systick.h"

/**
 * @brief  初始化 SG90 舵机
 * @note   包括 PWM 初始化，并将舵机移动到默认角度
 */
void SG90_Init(void)
{
    // 初始化舵机对应的 PWM（使用 TIM3 CH3）
    SG90_PWM_Init();

		TIM_OC3PreloadConfig(TIM3, TIM_OCPreload_Enable); // 使能CH3预装载
TIM_Cmd(TIM3, ENABLE); // 启动TIM3
	
    // 设置舵机到默认角度
    SG90_SetAngle(SG90_DEFAULT_ANGLE);
}

/**
 * @brief  设置 SG90 舵机角度
 * @param  angle_deg: 目标角度（-90 ~ 90）
 */
void SG90_SetAngle(int16_t angle_deg)
{
	uint16_t sg90_angle;
    // 限制角度范围
    if(angle_deg < -90) angle_deg = -90;
    if(angle_deg >  90) angle_deg =  90;

    // 将角度映射到 PWM 脉宽 500~2500
    sg90_angle = SG90_MIN + (angle_deg + 90) * (SG90_MAX - SG90_MIN) / 180;

    // 设置 PWM 占空比
   TIM_SetCompare3(TIM3, sg90_angle);

    // 延时等待舵机转动完成
   Delay_ms(300);
}
/************************ 新增：遮光舵机相关函数 ************************/
/**
 * @brief  初始化 SG90 遮光舵机
 * @note   复用TIM3 CH4，初始化后设置为默认无遮挡角度（0°）
 */
void SG90_Light_Init(void)
{
    // 初始化遮光舵机对应的PWM（TIM3 CH4）
    SG90_LIGHT_PWM_Init();

    // 使能TIM3 CH4预装载（保证PWM输出稳定）
    TIM_OC4PreloadConfig(TIM3, TIM_OCPreload_Enable);
    // TIM3已在通风舵机初始化时启动，无需重复调用TIM_Cmd(TIM3, ENABLE)

    // 设置遮光舵机到默认角度（0°，无遮挡）
    SG90_Light_SetAngle(SG90_LIGHT_DEFAULT_ANGLE);
}

/**
 * @brief  设置 SG90 遮光舵机角度
 * @param  angle_deg: 目标角度（0 ~ 90，0=无遮挡，90=完全遮挡）
 */
void SG90_Light_SetAngle(int16_t angle_deg)
{
    uint16_t sg90_light_angle;
    // 限制角度范围（适配遮光场景：0°无遮挡 → 90°完全遮挡）
    if(angle_deg < 0) angle_deg = 0;
    if(angle_deg > 90) angle_deg = 90;

    // 将角度映射到 PWM 脉宽 500~2500
    // 公式：0°→500，90°→2500，线性映射
    sg90_light_angle = SG90_LIGHT_MIN + angle_deg * (SG90_LIGHT_MAX - SG90_LIGHT_MIN) / 90;

    // 设置 PWM 占空比（TIM3 CH4：遮光舵机）
    TIM_SetCompare4(TIM3, sg90_light_angle);

    // 延时等待舵机转动完成（避免机械抖动）
    Delay_ms(300);
}
/*********************************************END OF FILE**********************/
