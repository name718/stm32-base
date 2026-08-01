#ifndef __UART_H
#define __UART_H

#include "stm32f1xx.h"

// 初始化串口 (默认配置为 USART1, 8N1)
void UART_Init(uint32_t baudrate);

// 发送单个字符
void UART_SendChar(char c);

#endif /* __UART_H */
