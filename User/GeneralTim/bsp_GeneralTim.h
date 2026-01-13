#ifndef __BSP_GENERALTIM_H
#define __BSP_GENERALTIM_H


#include "stm32f10x.h"
#define SG90_TIM               TIM3
#define SG90_TIM_CLK           RCC_APB1Periph_TIM3
#define SG90_TIM_CH3_GPIO_CLK  RCC_APB2Periph_GPIOB
#define SG90_TIM_CH3_PORT      GPIOB
#define SG90_TIM_CH3_PIN       GPIO_Pin_0
#define SG90_TIM_PSC           71    // 72-1,??HAL???
#define SG90_TIM_ARR           19999 // 20000-1,??HAL???
#define SG90_LIGHT_TIM_CH4_PORT  GPIOB
#define SG90_LIGHT_TIM_CH4_PIN   GPIO_Pin_1

/**************通用定时器TIM参数定义，只限TIM2、3、4、5************/
// 当需要哪个定时器的时候，只需要把下面的宏定义改成1即可
#define GENERAL_TIM2    0
#define GENERAL_TIM3    0
#define GENERAL_TIM4    0
#define GENERAL_TIM5    1

#if  GENERAL_TIM2
#define            GENERAL_TIM                   TIM2
#define            GENERAL_TIM_APBxClock_FUN     RCC_APB1PeriphClockCmd
#define            GENERAL_TIM_CLK               RCC_APB1Periph_TIM2
#define            GENERAL_TIM_Period            (1000-1)
#define            GENERAL_TIM_Prescaler         71
#define            GENERAL_TIM_IRQ               TIM2_IRQn
#define            GENERAL_TIM_IRQHandler        TIM2_IRQHandler

#elif  GENERAL_TIM3
#define            GENERAL_TIM                   TIM3
#define            GENERAL_TIM_APBxClock_FUN     RCC_APB1PeriphClockCmd
#define            GENERAL_TIM_CLK               RCC_APB1Periph_TIM3
#define            GENERAL_TIM_Period            (1000-1)
#define            GENERAL_TIM_Prescaler         71
#define            GENERAL_TIM_IRQ               TIM3_IRQn
#define            GENERAL_TIM_IRQHandler        TIM3_IRQHandler

#elif   GENERAL_TIM4
#define            GENERAL_TIM                   TIM4
#define            GENERAL_TIM_APBxClock_FUN     RCC_APB1PeriphClockCmd
#define            GENERAL_TIM_CLK               RCC_APB1Periph_TIM4
#define            GENERAL_TIM_Period            (1000-1)
#define            GENERAL_TIM_Prescaler         71
#define            GENERAL_TIM_IRQ               TIM4_IRQn
#define            GENERAL_TIM_IRQHandler        TIM4_IRQHandler

#elif   GENERAL_TIM5
#define            GENERAL_TIM                   TIM5
#define            GENERAL_TIM_APBxClock_FUN     RCC_APB1PeriphClockCmd
#define            GENERAL_TIM_CLK               RCC_APB1Periph_TIM5
#define            GENERAL_TIM_Period            (1000-1)
#define            GENERAL_TIM_Prescaler         71
#define            GENERAL_TIM_IRQ               TIM5_IRQn
#define            GENERAL_TIM_IRQHandler        TIM5_IRQHandler

#endif
/**************************函数声明********************************/

void GENERAL_TIM_Init(void);
void SG90_PWM_Init(void);
void SG90_Set_Angle(u16 angle);

#endif	/* __BSP_GENERALTIME_H */


