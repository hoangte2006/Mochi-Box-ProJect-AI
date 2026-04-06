# 🍡 MOCHI BOT — ESP32-S3 + ILI9341 + AI Chat

> ESP32-S3 N16R8 | ILI9341 2.8" IPS | SD Card | Groq AI (Free)

---

## 📦 Cài đặt

### 1. Thư viện (tự tải khi build PlatformIO)
- `bodmer/TFT_eSPI @ ^2.5.43`
- `bitbank2/AnimatedGIF @ 2.1.1`
- `bblanchon/ArduinoJson @ ^7.2.0`
- `adafruit/DHT sensor library @ ^1.4.6`

### 2. Groq API Key (MIỄN PHÍ)
1. Vào [console.groq.com](https://console.groq.com) → Đăng ký free
2. Tạo API Key
3. Điền vào `include/config.h`:
   ```cpp
   #define GROQ_API_KEY  "gsk_xxxxxxxxxxxxxxxx"
   ```
4. Model dùng: `llama-3.1-8b-instant` (nhanh nhất, miễn phí)

### 3. WiFi
```cpp
#define WIFI_SSID     "TEN_WIFI"
#define WIFI_PASSWORD "MAT_KHAU"
```

---

## 🔌 Sơ đồ nối dây

### Màn hình ILI9341 2.8"
```
ILI9341   →   ESP32-S3
VCC       →   3.3V
GND       →   GND
MOSI      →   GPIO 13   (TFT_MOSI)
SCLK/SCK  →   GPIO 12   (TFT_SCLK)
MISO      →   GPIO 11   (TFT_MISO, không bắt buộc)
CS        →   GPIO 14   (TFT_CS)
DC/RS     →   GPIO 15   (TFT_DC)
RST       →   GPIO 16   (TFT_RST)
LED/BL    →   GPIO 1    (TFT_BL, qua resistor 100Ω)
```

### SD Card Module (SPI RIÊNG - không chung màn hình!)
```
SD Module  →  ESP32-S3
VCC        →  3.3V
GND        →  GND
MOSI/DI    →  GPIO 10   (SD_MOSI)
MISO/DO    →  GPIO 9    (SD_MISO)
SCK/CLK    →  GPIO 8    (SD_SCK)
CS         →  GPIO 7    (SD_CS)
```
> ⚠️ **Quan trọng**: SD dùng SPI bus HSPI (GPIO 7-10), màn hình dùng FSPI (GPIO 11-16).
> Không chung bus nữa → hết lag khi phát GIF!

### DHT11/22 Sensor (Mode 2)
```
DHT       →  ESP32-S3
VCC       →  3.3V
GND       →  GND
DATA      →  GPIO 2
```

### Nút chuyển Mode
- Dùng nút **BOOT** sẵn có trên board (GPIO 0)
- **Giữ 2 giây** = chuyển Mode 1 ↔ Mode 2

---

## 📁 Chuẩn bị SD Card

Tạo thư mục `/mochi/` trên SD card và đặt các file GIF vào:

```
SD:/
└── mochi/
    ├── idle.gif      ← Đứng yên (bắt buộc)
    ├── listen.gif    ← Đang nghe
    ├── think.gif     ← Đang suy nghĩ
    ├── talk.gif      ← Đang nói
    ├── offline.gif   ← Mode offline
    └── happy.gif     ← Vui (optional)
```

**Khuyến nghị GIF:**
- Kích thước: 100×100 đến 180×180 pixel
- Số màu: 256 (GIF tiêu chuẩn)
- FPS: 10-15 fps
- Dung lượng: < 500KB mỗi file để load nhanh

**Tải mochi GIF miễn phí:**
- [giphy.com](https://giphy.com) → Tìm "mochi cat"
- [tenor.com](https://tenor.com) → Tìm "mochi gif"
- Resize bằng [ezgif.com](https://ezgif.com) → Resize to 150x150

---

## 🎮 Cách dùng

### Mode 1 — Online Chat AI
1. Mở **Serial Monitor** (115200 baud)
2. Gõ tin nhắn → Enter
3. Mochi suy nghĩ (GIF think) → trả lời trên màn hình
4. Tự quay về idle sau 5 giây

### Mode 2 — Offline Sensor
- Tự động vào khi không có WiFi
- Hiện nhiệt độ, độ ẩm từ DHT sensor
- Cập nhật mỗi 3 giây

### Chuyển Mode
- **Giữ nút BOOT 2 giây** → chuyển qua lại

---

## ➕ Thêm Sensor mới (Mode 2)

Mở `include/offline_mode.h`, tìm dòng comment `=== THÊM SENSOR MỚI ===`:

```cpp
// 1. Khai báo biến
float _myPressure = 0;

// 2. Init trong begin()
myBME280.begin(0x76, &Wire);

// 3. Đọc trong readSensors()
_myPressure = myBME280.readPressure() / 100.0;

// 4. Hiện trong drawSensorPanel()
_tft->drawString("Ap suat: " + String(_myPressure, 1) + " hPa", 8, y, 2);
y += 22;
```

---

## 🐛 Troubleshooting

| Vấn đề | Giải pháp |
|--------|-----------|
| Màn hình trắng | Kiểm tra TFT_BL (GPIO 1) có HIGH không, kiểm tra nguồn 3.3V |
| Màu ngược | Đổi `TFT_RGB_ORDER=TFT_RGB` trong platformio.ini |
| GIF không phát | Kiểm tra SD dây nối, kiểm tra thư mục `/mochi/` tồn tại |
| AI không trả lời | Kiểm tra GROQ_API_KEY, kiểm tra WiFi, xem Serial Monitor |
| SD lag | Đảm bảo SD nối RIÊNG GPIO 7-10, không chung màn hình |
| Build lỗi `HSPI` | Nếu lỗi, đổi `SPIClass sdSPI(HSPI)` → `SPIClass sdSPI(SPI3_HOST)` |

---

## 📝 Changelog

- v1.0: Mode 1 (AI Chat) + Mode 2 (Offline Sensor)
- SD tách SPI bus riêng để hết lag
- GIF auto-center trong vùng 240×200px
- Conversation history (4 lượt)
