#ifndef USE_STDPERIPH_DRIVER
#define USE_STDPERIPH_DRIVER
#endif
#include "stm32f10x.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "systick.h"
#include "usart.h"
#include "led.h"
#include "ili9341_lcd.h"
#include "fonts.h"    
#include "beep.h"
#include "bsp_fan.h" 
#include "dht11.h"
#include "adc.h"
#include "bsp_esp8266.h"
#include "upload.h"
#include "bsp_GeneralTim.h" 
#include "cJSON.h"
#include "sg90/bsp_sg90.h"

// 函数声明
void LCD_UI_Init(void);

// ========== 大棚蔬菜防高温阈值（轻量化） ==========
// 选择1：叶菜类（生菜/菠菜/油麦菜）阈值
#define TEMP_NORMAL  26    // 正常温度上限（超此值开风扇2档）
#define TEMP_EMERGENCY 30  // 极端高温阈值（超此值开风扇3档）
#define TEMP_HYSTERESIS 2  // 滞回值（避免频繁启停）
#define TEMP_OFF 24        // 风扇关闭阈值（≤此值关风扇）

// 选择2：果菜类（番茄/黄瓜/辣椒）阈值（使用时注释叶菜类，取消注释此段）
// #define TEMP_NORMAL  30    // 正常温度上限（超此值开风扇2档）
// #define TEMP_EMERGENCY 35  // 极端高温阈值（超此值开风扇3档）
// #define TEMP_HYSTERESIS 2  // 滞回值
// #define TEMP_OFF 28        // 风扇关闭阈值
// 亮度阈值（中/高亮度新增，低亮度使用led.h中定义的LOW_LIGHT_THRESHOLD）
#define MID_LIGHT_THRESHOLD  80    // 中亮度阈值（80~130Lux：部分遮挡45°）
#define HIGH_LIGHT_THRESHOLD 130   // 高亮度阈值（≥130Lux：完全遮挡90°）
// 高湿度阈值（强光高湿保护模式核心）
#define HIGH_HUMIDITY_THRESHOLD 85  // 高湿度阈值（＞85%触发保护）

// ADC相关宏定义
#define NOFCHANEL 4
#define SOILHUM_CALIB_COEFF 0.95
#define SOIL_HUM_LOW_THRESHOLD 30

// 全局变量定义
extern __IO uint16_t ADC_ConvertedValue[NOFCHANEL];
float ADC_ConvertedValueLocal[NOFCHANEL];  // ADC转换后本地缓存值
float PPM_Value[NOFCHANEL];                // 各传感器最终计算值
char Buff[200];                            // 字符串格式化缓存（增大容量）
DHT11_Data_TypeDef DHT11_Data;             // DHT11温湿度数据结构体
float TandH_Value[2] = { -1.0, -1.0 };       // 温度/湿度缓存值（[0]温度 [1]湿度），初始值设为-1表示无效
int FAN_Gear = 0;                          // 风扇档位（手机/服务器控制）
uint8_t FAN_Status = 0;                    // 风扇运行状态（0关 1一档 3三档）
uint8_t Alarm_Status = 0;                  // 报警状态（0正常 1报警）
uint8_t WARN_Status = 0;                   // 报警类型（3亮度 4烟雾 5PM2.5）
uint32_t time = 0;                         // 计时变量（ms）
char cStr [ 256 ] = { 0 };                 // ESP上传HTTP请求缓存（增大容量）
char pStr [ 256 ] = { 0 };                 // ESP POST请求缓存（增大容量）
char * gStr;                               // ESP返回数据指针
char dStr [ 100 ] = { 0 };                 // 服务器返回档位缓存
float soil_hum = 0.0f;          // 土壤湿度百分比（校准后）
// 通风舵机（PM2.5联动）状态变量
u8 sg90_last_state = 0; 
// 遮光舵机（亮度联动）状态变量：0=无遮挡 1=部分遮挡 2=完全遮挡
u8 sg90_light_last_state = 0;

int main(void)
{
    // 外设初始化
    SysTick_Init();          // 滴答定时器初始化
    BEEP_Config();           // 蜂鸣器初始化
    FAN_GENERAL_TIM_Init();  // 风扇定时器初始化
    LCD_UI_Init();           // LCD界面初始化
    LED_Config();            // LED初始化
    USART_1_Config();        // 串口1初始化（ESP/调试）
    printf("系统初始化完成！\n");
    DHT11_GPIO_Config();     // DHT11引脚初始化
    ADCx_Init();             // ADC初始化（光敏/MQ2/PM2.5/土壤）
    ESP8266_Init();          // ESP8266初始化
    ESP8266_Config();        // ESP8266网络配置
    GENERAL_TIM_Init();      // 通用定时器初始化
    SG90_PWM_Init();         // 通风舵机（PM2.5）PWM初始化
    SG90_Light_Init();       // 遮光舵机（亮度）PWM初始化
    SG90_Set_Angle(0);       // 通风舵机初始角度（0°）
    Delay_ms(500);           // 等待舵机到位

    while (1)
    {
        // 1. 读取土壤湿度电压
		float soil_volt = Get_SoilHum_Voltage();
		// 2. （可选）转换为湿度百分比（需根据传感器校准）
		
		soil_hum = (3.3 - soil_volt) / 3.3 * 100 * SOILHUM_CALIB_COEFF;
        // 限制范围（防止异常值）
        if(soil_hum < 0) soil_hum = 0;
        if(soil_hum > 100) soil_hum = 100;
		// 3. 串口打印
		printf("土壤湿度ADC值：%d，电压：%.3f V，湿度：%.1f %%\r\n", 
				Get_SoilHum_Value(), soil_volt, soil_hum);
		
		// 4. 500ms采集一次
		Delay_ms(500);
        /*=========================== 温湿度采集 ================================*/
        if( Read_DHT11(&DHT11_Data) == SUCCESS )
        {
            // 温度显示与缓存
            sprintf(Buff,"%d.%d", DHT11_Data.temp_int, DHT11_Data.temp_deci);
            TandH_Value[0] = (float)(DHT11_Data.temp_int + 0.1 * DHT11_Data.temp_deci);
            ILI9341_DisplayStringEx(60, 70, 18, 18, (uint8_t *)Buff, 0);
            
            // 湿度显示与缓存
            sprintf(Buff,"%d.%d", DHT11_Data.humi_int, DHT11_Data.humi_deci);
            TandH_Value[1] = (float)(DHT11_Data.humi_int + 0.1 * DHT11_Data.humi_deci);
            ILI9341_DisplayStringEx(60, 100, 18, 18, (uint8_t *)Buff, 0);	
            	
        }
        else
        {
            // 补全DHT11读取失败的容错处理（避免数据失控）
            LCD_SetTextColor(YELLOW);
            ILI9341_DisplayStringEx(15, 250, 18, 18, (uint8_t *)"系统状态：温湿度读取失败", 0);
            LCD_SetTextColor(WHITE);
            printf("DHT11读取失败，使用上一次温湿度值！\n");
        }

        // ========== 新增：土壤湿度LCD显示+状态标注（核心） ==========
        sprintf(Buff,"%.1f", soil_hum);
        ILI9341_DisplayStringEx(60, 210, 18, 18, (uint8_t *)Buff, 0);
        // 土壤状态判断（缺水/正常，无执行器）
        if(soil_hum < SOIL_HUM_LOW_THRESHOLD) {
            LCD_SetTextColor(RED);
            ILI9341_DisplayStringEx(60, 310, 18, 18, (uint8_t *)"缺水    ", 0);
            LCD_SetTextColor(WHITE);
        } else {
            LCD_SetTextColor(GREEN);
            ILI9341_DisplayStringEx(60, 310, 18, 18, (uint8_t *)"正常    ", 0);
            LCD_SetTextColor(WHITE);
        }


        
        /*============================== 亮度采集与控制 ===============================*/
        // 亮度ADC转换（光敏电阻：电压3.3V，量程0~160Lux）
        ADC_ConvertedValueLocal[0] = (float)Get_Light_Average(10)/4096*3.3;
        PPM_Value[0] = (float)((3.3 - ADC_ConvertedValueLocal[0])/(3.3/160));    
        
        // 亮度值显示
        sprintf(Buff,"%5.1f", PPM_Value[0]);
        ILI9341_DisplayStringEx(60, 130, 18, 18, (uint8_t *)Buff, 0);

        /*======= 亮度报警逻辑 =======*/
        if(PPM_Value[0] >= HIGH_LIGHT_THRESHOLD)
        {
            if(Alarm_Status == 0)
            {	
                LED_RED_TOGGLE;
                BEEP_TOGGLE;
                LCD_SetTextColor(RED);
                ILI9341_DisplayStringEx(15, 280, 18, 18, (uint8_t *)"Light Alarm!    ", 0);
                LCD_SetTextColor(WHITE);
                ILI9341_DisplayStringEx(135, 220, 18, 18, (uint8_t *)"THREE             ", 0);
                FAN_GEAR_THREE;
                FAN_Status = 3;
                WARN_Status = 3;
                Alarm_Status = 1;
            }
            else if((Alarm_Status == 1) && (WARN_Status == 3))
            {
                LED_RED_TOGGLE;
                BEEP_TOGGLE;
                LCD_SetTextColor(RED);
                ILI9341_DisplayStringEx(15, 280, 18, 18, (uint8_t *)"Light Alarm!    ", 0);
                LCD_SetTextColor(WHITE);
                ILI9341_DisplayStringEx(135, 220, 18, 18, (uint8_t *)"THREE             ", 0);
                FAN_GEAR_THREE;
                FAN_Status = 3;
                WARN_Status = 3;
                Alarm_Status = 1;
            }

            // 高亮度：遮光舵机90°完全遮挡（防抖）
            if(sg90_light_last_state != 2)
            {
                SG90_Light_SetAngle(90);
                sg90_light_last_state = 2;
                // LCD显示遮光状态
                LCD_SetTextColor(YELLOW);
                ILI9341_DisplayStringEx(15, 350, 18, 18, (uint8_t *)"Light Shield: 90°", 0);
                LCD_SetTextColor(WHITE);
            }
        }
        else if(PPM_Value[0] >= MID_LIGHT_THRESHOLD && PPM_Value[0] < HIGH_LIGHT_THRESHOLD)
        {
            // 中亮度：遮光舵机45°部分遮挡（防抖）
            if(sg90_light_last_state != 1)
            {
                SG90_Light_SetAngle(45);
                sg90_light_last_state = 1;
                // LCD显示遮光状态
                LCD_SetTextColor(YELLOW);
                ILI9341_DisplayStringEx(15, 350, 18, 18, (uint8_t *)"Light Shield: 45°", 0);
                LCD_SetTextColor(WHITE);
            }

            // 取消报警，风扇一档
            Alarm_Status = 0; 
            FAN_GEAR_ONE;     
            FAN_Status = 1;
        }
        else
        {
            // 低亮度：遮光舵机0°无遮挡（防抖）
            if(sg90_light_last_state != 0)
            {
                SG90_Light_SetAngle(0);
                sg90_light_last_state = 0;
                // LCD显示遮光状态
                LCD_SetTextColor(YELLOW);
                ILI9341_DisplayStringEx(15, 350, 18, 18, (uint8_t *)"Light Shield: 0° ", 0);
                LCD_SetTextColor(WHITE);
            }

            // 取消报警，风扇一档
            Alarm_Status = 0; 
            FAN_GEAR_ONE;     
            FAN_Status = 1;
        }

        /*======= 补光LED控制 =======*/
        if(PPM_Value[0] < LOW_LIGHT_THRESHOLD) // 亮度<20Lux：开启补光
        {
            LED_GREEN(ON); 
            LCD_SetTextColor(GREEN);
            ILI9341_DisplayStringEx(15, 320, 18, 18, (uint8_t *)"Light Fill On!  ", 0);
            LCD_SetTextColor(WHITE);
        }
        else // 亮度≥20Lux：关闭补光
        {
            LED_GREEN(OFF); 
            LCD_SetTextColor(GREEN);
            ILI9341_DisplayStringEx(15, 320, 18, 18, (uint8_t *)"Light Fill Off! ", 0);
            LCD_SetTextColor(WHITE);
        }
         // ====================== 强光高湿保护模式 ======================
        // 触发条件：光照≥130Lux（强光） + 湿度＞85%（高湿）+ 湿度值有效
        if(PPM_Value[0] >= HIGH_LIGHT_THRESHOLD && TandH_Value[1] > HIGH_HUMIDITY_THRESHOLD && TandH_Value[1] != -1.0)
        {
            // 1. 遮光舵机90°（完全遮挡强光）
            if(sg90_light_last_state != 2)
            {
                SG90_Light_SetAngle(90);
                sg90_light_last_state = 2;
            }
            
            // 2. 通风舵机180°（全开通风降湿，防抖）
            if(sg90_last_state != 2)
            {
                SG90_Set_Angle(180);
                sg90_last_state = 2;
                Delay_ms(300); // 舵机到位延时
            }
            
            // 3. 风扇三档运行（强制最高档，优先降湿）
            FAN_GEAR_THREE;
            FAN_Status = 3;
            
            // 4. LCD提示保护模式开启
            LCD_SetTextColor(BLUE);
            ILI9341_DisplayStringEx(15, 380, 18, 18, (uint8_t *)"强光高湿保护开启", 0);
            LCD_SetTextColor(WHITE);
            
            // 标记报警状态（避免和其他报警冲突）
            WARN_Status = 6; // 新增保护模式报警类型，区别于3/4/5
            Alarm_Status = 1;
        }
        // 退出条件：光照<130Lux 或 湿度≤85%，且处于保护模式
        else if((PPM_Value[0] < HIGH_LIGHT_THRESHOLD || TandH_Value[1] <= HIGH_HUMIDITY_THRESHOLD) && WARN_Status == 6)
        {
            // 1. 通风舵机关闭（0°）
            if(sg90_last_state != 0)
            {
                SG90_Set_Angle(0);
                sg90_last_state = 0;
                Delay_ms(300);
            }
            
            // 2. 遮光舵机恢复自动逻辑（根据当前亮度值调整角度）
            if(PPM_Value[0] >= MID_LIGHT_THRESHOLD && PPM_Value[0] < HIGH_LIGHT_THRESHOLD)
            {
                // 中亮度：遮光舵机45°部分遮挡
                SG90_Light_SetAngle(45);
                sg90_light_last_state = 1;
                // LCD显示遮光状态
                LCD_SetTextColor(YELLOW);
                ILI9341_DisplayStringEx(15, 350, 18, 18, (uint8_t *)"Light Shield: 45°", 0);
                LCD_SetTextColor(WHITE);
            }
            else if(PPM_Value[0] < MID_LIGHT_THRESHOLD)
            {
                // 低亮度：遮光舵机0°无遮挡
                SG90_Light_SetAngle(0);
                sg90_light_last_state = 0;
                // LCD显示遮光状态
                LCD_SetTextColor(YELLOW);
                ILI9341_DisplayStringEx(15, 350, 18, 18, (uint8_t *)"Light Shield: 0° ", 0);
                LCD_SetTextColor(WHITE);
            }
            
            // 3. 风扇恢复自动档（一档）
            FAN_GEAR_ONE;
            FAN_Status = 1;
            
            // 4. LCD清空保护提示
            ILI9341_DisplayStringEx(15, 380, 18, 18, (uint8_t *)"                ", 0);
            
            // 重置保护模式标记
            WARN_Status = 0;
            Alarm_Status = 0;
        }
        // ====================== 结束 ======================
        // ====================== 轻量化温度防高温-风扇控制 ======================
// 仅当无报警、非强光高湿保护时，执行温度防高温逻辑
if(Alarm_Status == 0 && WARN_Status != 6)
{
    static uint8_t fan_running = 0; // 风扇运行状态标记（0=关，2=2档，3=3档）
    
    // 极端高温：开3档
    if(TandH_Value[0] > TEMP_EMERGENCY)
    {
        if(fan_running != 3)
        {
            FAN_GEAR_THREE;
            FAN_Status = 3;
            fan_running = 3;
            ILI9341_DisplayStringEx(135, 220, 18, 18, (uint8_t *)"THREE          ", 0);
        }
    }
    // 常规高温：开2档
    else if(TandH_Value[0] > TEMP_NORMAL)
    {
        if(fan_running != 2)
        {
            FAN_GEAR_TWO;
            FAN_Status = 2;
            fan_running = 2;
            ILI9341_DisplayStringEx(135, 220, 18, 18, (uint8_t *)"TWO            ", 0);
        }
    }
    // 温度低于关闭阈值：关风扇
    else if(TandH_Value[0] <= TEMP_OFF)
    {
        if(fan_running != 0)
        {
            FAN_GEAR_OFF;
            FAN_Status = 0;
            fan_running = 0;
            ILI9341_DisplayStringEx(135, 220, 18, 18, (uint8_t *)"OFF            ", 0);
        }
    }
}
// ====================== 轻量化温度控制结束 ======================

        /*========================== 烟雾(MQ2)采集 ================================*/
        ADC_ConvertedValueLocal[1] = (float)Get_MQ2_Average(10)/4096*5.0;
        PPM_Value[1] = (float)(ADC_ConvertedValueLocal[1]/(5.0/5000));      // 量程：0~5000ppm
        
        // 烟雾值显示
        sprintf(Buff,"%4.f ppm", PPM_Value[1]);
        ILI9341_DisplayStringEx(96, 160, 18, 18, (uint8_t *)Buff, 0);

        /*======= 烟雾报警逻辑 =======*/
        if(PPM_Value[1] >= 3000.0)
        {
            if(Alarm_Status == 0)
            {	
                LED_RED_TOGGLE;
                BEEP_TOGGLE;
                LCD_SetTextColor(RED);
                ILI9341_DisplayStringEx(15, 280, 18, 18, (uint8_t *)"Smoke Alarm!    ", 0);
                LCD_SetTextColor(WHITE);
                ILI9341_DisplayStringEx(135, 220, 18, 18, (uint8_t *)"THREE             ", 0);
                FAN_GEAR_THREE;
                FAN_Status = 3;
                WARN_Status = 4;
                Alarm_Status = 1;
            }
            else if((Alarm_Status == 1) && (WARN_Status == 4))
            {
                LED_RED_TOGGLE;
                BEEP_TOGGLE;
                LCD_SetTextColor(RED);
                ILI9341_DisplayStringEx(15, 280, 18, 18, (uint8_t *)"Smoke Alarm!    ", 0);
                LCD_SetTextColor(WHITE);
                ILI9341_DisplayStringEx(135, 220, 18, 18, (uint8_t *)"THREE             ", 0);
                FAN_GEAR_THREE;
                FAN_Status = 3;
                WARN_Status = 4;
                Alarm_Status = 1;
            }
        }
        
        /*========================== PM2.5采集 ================================*/
        ADC_ConvertedValueLocal[2] = (float)Get_DUST_Average(20)/4096*5.0;
        PPM_Value[2] = (float)(ADC_ConvertedValueLocal[2]/(5.0/3000));
        
        // PM2.5值显示
        sprintf(Buff,"%4.f ug/m3", PPM_Value[2]);
        ILI9341_DisplayStringEx(105, 190, 18, 18, (uint8_t *)Buff, 0);

        /*======= PM2.5报警+通风舵机逻辑 =======*/
        if(PPM_Value[2] >= 1050.0)
        {
            if(Alarm_Status == 0)
            {	
                LED_RED_TOGGLE;
                BEEP_TOGGLE;
                LCD_SetTextColor(RED);
                ILI9341_DisplayStringEx(15, 280, 18, 18, (uint8_t *)"PM2.5 Alarm!    ", 0);
                LCD_SetTextColor(WHITE);
                ILI9341_DisplayStringEx(135, 220, 18, 18, (uint8_t *)"THREE             ", 0);
                FAN_GEAR_THREE;
                FAN_Status = 3;
                WARN_Status = 5;
                Alarm_Status = 1;
                SG90_Set_Angle(180);    // 通风舵机打开（180°）
                sg90_last_state = 2;
                Delay_ms(300);
            }
            else if((Alarm_Status == 1) && (WARN_Status == 5))
            {
                LED_RED_TOGGLE;
                BEEP_TOGGLE;
                LCD_SetTextColor(RED);
                ILI9341_DisplayStringEx(15, 280, 18, 18, (uint8_t *)"PM2.5 Alarm!    ", 0);
                LCD_SetTextColor(WHITE);
                ILI9341_DisplayStringEx(135, 220, 18, 18, (uint8_t *)"THREE             ", 0);
                FAN_GEAR_THREE;
                FAN_Status = 3;
                WARN_Status = 5;
                Alarm_Status = 1;
                SG90_Set_Angle(180);    // 通风舵机保持打开
            }
        }
        else if(PPM_Value[2] < 1050.0 && sg90_last_state != 0)
        {
            SG90_Set_Angle(0);         // 通风舵机关闭（0°）
            sg90_last_state = 0;
            Delay_ms(300);
        }
        
        /*========================== 全局报警复位 =============================*/
        if((PPM_Value[0] < HIGH_LIGHT_THRESHOLD) && (PPM_Value[1] < 3000.0) && 
           (PPM_Value[2] < 1050.0) && (Alarm_Status == 1))
        {	
            LED_RED(OFF);
            BEEP(OFF);
            ILI9341_DisplayStringEx(15, 280, 18, 18, (uint8_t *)"Normal          ", 0);
            ILI9341_DisplayStringEx(135, 220, 18, 18, (uint8_t *)"OFF            ", 0);
            FAN_GEAR_OFF;
            FAN_Status = 0;
            WARN_Status = 0;
            Alarm_Status = 0;
        }
        
        /*========================== ESP数据上传/档位获取 ===========================*/
        printf("计时：%d ms\n", time);
        if(time >= 899)
        {
            // 拼接HTTP GET上传请求
            sprintf ( cStr, "GET /IAMSServer/UploadDataServlet?temp=%3.1f&hum=%d&smoke=%d&bright=%d&pm2_5=%d&fan=%d&warn=%d&soilhum=%.1f HTTP/1.1\r\nHost:192.168.1.105:8080\r\n\r\n",
                     TandH_Value[0], (int)TandH_Value[1], (int)PPM_Value[1], 
                     (int)PPM_Value[0], (int)PPM_Value[2], FAN_Status, WARN_Status, soil_hum );
            
            // 发送请求并获取服务器返回的风扇档位
            gStr = ESP8266_Query(cStr);
            if(gStr != NULL && strlen(gStr) >= 11)
            {
                gStr = gStr + strlen(gStr) - 11;
                strncpy(dStr, gStr, 1);
                dStr[1] = '\0';
                FAN_Gear = dStr[0] - '0';
                printf("获取风扇档位：%d\n", FAN_Gear);
            }
            else
            {
                printf("ESP8266返回数据异常，使用默认风扇档位\n");
            }
        
            time = 0; // 计时清零
        }
        
        /*=============================== 手动风扇控制 ================================*/
        if(Alarm_Status == 0)
        {	
            switch(FAN_Gear)
            {
                case 0: // 风扇关闭
                    LED_RED(OFF);
                    BEEP(OFF);
                    ILI9341_DisplayStringEx(15, 280, 18, 18, (uint8_t *)"Normal          ", 0);
                    ILI9341_DisplayStringEx(135, 220, 18, 18, (uint8_t *)"OFF            ", 0);
                    FAN_GEAR_OFF;
                    FAN_Status = 0;
                    break;
                case 1: // 风扇一档
                    LED_RED(OFF);
                    BEEP(OFF);
                    ILI9341_DisplayStringEx(15, 280, 18, 18, (uint8_t *)"Normal          ", 0);
                    ILI9341_DisplayStringEx(135, 220, 18, 18, (uint8_t *)"ONE            ", 0);
                    FAN_GEAR_ONE;
                    FAN_Status = 1;
                    break;
                case 2: // 风扇二档
                    LED_RED(OFF);
                    BEEP(OFF);
                    ILI9341_DisplayStringEx(15, 280, 18, 18, (uint8_t *)"Normal          ", 0);
                    ILI9341_DisplayStringEx(135, 220, 18, 18, (uint8_t *)"TWO            ", 0);
                    FAN_GEAR_TWO;
                    FAN_Status = 2;
                    break;
                case 3: // 风扇三档
                    LED_RED(OFF);
                    BEEP(OFF);
                    ILI9341_DisplayStringEx(15, 280, 18, 18, (uint8_t *)"Normal          ", 0);
                    ILI9341_DisplayStringEx(135, 220, 18, 18, (uint8_t *)"THREE            ", 0);
                    FAN_GEAR_THREE;
                    FAN_Status = 3;
                    break;
                default: // 非法档位默认关闭
                    FAN_GEAR_OFF;
                    FAN_Status = 0;
                    break;
            }
            WARN_Status = 0;
            Alarm_Status = 0;
        }

        time++; // 计时递增
        Delay_ms(1); // 基础延时（保证计时精度）
    }
}

/**
 * @brief  LCD初始界面绘制
 * @note   初始化LCD并绘制固定UI元素（标题、传感器标签等）
 */
void LCD_UI_Init(void)
{
    ILI9341_Init(); 
    LCD_SetFont(&Font8x16);
    LCD_SetColors(RED, BLACK);

    ILI9341_Clear(0, 0, LCD_X_LENGTH, LCD_Y_LENGTH);

    // 标题与传感器标签
    ILI9341_DisplayStringEx(40, 10, 20, 20, (uint8_t *)"环境监测与控制系统", 0);
    LCD_SetTextColor(WHITE);
    ILI9341_DisplayStringEx(15, 70, 18, 18, (uint8_t *)"温度：    ℃", 0);
    ILI9341_DisplayStringEx(15, 100, 18, 18, (uint8_t *)"湿度：    %", 0);
    ILI9341_DisplayStringEx(15, 130, 18, 18, (uint8_t *)"亮度：     lx", 0);
    ILI9341_DisplayStringEx(15, 160, 18, 18, (uint8_t *)"烟雾浓度：", 0);
    ILI9341_DisplayStringEx(15, 190, 18, 18, (uint8_t *)"PM2.5浓度：ug/m3", 0);
    ILI9341_DisplayStringEx(15, 220, 18, 18, (uint8_t *)"风扇档位：OFF     ", 0);
    ILI9341_DisplayStringEx(15, 250, 18, 18, (uint8_t *)"系统状态：      ", 0);
    ILI9341_DisplayStringEx(15, 280, 18, 18, (uint8_t *)"Normal                   ", 0);
    // ========== 简化：仅显示土壤湿度+状态（无执行器） ==========
    ILI9341_DisplayStringEx(15, 210, 18, 18, (uint8_t *)"土壤湿度：    %", 0);
    ILI9341_DisplayStringEx(15, 310, 18, 18, (uint8_t *)"土壤状态：正常    ", 0);
}
