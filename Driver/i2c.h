#ifndef __I2C_H
#define __I2C_H

#include "stm32f1xx.h"

// I2C1 初始化 (PB6 = SCL, PB7 = SDA)
void I2C_Init(void);

// I2C 硬件发送数据包 (支持发送给 OLED 等设备)
void I2C_WriteBytes(uint8_t dev_addr, uint8_t mem_addr, uint8_t *data, uint16_t len);

#endif /* __I2C_H */
