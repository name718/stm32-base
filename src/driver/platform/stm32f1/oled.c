#include "oled.h"
#include "i2c.h"
#include "font.h"

#define OLED_ADDR 0x78 // 默认 7 位地址 0x3C << 1

/**
 * @brief 向 OLED 发送命令
 */
static void OLED_WriteCmd(uint8_t cmd) {
    I2C_WriteBytes(OLED_ADDR, 0x00, &cmd, 1);
}

/**
 * @brief 向 OLED 发送显存数据
 */
static void OLED_WriteData(uint8_t data) {
    I2C_WriteBytes(OLED_ADDR, 0x40, &data, 1);
}

/**
 * @brief 初始化 SSD1306 OLED (128x64 默认参数)
 */
void OLED_Init(void) {
    // 依赖于硬件 I2C 初始化
    I2C_Init();

    // 延时等待 OLED 上电稳定
    for (volatile int i = 0; i < 800000; i++); 

    uint8_t init_cmds[] = {
        0xAE, // 关闭显示
        0xD5, 0x80, // 设置时钟分频
        0xA8, 0x3F, // 设置多路复用率 (64行)
        0xD3, 0x00, // 设置显示偏移
        0x40,       // 设置起始行
        0x8D, 0x14, // 启用电荷泵
        0x20, 0x02, // 寻址模式 (页寻址)
        0xA1,       // 段重映射
        0xC8,       // COM 扫描方向
        0xDA, 0x12, // COM 硬件引脚配置
        0x81, 0xCF, // 对比度
        0xD9, 0xF1, // 预充电周期
        0xDB, 0x40, // VCOMH 电压
        0xA4,       // 恢复 RAM 内容显示
        0xA6,       // 正常显示 (非反色)
        0xAF        // 打开显示
    };

    for (int i = 0; i < sizeof(init_cmds); i++) {
        OLED_WriteCmd(init_cmds[i]);
    }
    
    OLED_Clear();
}

/**
 * @brief 设置光标位置
 * @param x 列 (0-127)
 * @param y 页 (0-7)
 */
void OLED_SetPos(uint8_t x, uint8_t y) {
    OLED_WriteCmd(0xB0 + y);
    OLED_WriteCmd(((x & 0xF0) >> 4) | 0x10);
    OLED_WriteCmd((x & 0x0F) | 0x01);
}

/**
 * @brief 清除全屏
 */
void OLED_Clear(void) {
    for (uint8_t i = 0; i < 8; i++) {
        OLED_WriteCmd(0xB0 + i);
        OLED_WriteCmd(0x00);
        OLED_WriteCmd(0x10);
        for (uint8_t n = 0; n < 128; n++) {
            OLED_WriteData(0);
        }
    }
}

/**
 * @brief 显示单个 8x16 字符
 */
void OLED_ShowChar(uint8_t x, uint8_t y, char chr) {
    uint8_t c = chr - ' '; // 获取字符在字库中的偏移量
    if (x > 120) { x = 0; y += 2; } // 换行保护
    
    OLED_SetPos(x, y);
    for (uint8_t i = 0; i < 8; i++) {
        OLED_WriteData(oled_font_8x16[c * 16 + i]);
    }
    
    OLED_SetPos(x, y + 1);
    for (uint8_t i = 0; i < 8; i++) {
        OLED_WriteData(oled_font_8x16[c * 16 + i + 8]);
    }
}

/**
 * @brief 显示字符串 (8x16)
 */
void OLED_ShowString(uint8_t x, uint8_t y, char *str) {
    while (*str != '\0') {
        OLED_ShowChar(x, y, *str);
        x += 8;
        if (x > 120) { x = 0; y += 2; }
        str++;
    }
}
