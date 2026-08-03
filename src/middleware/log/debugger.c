#include "debugger.h"
#include "uart.h"

/**
 * @brief 调试器初始化
 *        目前系统的底层打印依赖于 UART_Init，这里作为统一的调试组件入口
 */
void Debugger_Init(void) {
    // 默认使用 115200 波特率初始化串口
    UART_Init(115200);
}
