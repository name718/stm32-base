#include "i2c.h"

/**
 * @brief I2C1 纯寄存器初始化 (400kHz 快速模式)
 *        硬件引脚：PB6 -> SCL, PB7 -> SDA
 */
void I2C_Init(void) {
    // 1. 开启 GPIOB 和 I2C1 时钟
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;

    // 2. 配置 PB6(SCL) 和 PB7(SDA) 为复用开漏输出 (50MHz)
    // CRH/CRL 寄存器中，CNF=11(复用开漏), MODE=11(50MHz) -> 0xF
    GPIOB->CRL &= ~(0xFF << 24); // 清空 PB6(位24-27) 和 PB7(位28-31)
    GPIOB->CRL |= (0xFF << 24);

    // 3. 软件复位 I2C1，清除之前可能的错误状态
    I2C1->CR1 |= I2C_CR1_SWRST;
    I2C1->CR1 &= ~I2C_CR1_SWRST;

    // 4. 配置 I2C 时钟
    // APB1 总线时钟为 36MHz (在 main.c 中设置的)
    I2C1->CR2 = 36; 
    
    // 配置为 400kHz 快速模式 (Fast Mode)
    // CCR = PCLK1 / (3 * 400kHz) = 36MHz / 1.2MHz = 30 (0x1E)
    I2C1->CCR = I2C_CCR_FS | 30; 
    // 快速模式最大上升时间 300ns -> (300ns / (1/36MHz)) + 1 ≈ 11
    I2C1->TRISE = 11;

    // 5. 使能 I2C1 外设
    I2C1->CR1 |= I2C_CR1_PE;
}

/**
 * @brief I2C 阻塞发送数据
 * @param dev_addr 从机设备地址 (8位，包含读写位，例如 OLED 是 0x78)
 * @param mem_addr 寄存器地址或控制字节 (例如 OLED 的 0x00 表示命令，0x40 表示数据)
 * @param data     要发送的数据数组指针
 * @param len      要发送的长度
 */
void I2C_WriteBytes(uint8_t dev_addr, uint8_t mem_addr, uint8_t *data, uint16_t len) {
    // 1. 等待总线空闲
    while(I2C1->SR2 & I2C_SR2_BUSY);

    // 2. 生成 START 信号并等待完成
    I2C1->CR1 |= I2C_CR1_START;
    while(!(I2C1->SR1 & I2C_SR1_SB));

    // 3. 发送设备地址 (写方向)，并等待应答
    I2C1->DR = dev_addr;
    while(!(I2C1->SR1 & I2C_SR1_ADDR));
    (void)I2C1->SR2; // 读取 SR2 清除 ADDR 标志

    // 4. 发送目标寄存器地址 / 控制字节，等待 TXE
    I2C1->DR = mem_addr;
    while(!(I2C1->SR1 & I2C_SR1_TXE));

    // 5. 循环发送核心数据
    for(uint16_t i = 0; i < len; i++) {
        I2C1->DR = data[i];
        while(!(I2C1->SR1 & I2C_SR1_TXE));
    }

    // 6. 等待字节物理发送完成 (BTF标志)
    while(!(I2C1->SR1 & I2C_SR1_BTF));

    // 7. 生成 STOP 信号释放总线
    I2C1->CR1 |= I2C_CR1_STOP;
}
