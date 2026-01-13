
#include "bsp_GeneralTim.h" 
#include "stm32f10x.h"

static void SG90_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // ??GPIOB??
    RCC_APB2PeriphClockCmd(SG90_TIM_CH3_GPIO_CLK, ENABLE);
    
    // ??PB0???????(TIM3_CH3)
    GPIO_InitStructure.GPIO_Pin = SG90_TIM_CH3_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;  // ????(??)
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(SG90_TIM_CH3_PORT, &GPIO_InitStructure);
}

// 3. ????PWM?????(???HAL??SG90_PWM_Init)
void SG90_PWM_Init(void)
{
    TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
    TIM_OCInitTypeDef        TIM_OCInitStructure;
    
    // 1. ??TIM3??
    RCC_APB1PeriphClockCmd(SG90_TIM_CLK, ENABLE);
    
    // 2. ???PB0??
    SG90_GPIO_Config();
    
    // 3. ??TIM3????(??HAL???)
    TIM_TimeBaseStructure.TIM_Period = SG90_TIM_ARR;          // 20000-1=19999
    TIM_TimeBaseStructure.TIM_Prescaler = SG90_TIM_PSC;       // 72-1=71
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(SG90_TIM, &TIM_TimeBaseStructure);
    
    // 4. ??TIM3_CH3?PWM1??(??HAL???)
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_Pulse = 0;                        // ?????0
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High; // ?????
    TIM_OC3Init(SG90_TIM, &TIM_OCInitStructure);             // ??CH3??
    
    // 5. ??CH3????TIM3
    TIM_OC3PreloadConfig(SG90_TIM, TIM_OCPreload_Enable);
    TIM_Cmd(SG90_TIM, ENABLE);
}

// 4. ??????????(??,???HAL???????)
void SG90_Set_Angle(u16 angle)
{
    u16 ccr_val;
    // ???CCR?:0°=1000(1ms),180°=2000(2ms),????
    ccr_val = (angle * 1000 / 180) + 1000;
    // ????:??????0-180°
    if(angle > 180) ccr_val = 2000;
    if(angle < 0) ccr_val = 1000;
    // ??TIM3_CH3????(???)
    TIM_SetCompare3(SG90_TIM, ccr_val);
}
// ÖÐ¶ÏÓÅÏÈ¼¶ÅäÖÃ
static void GENERAL_TIM_NVIC_Config(void)
{
    NVIC_InitTypeDef NVIC_InitStructure; 
    // ÉèÖÃÖÐ¶Ï×éÎª0
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_0);		
		// ÉèÖÃÖÐ¶ÏÀ´Ô´
    NVIC_InitStructure.NVIC_IRQChannel = GENERAL_TIM_IRQ ;	
		// ÉèÖÃÖ÷ÓÅÏÈ¼¶Îª 0
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;	 
	  // ÉèÖÃÇÀÕ¼ÓÅÏÈ¼¶Îª3
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;	
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

///*
// * ×¢Òâ£ºTIM_TimeBaseInitTypeDef½á¹¹ÌåÀïÃæÓÐ5¸ö³ÉÔ±£¬TIM6ºÍTIM7µÄ¼Ä´æÆ÷ÀïÃæÖ»ÓÐ
// * TIM_PrescalerºÍTIM_Period£¬ËùÒÔÊ¹ÓÃTIM6ºÍTIM7µÄÊ±ºòÖ»Ðè³õÊ¼»¯ÕâÁ½¸ö³ÉÔ±¼´¿É£¬
// * ÁíÍâÈý¸ö³ÉÔ±ÊÇÍ¨ÓÃ¶¨Ê±Æ÷ºÍ¸ß¼¶¶¨Ê±Æ÷²ÅÓÐ.
// *-----------------------------------------------------------------------------
// *typedef struct
// *{ TIM_Prescaler            ¶¼ÓÐ
// *	TIM_CounterMode			     TIMx,x[6,7]Ã»ÓÐ£¬ÆäËû¶¼ÓÐ
// *  TIM_Period               ¶¼ÓÐ
// *  TIM_ClockDivision        TIMx,x[6,7]Ã»ÓÐ£¬ÆäËû¶¼ÓÐ
// *  TIM_RepetitionCounter    TIMx,x[1,8,15,16,17]²ÅÓÐ
// *}TIM_TimeBaseInitTypeDef; 
// *-----------------------------------------------------------------------------
// */
static void GENERAL_TIM_Mode_Config(void)
{
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;		
		// ¿ªÆô¶¨Ê±Æ÷Ê±ÖÓ,¼´ÄÚ²¿Ê±ÖÓCK_INT=72M
    GENERAL_TIM_APBxClock_FUN(GENERAL_TIM_CLK, ENABLE);	
		// ×Ô¶¯ÖØ×°ÔØ¼Ä´æÆ÷µÄÖµ£¬ÀÛ¼ÆTIM_Period+1¸öÆµÂÊºó²úÉúÒ»¸ö¸üÐÂ»òÕßÖÐ¶Ï
    TIM_TimeBaseStructure.TIM_Period=GENERAL_TIM_Period;
	  // Ê±ÖÓÔ¤·ÖÆµÊý
    TIM_TimeBaseStructure.TIM_Prescaler= GENERAL_TIM_Prescaler;	
		// Ê±ÖÓ·ÖÆµÒò×Ó £¬Ã»ÓÃµ½²»ÓÃ¹Ü
    TIM_TimeBaseStructure.TIM_ClockDivision=TIM_CKD_DIV1;		
		// ¼ÆÊýÆ÷¼ÆÊýÄ£Ê½£¬ÉèÖÃÎªÏòÉÏ¼ÆÊý
    TIM_TimeBaseStructure.TIM_CounterMode=TIM_CounterMode_Up; 		
		// ÖØ¸´¼ÆÊýÆ÷µÄÖµ£¬Ã»ÓÃµ½²»ÓÃ¹Ü
		TIM_TimeBaseStructure.TIM_RepetitionCounter=0;	
	  // ³õÊ¼»¯¶¨Ê±Æ÷
    TIM_TimeBaseInit(GENERAL_TIM, &TIM_TimeBaseStructure);
	
		// Çå³ý¼ÆÊýÆ÷ÖÐ¶Ï±êÖ¾Î»
    TIM_ClearFlag(GENERAL_TIM, TIM_FLAG_Update);
	  
		// ¿ªÆô¼ÆÊýÆ÷ÖÐ¶Ï
    TIM_ITConfig(GENERAL_TIM,TIM_IT_Update,ENABLE);
		
		// Ê¹ÄÜ¼ÆÊýÆ÷
    TIM_Cmd(GENERAL_TIM, ENABLE);
}

void GENERAL_TIM_Init(void)
{
	GENERAL_TIM_NVIC_Config();
	GENERAL_TIM_Mode_Config();		
}

/*********************************************END OF FILE**********************/
