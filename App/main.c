#include "stm32f1xx.h"
#include "uart.h"
#include "debugger.h"
#include "oled.h"
#include "w5500.h"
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
                
                // 2. 彻底清空 OLED，然后从最左上角 (0,0) 开始只显示这句话
                OLED_Clear();
                OLED_ShowString(0, 0, rx_buffer);          
                
                // 3. 复位索引
                rx_index = 0;
            }
        } 
        // 支持一点简单的退格保护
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
    
    // 5. W5500 以太网初始化
    W5500_Init();

    debug_println("========================================");
    debug_println("  系统就绪！W5500 初始化完成！");
    debug_println("  从硬件读取的网络配置如下：");
    W5500_PrintNetworkInfo();
    debug_println("========================================");
    debug_println("现在你可以在 Mac 终端里尝试运行:");
    debug_println("  ping 192.168.1.222");
    debug_println("如果成功，说明单片机已经接入局域网！");

    // OLED 上也展示一下 IP，方便脱机查看
    OLED_ShowString(0, 0, "HTTP Web Server");
    OLED_ShowString(0, 2, "192.168.1.222");
    OLED_ShowString(0, 4, "Port: 80");

    while (1) {
        // 轮询 TCP Server 的底层状态机，它会全速运行处理网络包！
        W5500_RunTCPServer();
        
        // 降低 LED 翻转频率，不要写死等待，防止阻塞网络
        static uint32_t timer = 0;
        if (timer++ > 800000) {
            if (GPIOC->ODR & (1 << 13)) {
                GPIOC->BRR = (1 << 13);
            } else {
                GPIOC->BSRR = (1 << 13);
            }
            timer = 0;
        }
    }
}
