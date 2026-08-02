#include "spi.h"

/**
 * @brief SPI1 纯寄存器初始化 (用于 W5500 通信)
 *        PA4 -> CS (软件推挽输出控制)
 *        PA5 -> SCK (复用推挽输出)
 *        PA6 -> MISO (浮空输入)
 *        PA7 -> MOSI (复用推挽输出)
 */
void SPI1_Init(void) {
    // 1. 开启 GPIOA 和 SPI1 时钟
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_SPI1EN;

    // 2. 配置 GPIO 模式
    // PA4: 通用推挽输出 50MHz -> CNF=00, MODE=11 (0x3)
    // PA5: 复用推挽输出 50MHz -> CNF=10, MODE=11 (0xB)
    // PA6: 浮空输入模式        -> CNF=01, MODE=00 (0x4)
    // PA7: 复用推挽输出 50MHz -> CNF=10, MODE=11 (0xB)
    
    // 清除 PA4-PA7 现有配置 (位16~31)
    GPIOA->CRL &= ~(0xFFFF << 16); 
    // 写入新配置 0xB4B3
    GPIOA->CRL |= (0xB4B3 << 16);
    
    // 默认片选拉高 (不选中 W5500)
    SPI_CS_HIGH();

    // 3. 配置 SPI1 核心寄存器
    // MSTR = 1 (主模式)
    // BR = 001 (fPCLK/4 = 72MHz/4 = 18MHz) W5500 最高支持 80MHz，18MHz 既快又稳定
    // CPOL = 0, CPHA = 0 (SPI 模式 0，空闲时钟低电平，第一个边沿采样)
    // SSM = 1, SSI = 1 (软件管理 NSS，用我们的 GPIO 宏控制 CS)
    SPI1->CR1 = SPI_CR1_MSTR | SPI_CR1_BR_0 | SPI_CR1_SSM | SPI_CR1_SSI;
    
    // 4. 使能 SPI1
    SPI1->CR1 |= SPI_CR1_SPE;
}

/**
 * @brief 通过硬件 SPI 发送并接收一个字节
 *        (SPI 是全双工的移位寄存器，发一个字节的同时必然会收一个字节)
 */
uint8_t SPI1_ReadWriteByte(uint8_t txData) {
    // 1. 等待发送缓冲区空 (TXE)
    while (!(SPI1->SR & SPI_SR_TXE));
    
    // 2. 写入数据到 DR (自动触发时钟和数据移位)
    SPI1->DR = txData;
    
    // 3. 等待接收缓冲区非空 (RXNE)，说明 8 个时钟打完了，数据收到了
    while (!(SPI1->SR & SPI_SR_RXNE));
    
    // 4. 读取收到的数据
    return (uint8_t)(SPI1->DR);
}
