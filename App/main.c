#include "stm32f1xx.h"
#include "uart.h"
#include "debugger.h"
#include "oled.h"
#include <stdio.h>

/**
 * @brief 满足汇编启动文件的需求，提供一个空的 SystemInit。
 */
void SystemInit(void) {
}

/**
 * @brief 纯寄存器系统时钟配置 (72MHz)
 */
void SystemClock_Config(void) {
    // 开启 HSE
    RCC->CR |= RCC_CR_HSEON;
    while (!(RCC->CR & RCC_CR_HSERDY));

    // 配置 Flash
    FLASH->ACR |= FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;

    // 配置 PLL: HSE 作为时钟源, 倍频 9 (8MHz * 9 = 72MHz)
    RCC->CFGR &= ~(RCC_CFGR_PLLSRC | RCC_CFGR_PLLXTPRE | RCC_CFGR_PLLMULL);
    RCC->CFGR |= (RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9);

    // 配置总线分频 (AHB=72M, APB1=36M, APB2=72M)
    RCC->CFGR |= (RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_PPRE2_DIV1);

    // 开启 PLL
    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY));

    // 切换系统时钟源到 PLL
    RCC->CFGR &= ~RCC_CFGR_SW;
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
}

/**
 * @brief 初始化板载 LED (PC13)
 */
void LED_Init(void) {
    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;
    GPIOC->CRH &= ~(0xF << 20);
    GPIOC->CRH |= (0x03 << 20);
    GPIOC->BSRR = (1 << 13); // 默认高电平灭灯
}

/**
 * @brief 粗略延时
 */
void Delay_ms(uint32_t ms) {
    for (uint32_t i = 0; i < ms * 8000; i++) {
        __NOP();
    }
}

// 串口接收缓冲区
#define RX_BUF_SIZE 128 // 加大缓冲区，支持长句子
char rx_buffer[RX_BUF_SIZE];
uint8_t rx_index = 0;

/**
 * @brief USART1 硬件中断服务函数 (支持接收完整字符串)
 */
void USART1_IRQHandler(void) {
    if (USART1->SR & USART_SR_RXNE) {
        char c = (char)(USART1->DR & 0xFF);
        
        // 当收到回车键 (\r 或 \n) 时，代表一句话发送完毕
        if (c == '\r' || c == '\n') {
            if (rx_index > 0) { 
                rx_buffer[rx_index] = '\0'; 
                
                // 1. 发给电脑终端确认
                debug_println("\r\n👉 收到: %s", rx_buffer);
                
                // 2. 【核心修改】彻底清空 OLED，然后从最左上角 (0,0) 开始只显示这句话
                OLED_Clear();
                OLED_ShowString(0, 0, rx_buffer);          
                
                // 3. 复位索引
                rx_index = 0;
            }
        } 
        // 支持一点简单的退格 (BackSpace/Delete) 保护
        else if (c == '\b' || c == 0x7F) {
            if (rx_index > 0) rx_index--;
        }
        // 普通可见字符存入
        else if (rx_index < RX_BUF_SIZE - 1) {
            rx_buffer[rx_index++] = c;
        }
    }
}

int main(void) {
    // 1. 初始化时钟
    SystemClock_Config();

    // 2. 初始化 LED
    LED_Init();
    
    // 3. 调试器初始化
    Debugger_Init();

    // 4. OLED 初始化
    OLED_Init();

    debug_println("========================================");
    debug_println("  系统就绪！现在请在终端输入任意字符");
    debug_println("  按下回车后，OLED 将清空并只显示你的话");
    debug_println("========================================");

    while (1) {
        // 仅仅翻转 LED 证明单片机没死机
        if (GPIOC->ODR & (1 << 13)) {
            GPIOC->BRR = (1 << 13);
        } else {
            GPIOC->BSRR = (1 << 13);
        }
        
        // 【核心修改】去掉了 while 里每秒狂刷的 debug_println 和 OLED 计时器
        // 这样电脑终端干干净净，再也不会打断你的键盘输入了！
        Delay_ms(1000);
    }
}
