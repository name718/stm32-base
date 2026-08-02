#ifndef __SPI_H
#define __SPI_H

#include "stm32f1xx.h"

// SPI1 片选控制宏 (PA4)
#define SPI_CS_LOW()  (GPIOA->BRR = (1 << 4))
#define SPI_CS_HIGH() (GPIOA->BSRR = (1 << 4))

// 纯寄存器初始化 SPI1
void SPI1_Init(void);

// 纯硬件 SPI1 阻塞式读写一字节数据
uint8_t SPI1_ReadWriteByte(uint8_t txData);

#endif /* __SPI_H */
