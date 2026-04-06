#pragma once
// ================================================================
//  MOCHI_AUDIO.H — TTS qua loa I2S dùng ESP8266Audio
//
//  FIX heap_caps_free crash:
//  Nguyên nhân thật: delete objects sai thứ tự, hoặc delete
//  pointer chưa được new (nullptr / stack variable).
//
//  Thứ tự đúng BẮT BUỘC:
//    1. generator->stop()
//    2. delete generator  → nullptr
//    3. delete source     → nullptr
//    4. delete out        → nullptr  (CUỐI CÙNG)
//
//  Nối MAX98357A:
//    BCLK → GPIO_VOICE_BCLK  (config.h)
//    LRC  → GPIO_VOICE_LRC
//    DIN  → GPIO_VOICE_DOUT
// ================================================================
#include <Arduino.h>
#include <WiFi.h>
#include <AudioGeneratorMP3.h>
#include <AudioFileSourceHTTPStream.h>
#include <AudioFileSourceBuffer.h>
#include <AudioOutputI2S.h>
#include "config.h"

class MochiAudio {
public:

    void begin() {
        // Khởi tạo I2S output 1 lần duy nhất trong suốt runtime
        // KHÔNG bao giờ delete _out trừ khi destructor
        _out = new AudioOutputI2S();
        _out->SetPinout(GPIO_VOICE_BCLK, GPIO_VOICE_LRC, GPIO_VOICE_DOUT);
        _out->SetGain(VOICE_GAIN);
        _out->SetOutputModeMono(true);
        _initialized = true;
        Serial.printf("[VOICE] I2S OK — BCLK=%d LRC=%d DOUT=%d\n",
                      GPIO_VOICE_BCLK, GPIO_VOICE_LRC, GPIO_VOICE_DOUT);
    }

    // ----------------------------------------------------------------
    //  Phát TTS — gọi 1 lần khi có text mới
    // ----------------------------------------------------------------
    bool speak(const String& text) {
        if (!_initialized || !_out) {
            Serial.println("[VOICE] Chưa gọi begin()!");
            return false;
        }
        if (WiFi.status() != WL_CONNECTED) {
            Serial.println("[VOICE] Cần WiFi");
            return false;
        }
        if (text.length() == 0) return false;

        // Dọn dẹp stream cũ trước (nếu có) — ĐÚNG THỨ TỰ
        cleanupStream();

        // Tạo URL Google TTS
        String url = "http://translate.google.com/translate_tts?ie=UTF-8&client=tw-ob&tl=vi&q="
                     + urlEncode(text.substring(0, 200));

        Serial.printf("[VOICE] TTS: %s\n", text.substring(0, 50).c_str());

        // Tạo objects theo thứ tự: source → buffer → generator
        _http = new AudioFileSourceHTTPStream(url.c_str());
        if (!_http || !_http->isOpen()) {
            Serial.println("[VOICE] Lỗi mở HTTP stream");
            cleanupStream();
            return false;
        }

        _buff = new AudioFileSourceBuffer(_http, 4096);
        _mp3  = new AudioGeneratorMP3();

        if (!_mp3->begin(_buff, _out)) {
            Serial.println("[VOICE] Lỗi bắt đầu MP3");
            cleanupStream();
            return false;
        }

        _speaking  = true;
        _startedAt = millis();
        Serial.println("[VOICE] Đang phát...");
        return true;
    }

    // ----------------------------------------------------------------
    //  Gọi trong loop() mỗi iteration
    // ----------------------------------------------------------------
    bool update() {
        if (!_speaking || !_mp3) return false;

        if (_mp3->isRunning()) {
            if (!_mp3->loop()) {
                // MP3 tự báo xong
                Serial.println("[VOICE] Phát xong");
                cleanupStream();
                return false;
            }
        } else {
            Serial.println("[VOICE] Generator dừng");
            cleanupStream();
            return false;
        }

        // Timeout an toàn
        if (millis() - _startedAt > VOICE_TIMEOUT_MS) {
            Serial.println("[VOICE] Timeout");
            cleanupStream();
            return false;
        }

        return true;
    }

    void stop() {
        cleanupStream();
    }

    bool isSpeaking() {
        return _speaking && _mp3 != nullptr && _mp3->isRunning();
    }

private:
    // _out giữ suốt runtime — KHÔNG xóa giữa chừng
    AudioOutputI2S*            _out  = nullptr;

    // Ba object này tạo/xóa mỗi lần speak
    AudioFileSourceHTTPStream* _http = nullptr;
    AudioFileSourceBuffer*     _buff = nullptr;
    AudioGeneratorMP3*         _mp3  = nullptr;

    bool          _initialized = false;
    bool          _speaking    = false;
    unsigned long _startedAt   = 0;

    // ----------------------------------------------------------------
    //  Dọn dẹp stream — THỨ TỰ QUAN TRỌNG, không được đổi
    // ----------------------------------------------------------------
    void cleanupStream() {
        // 1. Dừng và xóa generator TRƯỚC TIÊN
        if (_mp3) {
            if (_mp3->isRunning()) _mp3->stop();
            delete _mp3;
            _mp3 = nullptr;
        }
        // 2. Xóa buffer
        if (_buff) {
            delete _buff;
            _buff = nullptr;
        }
        // 3. Xóa HTTP source CUỐI CÙNG
        if (_http) {
            delete _http;
            _http = nullptr;
        }
        // _out KHÔNG xóa ở đây!
        _speaking = false;
    }

    String urlEncode(const String& str) {
        String out = "";
        for (size_t i = 0; i < str.length(); i++) {
            char c = str[i];
            if (isAlphaNumeric(c) || c == '-' || c == '_' || c == '.' || c == '~')
                out += c;
            else if (c == ' ')
                out += '+';
            else {
                char hex[4];
                snprintf(hex, sizeof(hex), "%%%02X", (uint8_t)c);
                out += hex;
            }
        }
        return out;
    }
};
