/**
 * ESP32-S3 BLE HID Keyboard - 免配对版本
 * 使用ESP32-BLE-Keyboard库 (ESP32 Core 2.0.17)
 * 
 * 重要：需要手动修改库文件一次
 * 文件位置：Documents/Arduino/libraries/ESP32_BLE_Keyboard/BleKeyboard.cpp
 * 
 * 在 begin() 函数中找到：
 *   pSecurity->setAuthenticationMode(ESP_LE_AUTH_BOND);
 * 改为：
 *   pSecurity->setAuthenticationMode(ESP_LE_AUTH_NO_BOND);
 * 
 * 并在后面添加：
 *   pSecurity->setCapability(ESP_IO_CAP_NONE);
 */

#include "USB.h"
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiManager.h>

// 在包含BleKeyboard之前设置
#define CONFIG_BT_NIMBLE_SECURITY_ENABLE 0

#include <BleKeyboard.h>

#define TRIGGER_PIN 0
#define LED_PIN 2

WebServer httpServer(80);
Preferences preferences;

// 创建BLE键盘
BleKeyboard bleKeyboard("ESP32-KB", "Espressif", 100);

void handleStatus() {
    String json = "{";
    json += "\"bt\":" + String(bleKeyboard.isConnected() ? "1" : "0") + ",";
    json += "\"ip\":\"" + WiFi.localIP().toString() + "\"}";
    httpServer.send(200, "application/json", json);
}

bool handleKeyCommand(const String &cmd) {
    if (!cmd.startsWith("KEY:")) return false;
    
    if (!bleKeyboard.isConnected()) {
        Serial.println("BLE not connected!");
        return false;
    }

    String keys = cmd.substring(4);
    keys.toUpperCase();
    keys.trim();
    
    Serial.printf("Key: %s\n", keys.c_str());

    if (keys == "SPACE") bleKeyboard.write(' ');
    else if (keys == "ENTER") bleKeyboard.write(KEY_RETURN);
    else if (keys == "UP") bleKeyboard.write(KEY_UP_ARROW);
    else if (keys == "DOWN") bleKeyboard.write(KEY_DOWN_ARROW);
    else if (keys == "LEFT") bleKeyboard.write(KEY_LEFT_ARROW);
    else if (keys == "RIGHT") bleKeyboard.write(KEY_RIGHT_ARROW);
    else if (keys == "ESC") bleKeyboard.write(KEY_ESC);
    else if (keys == "TAB") bleKeyboard.write(KEY_TAB);
    else if (keys == "BACKSPACE") bleKeyboard.write(KEY_BACKSPACE);
    else if (keys == "DELETE") bleKeyboard.write(KEY_DELETE);
    else if (keys == "HOME") bleKeyboard.write(KEY_HOME);
    else if (keys == "END") bleKeyboard.write(KEY_END);
    else if (keys == "PAGEUP") bleKeyboard.write(KEY_PAGE_UP);
    else if (keys == "PAGEDOWN") bleKeyboard.write(KEY_PAGE_DOWN);
    else if (keys == "F1") bleKeyboard.write(KEY_F1);
    else if (keys == "F2") bleKeyboard.write(KEY_F2);
    else if (keys == "F3") bleKeyboard.write(KEY_F3);
    else if (keys == "F4") bleKeyboard.write(KEY_F4);
    else if (keys == "F5") bleKeyboard.write(KEY_F5);
    else if (keys == "F6") bleKeyboard.write(KEY_F6);
    else if (keys == "F7") bleKeyboard.write(KEY_F7);
    else if (keys == "F8") bleKeyboard.write(KEY_F8);
    else if (keys == "F9") bleKeyboard.write(KEY_F9);
    else if (keys == "F10") bleKeyboard.write(KEY_F10);
    else if (keys == "F11") bleKeyboard.write(KEY_F11);
    else if (keys == "F12") bleKeyboard.write(KEY_F12);
    // 媒体键
    else if (keys == "NEXT") bleKeyboard.write(KEY_MEDIA_NEXT_TRACK);
    else if (keys == "PREV") bleKeyboard.write(KEY_MEDIA_PREVIOUS_TRACK);
    else if (keys == "PLAY" || keys == "PLAYPAUSE") bleKeyboard.write(KEY_MEDIA_PLAY_PAUSE);
    else if (keys == "STOP") bleKeyboard.write(KEY_MEDIA_STOP);
    else if (keys == "MUTE") bleKeyboard.write(KEY_MEDIA_MUTE);
    else if (keys == "VOLUP") bleKeyboard.write(KEY_MEDIA_VOLUME_UP);
    else if (keys == "VOLDOWN") bleKeyboard.write(KEY_MEDIA_VOLUME_DOWN);
    else if (keys == "HOME" || keys == "WWWHOME") bleKeyboard.write(KEY_MEDIA_WWW_HOME);
    else if (keys == "MYCOMPUTER") bleKeyboard.write(KEY_MEDIA_LOCAL_MACHINE_BROWSER);
    else if (keys == "CALC" || keys == "CALCULATOR") bleKeyboard.write(KEY_MEDIA_CALCULATOR);
    else if (keys == "BOOKMARK" || keys == "BOOKMARKS") bleKeyboard.write(KEY_MEDIA_WWW_BOOKMARKS);
    else if (keys == "SEARCH" || keys == "WWWSEARCH") bleKeyboard.write(KEY_MEDIA_WWW_SEARCH);
    else if (keys == "WWWSTOP") bleKeyboard.write(KEY_MEDIA_WWW_STOP);
    else if (keys == "BACK" || keys == "WWWBACK") bleKeyboard.write(KEY_MEDIA_WWW_BACK);
    else if (keys == "MEDIASEL") bleKeyboard.write(KEY_MEDIA_CONSUMER_CONTROL_CONFIGURATION);
    else if (keys == "EMAIL" || keys == "MAIL") bleKeyboard.write(KEY_MEDIA_EMAIL_READER);
    // 特殊键
    else if (keys == "PRTSC" || keys == "PRINTSCREEN") bleKeyboard.write(KEY_PRTSC);
    else if (keys == "INSERT") bleKeyboard.write(KEY_INSERT);
    else if (keys == "CAPSLOCK") bleKeyboard.write(KEY_CAPS_LOCK);
    else {
        Serial.printf("Unknown: %s\n", keys.c_str());
        return false;
    }
    
    return true;
}

void handleKey() {
    if (!httpServer.hasArg("key")) {
        httpServer.send(400, "application/json", "{\"error\":\"missing key\"}");
        return;
    }
    
    String key = httpServer.arg("key");
    Serial.printf("[HTTP] %s\n", key.c_str());
    
    if (!bleKeyboard.isConnected()) {
        httpServer.send(503, "application/json", "{\"error\":\"not connected\"}");
        return;
    }
    
    if (key.startsWith("KEY:")) {
        if (handleKeyCommand(key)) {
            httpServer.send(200, "application/json", "{\"ok\":1}");
        } else {
            httpServer.send(400, "application/json", "{\"error\":\"invalid\"}");
        }
    } else {
        Serial.printf("Sending text: %s\n", key.c_str());
        // 逐字符发送，每个字符之间加延迟
        for (int i = 0; i < key.length(); i++) {
            char c = key.charAt(i);
            Serial.printf("  Char[%d]: '%c' (0x%02X)\n", i, c, (uint8_t)c);
            bleKeyboard.write((uint8_t)c);
            delay(20);  // 字符间延迟
        }
        Serial.println("Text sent!");
        httpServer.send(200, "application/json", "{\"ok\":1}");
    }
}

void handleReset() {
    httpServer.send(200, "application/json", "{\"ok\":1}");
    delay(1000);
    WiFiManager wm;
    wm.resetSettings();
    ESP.restart();
}

void setup() {
    USB.begin();
    Serial.begin(115200);
    delay(3000);

    Serial.println("\n=================================");
    Serial.println("  ESP32 BLE Keyboard");
    Serial.println("  No Pairing Required");
    Serial.println("=================================\n");

    pinMode(TRIGGER_PIN, INPUT_PULLUP);
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);

    if (digitalRead(TRIGGER_PIN) == LOW) {
        delay(3000);
        if (digitalRead(TRIGGER_PIN) == LOW) {
            Serial.println("Factory Reset...");
            WiFiManager wm;
            wm.resetSettings();
            ESP.restart();
        }
    }

    Serial.println("WiFi...");
    WiFiManager wm;
    wm.setConfigPortalTimeout(180);
    if (!wm.autoConnect("ESP32-KB", "12345678")) {
        ESP.restart();
    }
    Serial.printf("IP: %s\n", WiFi.localIP().toString().c_str());

    httpServer.on("/status", HTTP_GET, handleStatus);
    httpServer.on("/key", HTTP_GET, handleKey);
    httpServer.on("/reset", HTTP_GET, handleReset);
    httpServer.begin();
    Serial.println("HTTP OK");

    delay(2000);
    
    Serial.println("\nBLE starting...");
    bleKeyboard.begin();
    Serial.println("BLE OK - No pairing needed");
    
    Serial.println("\n=== Ready ===");
    Serial.printf("API: http://%s/key?key=\n", WiFi.localIP().toString().c_str());
    Serial.println("Device: ESP32-KB");
    Serial.println("Just connect, no PIN needed!");
    Serial.println("=================\n");
}

void loop() {
    httpServer.handleClient();
    
    static bool lastConnected = false;
    bool connected = bleKeyboard.isConnected();
    
    if (connected != lastConnected) {
        lastConnected = connected;
        digitalWrite(LED_PIN, connected ? HIGH : LOW);
        Serial.println(connected ? "\n>>> Connected <<<\n" : "\n>>> Disconnected <<<\n");
    }
    
    delay(10);
}
