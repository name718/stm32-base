#ifndef __OLED_H
#define __OLED_H

#include "stm32f1xx.h"

// 初始化 OLED 屏幕
void OLED_Init(void);
// 清屏
void OLED_Clear(void);
// 设置光标坐标
void OLED_SetPos(uint8_t x, uint8_t y);
// 打印单个字符
void OLED_ShowChar(uint8_t x, uint8_t y, char chr);
// 打印字符串
void OLED_ShowString(uint8_t x, uint8_t y, char *str);

#endif /* __OLED_H */
