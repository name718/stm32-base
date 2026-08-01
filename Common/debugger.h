#ifndef __DEBUGGER_H
#define __DEBUGGER_H

#include <stdio.h>

// 利用 GCC 内置函数，在编译期或运行期提取干净的文件名（去掉前面的路径）
#define FILE_NAME (__builtin_strrchr(__FILE__, '/') ? __builtin_strrchr(__FILE__, '/') + 1 : __FILE__)

// 打印不换行
#define debug_printf(format, ...) printf("[%s:%d] " format, FILE_NAME, __LINE__, ##__VA_ARGS__)

// 打印并自动换行
#define debug_println(format, ...) printf("[%s:%d] " format "\r\n", FILE_NAME, __LINE__, ##__VA_ARGS__)

void Debugger_Init(void);

#endif /* __DEBUGGER_H */
