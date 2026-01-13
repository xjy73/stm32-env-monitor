# 修复main.c文件中的编译错误

## 问题分析
通过查看代码和报错信息，我发现以下问题：

1. **宏定义未找到**：
   - `NOFCHANEL`、`SOILHUM_CALIB_COEFF`、`SOIL_HUM_LOW_THRESHOLD` 等宏在 adc.h 中已定义
   - `LOW_LIGHT_THRESHOLD` 在 led.h 中已定义
   - 各种 `GPIO_Pin_*` 应该在 stm32f10x_gpio.h 中定义

2. **GPIO 操作宏问题**：
   - 代码中使用了 `LED_RED_TOGGLE`、`BEEP_TOGGLE` 等宏，但可能存在展开问题

3. **风扇控制宏问题**：
   - 代码中使用了 `FAN_GEAR_ONE`、`FAN_GEAR_TWO`、`FAN_GEAR_THREE`、`FAN_GEAR_OFF` 等宏

## 修复计划

1. **检查并修复头文件包含**：
   - 确保所有必要的头文件都已正确包含
   - 检查头文件的包含顺序

2. **修复 LED 相关宏**：
   - 检查 `LED_RED_TOGGLE`、`LED_GREEN` 等宏的使用
   - 确保这些宏能正确展开

3. **修复 BEEP 相关宏**：
   - 检查 `BEEP_TOGGLE`、`BEEP` 等宏的使用
   - 确保这些宏能正确展开

4. **修复风扇控制宏**：
   - 检查 `FAN_GEAR_*` 等宏的使用
   - 确保这些宏能正确展开

5. **验证 GPIO 引脚定义**：
   - 确保所有 `GPIO_Pin_*` 都能正确解析
   - 检查 stm32f10x_gpio.h 的包含情况

6. **测试编译**：
   - 修复所有错误后，测试编译是否成功

## 预期结果
修复所有编译错误，使 main.c 文件能够正常编译通过。