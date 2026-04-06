#pragma once

// ============================================================
//  WiFi
// ============================================================
#define WIFI_SSID         "Huynh Nguyen Thanh Linh"
#define WIFI_PASSWORD     "huynhlinh190501*"
#define WIFI_TIMEOUT_MS   12000 

// ============================================================
//  AI - Groq
// ============================================================
#define GROQ_API_KEY      "YOUR_API_KEY_HERE"
#define GROQ_MODEL        "llama-3.1-8b-instant"
#define GROQ_HOST         "api.groq.com"
#define GROQ_PORT         443
#define AI_MAX_TOKENS     150
#define AI_SYSTEM_PROMPT  "Bạn là Mochi, một trợ lý AI nhỏ dễ thương trên ESP32. Trả lời ngắn gọn, vui vẻ, bằng tiếng Việt. Tối đa 2 câu."

// ============================================================
//  Hệ thống Chân (PINOUT) - Đã tối ưu
// ============================================================

// 1. Màn hình ILI9341
#define TFT_BL            1    
#define TFT_MISO          11
#define TFT_SCLK          12
#define TFT_MOSI          13
#define TFT_CS            14
#define TFT_DC            15
#define TFT_RST           16

// 2. Loa MAX98357A (I2S)
#define I2S_DIN_PIN       2    
#define I2S_LRC_PIN       17   
#define I2S_BCLK_PIN      41   

// 3. Cảm biến DHT11
#define DHT_PIN           4    
#define DHT_TYPE          DHT11

// 4. SD Card (SPI3)
#define SD_CS_PIN         7
#define SD_SCK_PIN        8
#define SD_MISO_PIN       9
#define SD_MOSI_PIN       10
#define SD_SPI_FREQ       20000000

// 5. Nút bấm
#define BOOT_BTN_PIN      0

// ============================================================
//  Cấu hình Giao diện (QUAN TRỌNG - THÊM VÀO ĐỂ HẾT LỖI)
// ============================================================
#define GIF_IDLE      "/mochi/idle.gif"
#define GIF_LISTEN    "/mochi/listen.gif"
#define GIF_THINK     "/mochi/think.gif"
#define GIF_TALK      "/mochi/talk.gif"
#define GIF_OFFLINE   "/mochi/offline.gif"

#define SCREEN_W      240
#define SCREEN_H      320
#define GIF_AREA_Y    0      // <--- THÊM DÒNG NÀY (Lỗi GIF_AREA_Y not declared)
#define GIF_AREA_H    200    // <--- THÊM DÒNG NÀY (Lỗi GIF_AREA_H not declared)
#define TEXT_AREA_Y   200
#define TEXT_AREA_H   120

#define COL_BG        0x0000
#define COL_TEXT      0xFFFF
#define COL_ACCENT    0xFD20
#define COL_GREEN     0x07E0
#define COL_RED       0xF800
#define COL_GRAY      0x7BEF // <--- THÊM DÒNG NÀY (Lỗi COL_GRAY not declared)

#define BTN_HOLD_MS      2000
#define SENSOR_UPDATE_MS 3000
#define CHAT_TIMEOUT_MS  20000

// Thêm vào config.h (thay thế phần voice cũ):

#define GPIO_VOICE_BCLK    41
#define GPIO_VOICE_LRC     17
#define GPIO_VOICE_DOUT    2

#define VOICE_TIMEOUT_MS   25000 // 25s timeout

#define VOICE_VOLUME    15    // 0-21

#define FPT_API_KEY   "f7vdtl397vPEqsRPqo4f3xDSLzrFxyJM"  // key từ fpt.ai
#define VOICE_GAIN    1.0   // tăng từ 0.3 lên 1.0