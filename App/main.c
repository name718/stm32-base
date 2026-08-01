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

int main(void) {
    // 1. 初始化时钟
    SystemClock_Config();

    // 2. 初始化 LED
    LED_Init();
    
    // 3. 调试器初始化 (内部会自动初始化 UART)
    Debugger_Init();

    // 4. OLED 初始化
    OLED_Init();

    debug_println("========================================");
    debug_println("  STM32F103C8T6 纯寄存器基础工程启动!  ");
    debug_println("  I2C 硬件 OLED 驱动已加载完成。");
    debug_println("========================================");

    // 在 OLED 屏幕上打印初始文字
    OLED_ShowString(0, 0, "STM32 Register");
    OLED_ShowString(0, 2, "Hardware I2C");
    OLED_ShowString(0, 4, "OLED Ready!");

    int count = 0;
    while (1) {
        // 翻转 PC13
        if (GPIOC->ODR & (1 << 13)) {
            GPIOC->BRR = (1 << 13);
        } else {
            GPIOC->BSRR = (1 << 13);
        }
        
        // OLED 动态刷新计数器 (这里把数字转成字符)
        char buf[16];
        sprintf(buf, "Count: %d", count++);
        OLED_ShowString(0, 6, buf);

        debug_println("LED 状态已翻转... Count: %d", count);
        Delay_ms(1000);
    }
}
