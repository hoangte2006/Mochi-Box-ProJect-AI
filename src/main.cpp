// ================================================================
//  MOCHI BOT — main.cpp (bản tối giản)
//  Chỉ xử lý: WiFi → AI Chat (Groq) → TTS giọng nói
//  Không GIF, không SD, không nhạc
// ================================================================
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <TFT_eSPI.h>
#include "config.h"
#include "mochi_audio.h"

// ================================================================
//  Objects
// ================================================================
TFT_eSPI   tft;

// ================================================================
//  State
// ================================================================
enum class State { IDLE, THINKING, TALKING };
State currentState = State::IDLE;

String pendingMsg  = "";
String aiResponse  = "";
bool   spokThis    = false;

// ================================================================
//  Forward declarations
// ================================================================
void connectWiFi();
String callGroq(const String& userMsg);
void showText(const String& who, const String& msg, uint16_t color);
void showStatus(const String& line);

// ================================================================
//  SETUP
// ================================================================
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n========= MOCHI BOT BOOT =========");

    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, HIGH);

    tft.init();
    tft.setRotation(0);
    tft.setSwapBytes(true);
    tft.fillScreen(TFT_BLACK);
    showStatus("Dang khoi dong...");

    audioInit();
    connectWiFi();

    showStatus("San sang! Go chat vao Serial...");
    Serial.println("[MAIN] Gõ tin nhắn → Enter");
}

void loop() {
    updateAudio();   // luôn đầu tiên

    switch (currentState) {
        case State::IDLE:
            if (Serial.available()) {
                String input = Serial.readStringUntil('\n');
                input.trim();
                if (input.length() == 0) break;
                Serial.printf("[USER] %s\n", input.c_str());
                showText("Ban:", input, TFT_GREEN);
                pendingMsg   = input;
                currentState = State::THINKING;
                showStatus("Dang suy nghi...");
            }
            break;

        case State::THINKING:
            aiResponse   = callGroq(pendingMsg);
            pendingMsg   = "";
            spokThis     = false;
            currentState = State::TALKING;
            Serial.printf("[AI] %s\n", aiResponse.c_str());
            showText("Mochi:", aiResponse, TFT_YELLOW);
            break;

        case State::TALKING:
            if (!spokThis) {
                spokThis = true;
                playMochiVoice(aiResponse);
            }
            if (!isAudioRunning()) {
                currentState = State::IDLE;
                showStatus("San sang! Go chat vao Serial...");
                Serial.println("[MAIN] Sẵn sàng:");
            }
            break;
    }
}
// ================================================================
//  WiFi
// ================================================================
void connectWiFi() {
    showStatus("Dang ket noi WiFi...");
    Serial.printf("[WiFi] Kết nối %s...\n", WIFI_SSID);

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    unsigned long t = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t < 12000) {
        delay(300);
        Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("[WiFi] OK — IP: %s\n", WiFi.localIP().toString().c_str());
        showStatus("WiFi OK: " + WiFi.localIP().toString());
        delay(800);
    } else {
        Serial.println("[WiFi] THẤT BẠI");
        showStatus("WiFi that bai!");
    }
}

// ================================================================
//  Gọi Groq AI
// ================================================================
String callGroq(const String& userMsg) {
    if (WiFi.status() != WL_CONNECTED) return "LỖI: Mất WiFi";

    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(20000);

    HTTPClient http;
    http.begin(client, "https://api.groq.com/openai/v1/chat/completions");
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Authorization", String("Bearer ") + GROQ_API_KEY);
    http.setTimeout(20000);

    // Build payload
    JsonDocument doc;
    doc["model"]      = GROQ_MODEL;
    doc["max_tokens"] = 100;

    JsonArray messages = doc["messages"].to<JsonArray>();
    JsonObject sys     = messages.add<JsonObject>();
    sys["role"]        = "system";
    sys["content"]     = AI_SYSTEM_PROMPT;

    JsonObject usr     = messages.add<JsonObject>();
    usr["role"]        = "user";
    usr["content"]     = userMsg;

    String payload;
    serializeJson(doc, payload);

    Serial.println("[AI] Gọi Groq...");
    int code = http.POST(payload);
    String result = "";

    if (code == 200) {
        String body = http.getString();
        JsonDocument resp;
        if (!deserializeJson(resp, body)) {
            result = resp["choices"][0]["message"]["content"].as<String>();
            result.trim();
        } else {
            result = "LỖI: Parse JSON thất bại";
        }
    } else {
        result = "LỖI: HTTP " + String(code);
        Serial.println(http.getString());
    }

    http.end();
    return result;
}

// ================================================================
//  UI helpers
// ================================================================
void showText(const String& who, const String& msg, uint16_t color) {
    tft.fillRect(0, 40, 240, 240, TFT_BLACK);

    tft.setTextColor(color);
    tft.setTextDatum(TL_DATUM);
    tft.drawString(who, 5, 45, 2);

    tft.setTextColor(TFT_WHITE);
    tft.setCursor(5, 70);
    tft.setTextWrap(true);
    tft.setTextFont(2);
    String display = msg;
    if (display.length() > 120) display = display.substring(0, 117) + "...";
    tft.println(display);
    tft.setTextWrap(false);
}

void showStatus(const String& line) {
    tft.fillRect(0, 0, 240, 38, TFT_BLACK);
    tft.drawFastHLine(0, 38, 240, TFT_DARKGREY);
    tft.setTextColor(TFT_CYAN);
    tft.setTextDatum(TL_DATUM);
    tft.drawString(line, 5, 5, 2);
}

// ================================================================
//  Audio callback (ESP32-audioI2S cần, để trống cũng được)
// ================================================================
void audio_info(const char* info) {
    // Serial.printf("[AUDIO] %s\n", info); // bỏ comment nếu cần debug
}