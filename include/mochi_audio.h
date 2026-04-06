#pragma once
#include <Arduino.h>
#include <AudioGeneratorMP3.h>
#include <AudioFileSourceHTTPStream.h>
#include <AudioFileSourceBuffer.h>
#include <AudioOutputI2S.h>
#include "config.h"

inline AudioOutputI2S*            _out  = nullptr;
inline AudioFileSourceHTTPStream* _http = nullptr;
inline AudioFileSourceBuffer*     _buff = nullptr;
inline AudioGeneratorMP3*         _mp3  = nullptr;
inline unsigned long              _voiceStart = 0;

inline void audioInit() {
    _out = new AudioOutputI2S();
    _out->SetPinout(I2S_BCLK_PIN, I2S_LRC_PIN, I2S_DIN_PIN);
    _out->SetGain(VOICE_GAIN);
    _out->SetOutputModeMono(true);
    Serial.printf("[VOICE] I2S OK BCLK=%d LRC=%d DIN=%d\n",
                  I2S_BCLK_PIN, I2S_LRC_PIN, I2S_DIN_PIN);
}

inline void _cleanupStream() {
    if (_mp3)  { if (_mp3->isRunning()) _mp3->stop(); delete _mp3;  _mp3  = nullptr; }
    if (_buff) { delete _buff; _buff = nullptr; }
    if (_http) { delete _http; _http = nullptr; }
}

inline String urlEncode(const String& text) {
    String encoded = "";
    for (size_t i = 0; i < text.length(); i++) {
        char c = text[i];
        if (isAlphaNumeric(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            encoded += c;
        } else if (c == ' ') {
            encoded += '+';
        } else {
            char hex[4];
            snprintf(hex, sizeof(hex), "%%%02X", (uint8_t)c);
            encoded += hex;
        }
    }
    return encoded;
}

inline bool _useFPT = true;  // thử FPT trước, tự động fallback về Google

inline void playMochiVoice(const String& text) {
    if (!_out || text.length() == 0) return;
    _cleanupStream();

    // Cắt text hợp lý
    String t = text.substring(0, 100);
    int cut = t.lastIndexOf('.');
    if (cut < 0) cut = t.lastIndexOf('!');
    if (cut < 0) cut = t.lastIndexOf('?');
    if (cut < 0) cut = t.lastIndexOf(',');
    if (cut > 20) t = t.substring(0, cut + 1);

    String url = "";
    if (_useFPT) {
        // FPT.AI: API key truyền qua query string thay vì header
        url = "https://api.fpt.ai/hmi/tts/v5?api_key=" + String(FPT_API_KEY)
            + "&voice=lannhi&speed=0&text=" + urlEncode(t);
        Serial.println("[VOICE] Dùng FPT.AI");
    } else {
        url = "http://translate.google.com/translate_tts"
            "?ie=UTF-8&client=tw-ob&tl=vi&q=" + urlEncode(t);
        Serial.println("[VOICE] Dùng Google TTS");
    }

    _http = new AudioFileSourceHTTPStream(url.c_str());
    // Bỏ dòng addHeader đi, không dùng nữa

    // Kiểm tra stream mở được không
    if (!_http->isOpen()) {
        Serial.println("[VOICE] FPT lỗi → fallback Google");
        _useFPT = false;         // tắt FPT cho các lần sau
        delete _http; _http = nullptr;

        // Thử lại với Google
        url = "http://translate.google.com/translate_tts"
              "?ie=UTF-8&client=tw-ob&tl=vi&q=" + urlEncode(t);
        _http = new AudioFileSourceHTTPStream(url.c_str());
    }

    _buff = new AudioFileSourceBuffer(_http, 8192);
    _mp3  = new AudioGeneratorMP3();
    _mp3->begin(_buff, _out);
    _voiceStart = millis();
    Serial.printf("[VOICE] Phát: %s\n", t.c_str());
}

inline void updateAudio() {
    if (!_mp3) return;
    if (_mp3->isRunning()) {
        if (!_mp3->loop()) _cleanupStream();
    } else {
        _cleanupStream();
    }
    if (_voiceStart > 0 && millis() - _voiceStart > 25000) {
        Serial.println("[VOICE] Timeout");
        _cleanupStream();
        _voiceStart = 0;
    }
}

inline bool isAudioRunning() {
    return _mp3 != nullptr && _mp3->isRunning();
}