#pragma once
#include <DHT.h>
#include <TFT_eSPI.h>
#include "config.h"
#include "mochi_audio.h" // Nhập "thanh quản" vào đây

class OfflineMode {
public:
    void begin(TFT_eSPI* tft) {
        _tft = tft;
        _dht.begin();
        Serial.println("[OFFLINE] Cảm biến sẵn sàng");
    }

    void update() {
        unsigned long now = millis();
        
        // 1. Cập nhật chỉ số lên màn hình (mỗi 3 giây theo config)
        if (now - _lastUpdate >= SENSOR_UPDATE_MS) {
            _lastUpdate = now;
            readSensors();
            drawSensorPanel();
        }

        // 2. PHÁT TIẾNG: Cứ mỗi 60 giây thì Mochi "alo" một lần
        // Ní có thể đổi 60000 thành thời gian ní thích (ms)
        if (now - _lastVoiceUpdate >= 60000) { 
            _lastVoiceUpdate = now;
            speakStatus();
        }
    }

    void drawSensorPanel() {
        if (!_tft) return;
        _tft->fillRect(0, TEXT_AREA_Y, SCREEN_W, TEXT_AREA_H, COL_BG);
        _tft->setTextColor(COL_ACCENT);
        _tft->setTextDatum(TL_DATUM);
        _tft->drawString("[ MODE OFFLINE ]", 5, TEXT_AREA_Y + 5, 2);
        _tft->drawFastHLine(0, TEXT_AREA_Y + 22, SCREEN_W, COL_GRAY);

        int y = TEXT_AREA_Y + 28;
        if (!isnan(_temperature)) {
            _tft->setTextColor(COL_TEXT);
            _tft->drawString("Nhiet do:", 8, y, 2);
            _tft->setTextColor(COL_ACCENT);
            _tft->drawString(String(_temperature, 1) + " *C", 110, y, 2);
        }
        y += 22;
        if (!isnan(_humidity)) {
            _tft->setTextColor(COL_TEXT);
            _tft->drawString("Do am:", 8, y, 2);
            _tft->setTextColor(0x07FF); 
            _tft->drawString(String(_humidity, 0) + " %", 110, y, 2);
        }
    }

private:
    TFT_eSPI* _tft = nullptr;
    DHT _dht = DHT(DHT_PIN, DHT_TYPE);
    unsigned long _lastUpdate = 0;
    unsigned long _lastVoiceUpdate = 0; // Đồng hồ riêng cho giọng nói

    float _temperature = NAN;
    float _humidity = NAN;

    void readSensors() {
        float t = _dht.readTemperature();
        float h = _dht.readHumidity();
        if (!isnan(t)) _temperature = t;
        if (!isnan(h)) _humidity = h;
        Serial.printf("[SENSOR] T=%.1f°C H=%.0f%%\n", _temperature, _humidity);
    }

    // --- HÀM CHO MOCHI NÓI ---
    void speakStatus() {
        if (isnan(_temperature) || isnan(_humidity)) return;

        // Tạo câu nói tự nhiên cho Mochi
        String report = "Báo cáo ní Linh! Nhiệt độ hiện tại là " + String(_temperature, 1) + 
                        " độ C. Độ ẩm là " + String(_humidity, 0) + " phần trăm. ";
        
        // Nếu nóng quá thì Mochi than vãn tí cho vui
        if (_temperature > 32.0) {
            report += "Trời ơi nóng quá ní ơi, bật quạt cho Mochi với!";
        } else {
            report += "Thời tiết mát mẻ, làm tí cafe không ní?";
        }

        Serial.println("[OFFLINE] Mochi đang báo cáo bằng giọng nói...");
        playMochiVoice(report); 
    }
};