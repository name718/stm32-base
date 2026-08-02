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
 * @brief 打印当前 W5500 硬件里的真实配置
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

#include <string.h>
#include "oled.h"

// -------------------------------------------------------------
// HTTP Server 纯硬件寄存器轮询逻辑 (基于 Socket 0)
// -------------------------------------------------------------
#define W5500_BSB_S0_REG 0x01
#define W5500_BSB_S0_TX  0x02
#define W5500_BSB_S0_RX  0x03

/**
 * @brief 简单的 URL 解码函数 (处理浏览器发来的 %20 空格和中文)
 */
static void urldecode(char *dst, const char *src) {
    while (*src) {
        if (*src == '%' && src[1] && src[2]) {
            int h = (src[1] > '9') ? (src[1] & 0xDF) - 'A' + 10 : src[1] - '0';
            int l = (src[2] > '9') ? (src[2] & 0xDF) - 'A' + 10 : src[2] - '0';
            *dst++ = (h << 4) | l;
            src += 3;
        } else if (*src == '+') {
            *dst++ = ' ';
            src++;
        } else {
            *dst++ = *src++;
        }
    }
    *dst = '\0';
}

/**
 * @brief 纯硬件 HTTP Web Server (运行在 Socket 0)
 */
void W5500_RunTCPServer(void) {
    uint8_t sr = W5500_ReadReg(0x0003, W5500_BSB_S0_REG); 
    
    switch (sr) {
        case 0x00: // SOCK_CLOSED
            // 1. 设置为 TCP 模式
            W5500_WriteReg(0x0000, W5500_BSB_S0_REG, 0x01);
            // 2. 绑定 HTTP 默认端口 80 (0x0050)
            W5500_WriteReg(0x0004, W5500_BSB_S0_REG, 0x00);
            W5500_WriteReg(0x0005, W5500_BSB_S0_REG, 0x50);
            // 3. 执行 OPEN 命令
            W5500_WriteReg(0x0001, W5500_BSB_S0_REG, 0x01);
            while (W5500_ReadReg(0x0001, W5500_BSB_S0_REG)); 
            debug_println("🌐 Web Server: 初始化在端口 80");
            break;
            
        case 0x13: // SOCK_INIT
            W5500_WriteReg(0x0001, W5500_BSB_S0_REG, 0x02); // LISTEN
            while (W5500_ReadReg(0x0001, W5500_BSB_S0_REG));
            OLED_ShowString(0, 6, "Web: Listening ");
            break;
            
        case 0x17: // SOCK_ESTABLISHED (浏览器连进来了)
            if (W5500_ReadReg(0x0002, W5500_BSB_S0_REG) & 0x01) { // 刚连上
                W5500_WriteReg(0x0002, W5500_BSB_S0_REG, 0x01); // 清标志
                OLED_ShowString(0, 6, "Web: Connected ");
            }
            
            uint16_t rsr = (W5500_ReadReg(0x0026, W5500_BSB_S0_REG) << 8) | 
                            W5500_ReadReg(0x0027, W5500_BSB_S0_REG);
            if (rsr > 0) {
                uint16_t rd = (W5500_ReadReg(0x0028, W5500_BSB_S0_REG) << 8) | 
                               W5500_ReadReg(0x0029, W5500_BSB_S0_REG);
                
                uint8_t rx_buf[256]; // 读取浏览器请求头 (读前 255 字节足够判断了)
                uint16_t read_len = (rsr > 255) ? 255 : rsr;
                
                W5500_ReadBuffer(rd, W5500_BSB_S0_RX, rx_buf, read_len);
                rx_buf[read_len] = '\0';
                
                // 必须要通知硬件我们读完了，因为 HTTP 会关闭连接，要早点释放缓冲区
                rd += rsr; // 直接丢弃超出的数据，反正我们只要第一行
                W5500_WriteReg(0x0028, W5500_BSB_S0_REG, rd >> 8);
                W5500_WriteReg(0x0029, W5500_BSB_S0_REG, rd & 0xFF);
                W5500_WriteReg(0x0001, W5500_BSB_S0_REG, 0x40); // RECV 命令
                while (W5500_ReadReg(0x0001, W5500_BSB_S0_REG));
                
                // ---- 开始处理 HTTP 路由 ----
                uint16_t wr = (W5500_ReadReg(0x0024, W5500_BSB_S0_REG) << 8) | W5500_ReadReg(0x0025, W5500_BSB_S0_REG);
                
                // 提取首行请求
                char *first_line_end = strchr((char*)rx_buf, '\r');
                if (first_line_end) *first_line_end = '\0';
                debug_println("🌐 Web 请求: %s", rx_buf);
                
                // 1. 访问主页 GET /
                if (strncmp((char*)rx_buf, "GET / ", 6) == 0) {
                    const char *html = 
                        "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nConnection: close\r\n\r\n"
                        "<!DOCTYPE html><html><head><title>STM32 控制台</title>"
                        "<meta name='viewport' content='width=device-width, initial-scale=1'>"
                        "<style>"
                        "body{font-family:sans-serif; text-align:center; margin-top:50px; background:#121212; color:#fff;}"
                        "button{padding:15px 30px; font-size:18px; margin:10px; cursor:pointer; border-radius:8px; border:none; background:#4CAF50; color:white; transition:0.3s;}"
                        "button:active{transform:scale(0.95);}"
                        "input{padding:15px; font-size:18px; border-radius:8px; border:none; width:60%; margin-bottom:10px; outline:none; text-align:center;}"
                        "</style>"
                        "</head><body>"
                        "<h1>💻 STM32 Web Server 极致体验</h1>"
                        "<p>纯寄存器 + 硬件 TCP/IP 协议栈驱动</p><hr><br>"
                        "<button onclick=\"fetch('/api/led/on')\">点亮单片机 LED</button>"
                        "<button onclick=\"fetch('/api/led/off')\" style='background:#f44336;'>熄灭单片机 LED</button><br><br><br>"
                        "<input type='text' id='msg' placeholder='在此输入要在 OLED 显示的文字'>"
                        "<br><button onclick=\"sendMsg()\" style='background:#2196F3;'>发射弹幕到 OLED 屏幕</button>"
                        "<script>"
                        "function sendMsg() {"
                        "  let text = document.getElementById('msg').value;"
                        "  if(text) fetch('/api/msg/' + encodeURIComponent(text));"
                        "  document.getElementById('msg').value = '';"
                        "}"
                        "</script>"
                        "</body></html>";
                    W5500_WriteBuffer(wr, W5500_BSB_S0_TX, (uint8_t*)html, strlen(html));
                    wr += strlen(html);
                }
                // 2. API: 开灯
                else if (strncmp((char*)rx_buf, "GET /api/led/on", 15) == 0) {
                    GPIOC->BRR = (1 << 13); // LED 亮
                    const char *res = "HTTP/1.1 200 OK\r\nConnection: close\r\n\r\nON";
                    W5500_WriteBuffer(wr, W5500_BSB_S0_TX, (uint8_t*)res, strlen(res));
                    wr += strlen(res);
                }
                // 3. API: 关灯
                else if (strncmp((char*)rx_buf, "GET /api/led/off", 16) == 0) {
                    GPIOC->BSRR = (1 << 13); // LED 灭
                    const char *res = "HTTP/1.1 200 OK\r\nConnection: close\r\n\r\nOFF";
                    W5500_WriteBuffer(wr, W5500_BSB_S0_TX, (uint8_t*)res, strlen(res));
                    wr += strlen(res);
                }
                // 4. API: 发送 OLED 弹幕
                else if (strncmp((char*)rx_buf, "GET /api/msg/", 13) == 0) {
                    char *msg_start = (char*)rx_buf + 13;
                    char *msg_end = strchr(msg_start, ' '); // 找到 HTTP 协议的空格
                    if (msg_end) *msg_end = '\0';
                    
                    // URL 解码
                    char decoded_msg[128];
                    urldecode(decoded_msg, msg_start);
                    
                    // 显示到 OLED
                    OLED_Clear();
                    OLED_ShowString(0, 0, "Web Message:");
                    OLED_ShowString(0, 2, decoded_msg);
                    
                    const char *res = "HTTP/1.1 200 OK\r\nConnection: close\r\n\r\nMSG_OK";
                    W5500_WriteBuffer(wr, W5500_BSB_S0_TX, (uint8_t*)res, strlen(res));
                    wr += strlen(res);
                }
                // 其他请求 (例如 favicon.ico)，直接返回 404
                else {
                    const char *res = "HTTP/1.1 404 Not Found\r\nConnection: close\r\n\r\n";
                    W5500_WriteBuffer(wr, W5500_BSB_S0_TX, (uint8_t*)res, strlen(res));
                    wr += strlen(res);
                }
                
                // 执行最终的发送
                W5500_WriteReg(0x0024, W5500_BSB_S0_REG, wr >> 8);
                W5500_WriteReg(0x0025, W5500_BSB_S0_REG, wr & 0xFF);
                W5500_WriteReg(0x0001, W5500_BSB_S0_REG, 0x20); // SEND 命令
                while (W5500_ReadReg(0x0001, W5500_BSB_S0_REG)); // 等待芯片接受命令
                
                // 【核心修复】：必须等待硬件把数据真的发到网线上，才能断开连接！
                // 否则浏览器收不到数据连接就被掐断了 (ERR_EMPTY_RESPONSE)
                while (1) {
                    uint8_t ir = W5500_ReadReg(0x0002, W5500_BSB_S0_REG);
                    if (ir & 0x10) { // 发送成功 (SEND_OK)
                        W5500_WriteReg(0x0002, W5500_BSB_S0_REG, 0x10); // 清标志
                        break;
                    }
                    if (ir & 0x08) { // 超时 (TIMEOUT)
                        W5500_WriteReg(0x0002, W5500_BSB_S0_REG, 0x08);
                        break;
                    }
                    if (W5500_ReadReg(0x0003, W5500_BSB_S0_REG) == 0x00) { // 连接意外断开
                        break;
                    }
                }
                
                // HTTP 是短连接，确保数据发送完毕后，优雅断开
                W5500_WriteReg(0x0001, W5500_BSB_S0_REG, 0x08); // DISCON
                while (W5500_ReadReg(0x0001, W5500_BSB_S0_REG));
            }
            break;
            
        case 0x1C: // SOCK_CLOSE_WAIT (极其罕见，因为我们在发完数据后就主动 DISCON 了)
            W5500_WriteReg(0x0001, W5500_BSB_S0_REG, 0x08); // DISCON
            while (W5500_ReadReg(0x0001, W5500_BSB_S0_REG));
            OLED_ShowString(0, 6, "Web: Disconnect");
            break;
    }
}
