#pragma once
// ================================================================
//  AI_CHAT.H — Gọi Groq API (miễn phí) để chat AI
//
//  Đăng ký free tại: https://console.groq.com
//  Điền GROQ_API_KEY vào config.h
//
//  Giới hạn free tier: 30 requests/phút, 30K tokens/phút
//  Model llama-3.1-8b-instant: cực nhanh, phù hợp ESP32
// ================================================================
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "config.h"

// ================================================================
//  Class AiChat
// ================================================================
class AiChat {
public:
    // Số lượt hội thoại giữ lại (tăng = nhớ nhiều hơn nhưng tốn RAM)
    static const int MAX_HISTORY = 4;  // 4 lượt (user + bot) = 8 messages

    struct Message {
        String role;     // "user" hoặc "assistant"
        String content;
    };

    // ----------------------------------------------------------------
    //  Gửi tin nhắn, trả về câu trả lời của AI
    //  Nếu lỗi, trả về chuỗi bắt đầu bằng "LỖI:"
    // ----------------------------------------------------------------
    String chat(const String& userMessage) {
        if (WiFi.status() != WL_CONNECTED) {
            return "LỖI: Mất kết nối WiFi";
        }

        // Thêm tin nhắn user vào history
        addToHistory("user", userMessage);

        // Gọi API
        String aiResponse = callGroqAPI();

        // Lưu vào history
        if (!aiResponse.startsWith("LỖI:")) {
            addToHistory("assistant", aiResponse);
        }

        return aiResponse;
    }

    // Xóa lịch sử hội thoại (bắt đầu cuộc trò chuyện mới)
    void clearHistory() {
        _historyCount = 0;
        Serial.println("[AI] Xóa lịch sử hội thoại");
    }

    int getHistoryCount() { return _historyCount; }

private:
    Message _history[MAX_HISTORY * 2];  // user + bot pairs
    int     _historyCount = 0;

    // ----------------------------------------------------------------
    //  Thêm vào history, xóa cũ nếu đầy
    // ----------------------------------------------------------------
    void addToHistory(const String& role, const String& content) {
        int maxMessages = MAX_HISTORY * 2;
        if (_historyCount >= maxMessages) {
            // Shift array (xóa 2 message cũ nhất - 1 cặp user/bot)
            for (int i = 0; i < maxMessages - 2; i++)
                _history[i] = _history[i + 2];
            _historyCount = maxMessages - 2;
        }
        _history[_historyCount++] = {role, content};
    }

    // ----------------------------------------------------------------
    //  Gọi Groq REST API
    // ----------------------------------------------------------------
    String callGroqAPI() {
        WiFiClientSecure client;
        
        // --- THÊM 2 DÒNG NÀY ĐỂ TIẾT KIỆM RAM ---
        client.setInsecure();
        client.setTimeout(25000);   // 25s timeout

        HTTPClient http;
        http.begin(client, "https://api.groq.com/openai/v1/chat/completions");
        http.addHeader("Content-Type", "application/json");
        http.addHeader("Authorization", String("Bearer ") + GROQ_API_KEY);
        http.setTimeout(CHAT_TIMEOUT_MS);

        // Build JSON body
        String payload = buildPayload();
        Serial.printf("[AI] Gửi (%d bytes)...\n", payload.length());

        int httpCode = http.POST(payload);
        String result = "";

        if (httpCode == 200) {
            String body = http.getString();
            result = parseResponse(body);
        } else {
            String err = http.getString();
            Serial.printf("[AI] HTTP Error %d: %s\n", httpCode, err.c_str());
            result = "LỖI: HTTP " + String(httpCode);
        }

        http.end();
        return result;
    }

    // ----------------------------------------------------------------
    //  Tạo JSON payload gửi lên Groq
    // ----------------------------------------------------------------
    String buildPayload() {
        // ArduinoJson v7
        JsonDocument doc;
        doc["model"]      = GROQ_MODEL;
        doc["max_tokens"] = AI_MAX_TOKENS;

        JsonArray messages = doc["messages"].to<JsonArray>();

        // System prompt
        JsonObject sysMsg   = messages.add<JsonObject>();
        sysMsg["role"]      = "system";
        sysMsg["content"]   = AI_SYSTEM_PROMPT;

        // Lịch sử hội thoại
        for (int i = 0; i < _historyCount; i++) {
            JsonObject msg   = messages.add<JsonObject>();
            msg["role"]      = _history[i].role;
            msg["content"]   = _history[i].content;
        }

        String payload;
        serializeJson(doc, payload);
        return payload;
    }

    // ----------------------------------------------------------------
    //  Parse JSON response từ Groq
    // ----------------------------------------------------------------
    String parseResponse(const String& jsonBody) {
        JsonDocument doc;
        DeserializationError error = deserializeJson(doc, jsonBody);

        if (error) {
            Serial.printf("[AI] JSON parse lỗi: %s\n", error.c_str());
            return "LỖI: Parse JSON thất bại";
        }

        // Lấy content từ: choices[0].message.content
        if (doc["choices"].is<JsonArray>() && doc["choices"].size() > 0) {
            String content = doc["choices"][0]["message"]["content"].as<String>();
            content.trim();
            Serial.printf("[AI] Nhận: %s\n", content.c_str());
            return content;
        }

        // Kiểm tra có error message không
        if (doc["error"]["message"].is<String>()) {
            return "LỖI: " + doc["error"]["message"].as<String>();
        }

        return "LỖI: Không parse được response";
    }
};
