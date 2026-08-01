#include "uart.h"

/**
 * @brief 串口初始化 (使用纯寄存器配置 USART1)
 * @param baudrate 目标波特率
 */
void UART_Init(uint32_t baudrate) {
    // 1. 开启 GPIOA 和 USART1 的外设时钟
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_USART1EN;

    // 2. 配置引脚 (USART1 默认引脚为 PA9, PA10)
    // PA9 (TX): 复用推挽输出 (50MHz) -> CNF=10, MODE=11 (0xB)
    // PA10 (RX): 浮空输入 -> CNF=01, MODE=00 (0x4)
    GPIOA->CRH &= ~(0xFF << 4); // 清空 PA9, PA10 原有配置
    GPIOA->CRH |= (0x0B << 4);  // 配置 PA9
    GPIOA->CRH |= (0x04 << 8);  // 配置 PA10

    // 3. 配置波特率
    // 假设当前挂载 USART1 的 APB2 总线时钟为 72MHz
    uint32_t pclk2 = 72000000;
    USART1->BRR = pclk2 / baudrate;

    // 4. 启用 USART1 发送(TE), 接收(RE) 和串口本身(UE)
    USART1->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;

    // 5. 开启接收缓冲区非空中断 (RXNEIE)
    USART1->CR1 |= USART_CR1_RXNEIE;
    // 在 NVIC (嵌套向量中断控制器) 中使能 USART1 中断，这样收到数据就会打断主循环
    NVIC_EnableIRQ(USART1_IRQn);
}

/**
 * @brief 发送单个字符
 */
void UART_SendChar(char c) {
    // 循环等待发送数据寄存器空 (TXE 标志位为 1)
    while (!(USART1->SR & USART_SR_TXE));
    // 写入数据
    USART1->DR = (c & 0xFF);
}

/**
 * @brief GCC 底层 printf 钩子函数重定向
 */
#ifdef __GNUC__
int _write(int file, char *ptr, int len) {
    for (int i = 0; i < len; i++) {
        UART_SendChar(ptr[i]);
    }
    return len;
}
#endif
