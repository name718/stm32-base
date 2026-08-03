#ifndef __W5500_H
#define __W5500_H

#include "stm32f1xx.h"

// W5500 初始化 (配置 MAC, IP, 掩码, 网关)
// 该函数内部会自动调用 SPI1_Init()
void W5500_Init(void);

// 调试用：读取并打印当前芯片里配置的 IP 信息
void W5500_PrintNetworkInfo(void);

// 核心：运行 TCP Server，需在主循环中不断轮询调用
void W5500_RunTCPServer(void);

#endif /* __W5500_H */
