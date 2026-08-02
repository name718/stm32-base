#include "w5500.h"
#include "spi.h"
#include "debugger.h"

// W5500 公共寄存器块 (Common Register Block) 的控制位 BSB
#define W5500_BSB_COMMON 0x00

/**
 * @brief 简单的粗略延时函数 (内部使用)
 */
static void W5500_Delay_ms(uint32_t ms) {
    for (uint32_t i = 0; i < ms * 8000; i++) {
        __NOP();
    }
}

/**
 * @brief 向 W5500 写入 1 个字节的寄存器
 */
static void W5500_WriteReg(uint16_t addr, uint8_t bsb, uint8_t data) {
    SPI_CS_LOW();
    SPI1_ReadWriteByte(addr >> 8);               // 地址高位
    SPI1_ReadWriteByte(addr & 0xFF);             // 地址低位
    SPI1_ReadWriteByte((bsb << 3) | 0x04);       // 控制字节：VDM 模式 + 写方向
    SPI1_ReadWriteByte(data);                    // 数据
    SPI_CS_HIGH();
}

/**
 * @brief 从 W5500 读取 1 个字节的寄存器
 */
static uint8_t W5500_ReadReg(uint16_t addr, uint8_t bsb) {
    uint8_t data;
    SPI_CS_LOW();
    SPI1_ReadWriteByte(addr >> 8);               // 地址高位
    SPI1_ReadWriteByte(addr & 0xFF);             // 地址低位
    SPI1_ReadWriteByte((bsb << 3) | 0x00);       // 控制字节：VDM 模式 + 读方向
    data = SPI1_ReadWriteByte(0xFF);             // Dummy 字节用于获取数据
    SPI_CS_HIGH();
    return data;
}

/**
 * @brief 连续写入连续地址的寄存器
 */
static void W5500_WriteBuffer(uint16_t addr, uint8_t bsb, uint8_t *pBuf, uint16_t len) {
    SPI_CS_LOW();
    SPI1_ReadWriteByte(addr >> 8);
    SPI1_ReadWriteByte(addr & 0xFF);
    SPI1_ReadWriteByte((bsb << 3) | 0x04);
    for(uint16_t i = 0; i < len; i++) {
        SPI1_ReadWriteByte(pBuf[i]);
    }
    SPI_CS_HIGH();
}

/**
 * @brief 连续读取连续地址的寄存器
 */
static void W5500_ReadBuffer(uint16_t addr, uint8_t bsb, uint8_t *pBuf, uint16_t len) {
    SPI_CS_LOW();
    SPI1_ReadWriteByte(addr >> 8);
    SPI1_ReadWriteByte(addr & 0xFF);
    SPI1_ReadWriteByte((bsb << 3) | 0x00);
    for(uint16_t i = 0; i < len; i++) {
        pBuf[i] = SPI1_ReadWriteByte(0xFF);
    }
    SPI_CS_HIGH();
}

/**
 * @brief 初始化 W5500 网络参数
 */
void W5500_Init(void) {
    // 1. 初始化底层的硬件 SPI1 接口
    SPI1_Init();
    
    // 2. 软件复位 W5500 (向 MR 寄存器写入 0x80)
    W5500_WriteReg(0x0000, W5500_BSB_COMMON, 0x80);
    // W5500 官方要求：死等复位位自动清零
    while (W5500_ReadReg(0x0000, W5500_BSB_COMMON) & 0x80);
    W5500_Delay_ms(100); // 额外等待 PHY 层建立物理连接
    
    // 3. 配置 MAC 地址 (0x0009 寄存器开始的 6 个字节)
    uint8_t mac[6] = {0x00, 0x08, 0xDC, 0x11, 0x22, 0x33}; 
    W5500_WriteBuffer(0x0009, W5500_BSB_COMMON, mac, 6);
    
    // 4. 配置网关 (0x0001) -> 路由器地址 192.168.1.1
    uint8_t gw[4] = {192, 168, 1, 1};
    W5500_WriteBuffer(0x0001, W5500_BSB_COMMON, gw, 4);
    
    // 5. 配置子网掩码 (0x0005) -> 255.255.255.0
    uint8_t sub[4] = {255, 255, 255, 0};
    W5500_WriteBuffer(0x0005, W5500_BSB_COMMON, sub, 4);
    
    // 6. 配置 IP 地址 (0x000F) -> 换成 192.168.1.222 防止之前的 200 冲突
    uint8_t ip[4] = {192, 168, 1, 222};
    W5500_WriteBuffer(0x000F, W5500_BSB_COMMON, ip, 4);
}

/**
 * @brief 打印当前 W5500 硬件里的真实配置 (如果读出来的不是你配置的，说明 SPI 通信或接线有问题)
 */
void W5500_PrintNetworkInfo(void) {
    uint8_t buffer[6];
    
    W5500_ReadBuffer(0x0009, W5500_BSB_COMMON, buffer, 6);
    debug_printf("➡️ MAC 地址: %02X:%02X:%02X:%02X:%02X:%02X\r\n", 
                 buffer[0], buffer[1], buffer[2], buffer[3], buffer[4], buffer[5]);
                 
    W5500_ReadBuffer(0x000F, W5500_BSB_COMMON, buffer, 4);
    debug_printf("➡️ IP 地址:  %d.%d.%d.%d\r\n", 
                 buffer[0], buffer[1], buffer[2], buffer[3]);
                 
    W5500_ReadBuffer(0x0001, W5500_BSB_COMMON, buffer, 4);
    debug_printf("➡️ 网关地址: %d.%d.%d.%d\r\n", 
                 buffer[0], buffer[1], buffer[2], buffer[3]);
}
