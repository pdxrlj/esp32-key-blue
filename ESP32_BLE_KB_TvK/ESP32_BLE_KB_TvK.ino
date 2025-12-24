/**
 * ESP32-S3 BLE HID Keyboard + HTTP API
 * 使用 ESP32-BLE-Keyboard 库 (by T-vK)
 * 
 * 安装方法：
 * 1. 打开 Arduino IDE
 * 2. 工具 → 管理库
 * 3. 搜索 "ESP32-BLE-Keyboard"
 * 4. 安装 "ESP32-BLE-Keyboard" by T-vK
 * 
 * 重要：需要修改库文件以禁用配对
 * 找到文件：Documents/Arduino/libraries/ESP32_BLE_Keyboard/BleKeyboard.cpp
 * 在 begin() 函数中，找到这行：
 *   BLESecurity *pSecurity = new BLESecurity();
 * 在它后面添加：
 *   pSecurity->setAuthenticationMode(ESP_LE_AUTH_NO_BOND);
 *   pSecurity->setCapability(ESP_IO_CAP_NONE);
 * 
 * GitHub: https://github.com/T-vK/ESP32-BLE-Keyboard
 * 
 * 需要安装的库：
 * 1. WiFiManager (by tzapu)
 * 2. ESP32-BLE-Keyboard (by T-vK)
 * 
 * HTTP API:
 * - GET /status - 获取状态  
 * - GET /key?key=KEY:SPACE - 发送按键
 * - GET /key?key=hello - 发送文本
 * - GET /reset - 重置WiFi配置
 */

#include "USB.h"
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <BleKeyboard.h>

#define TRIGGER_PIN 0
#define LED_PIN 2

WebServer httpServer(80);
Preferences preferences;

// 创建BLE键盘实例
BleKeyboard bleKeyboard("ESP32-S3-KB", "Espressif", 100);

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
    
    Serial.printf("Processing key: %s\n", keys.c_str());

    // 标准方向键
    if (keys == "UP") bleKeyboard.write(KEY_UP_ARROW);
    else if (keys == "DOWN") bleKeyboard.write(KEY_DOWN_ARROW);
    else if (keys == "LEFT") bleKeyboard.write(KEY_LEFT_ARROW);
    else if (keys == "RIGHT") bleKeyboard.write(KEY_RIGHT_ARROW);
    
    // 标准功能键
    else if (keys == "SPACE") bleKeyboard.write(' ');
    else if (keys == "ENTER") bleKeyboard.write(KEY_RETURN);
    else if (keys == "ESC") bleKeyboard.write(KEY_ESC);
    else if (keys == "TAB") bleKeyboard.write(KEY_TAB);
    else if (keys == "BACKSPACE") bleKeyboard.write(KEY_BACKSPACE);
    else if (keys == "DELETE") bleKeyboard.write(KEY_DELETE);
    else if (keys == "HOME") bleKeyboard.write(KEY_HOME);
    else if (keys == "END") bleKeyboard.write(KEY_END);
    else if (keys == "PAGEUP") bleKeyboard.write(KEY_PAGE_UP);
    else if (keys == "PAGEDOWN") bleKeyboard.write(KEY_PAGE_DOWN);
    else if (keys == "PRTSC") bleKeyboard.write(KEY_PRTSC);
    else if (keys == "INSERT") bleKeyboard.write(KEY_INSERT);
    
    // F功能键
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
    else if (keys == "F13") bleKeyboard.write(KEY_F13);
    else if (keys == "F14") bleKeyboard.write(KEY_F14);
    else if (keys == "F15") bleKeyboard.write(KEY_F15);
    else if (keys == "F16") bleKeyboard.write(KEY_F16);
    else if (keys == "F17") bleKeyboard.write(KEY_F17);
    else if (keys == "F18") bleKeyboard.write(KEY_F18);
    else if (keys == "F19") bleKeyboard.write(KEY_F19);
    else if (keys == "F20") bleKeyboard.write(KEY_F20);
    else if (keys == "F21") bleKeyboard.write(KEY_F21);
    else if (keys == "F22") bleKeyboard.write(KEY_F22);
    else if (keys == "F23") bleKeyboard.write(KEY_F23);
    else if (keys == "F24") bleKeyboard.write(KEY_F24);
    
    // 媒体控制键 (根据README)
    else if (keys == "NEXT") bleKeyboard.write(KEY_MEDIA_NEXT_TRACK);
    else if (keys == "PREV" || keys == "PREVIOUS") bleKeyboard.write(KEY_MEDIA_PREVIOUS_TRACK);
    else if (keys == "PLAYPAUSE" || keys == "PLAY") bleKeyboard.write(KEY_MEDIA_PLAY_PAUSE);
    else if (keys == "STOP") bleKeyboard.write(KEY_MEDIA_STOP);
    else if (keys == "MUTE") bleKeyboard.write(KEY_MEDIA_MUTE);
    else if (keys == "VOLUP" || keys == "VOLUMEUP") bleKeyboard.write(KEY_MEDIA_VOLUME_UP);
    else if (keys == "VOLDOWN" || keys == "VOLUMEDOWN") bleKeyboard.write(KEY_MEDIA_VOLUME_DOWN);
    
    // 额外的媒体键
    else if (keys == "WWW_HOME") bleKeyboard.write(KEY_MEDIA_WWW_HOME);
    else if (keys == "CALCULATOR") bleKeyboard.write(KEY_MEDIA_CALCULATOR);
    else if (keys == "WWW_BOOKMARKS") bleKeyboard.write(KEY_MEDIA_WWW_BOOKMARKS);
    else if (keys == "WWW_SEARCH") bleKeyboard.write(KEY_MEDIA_WWW_SEARCH);
    else if (keys == "WWW_STOP") bleKeyboard.write(KEY_MEDIA_WWW_STOP);
    else if (keys == "WWW_BACK") bleKeyboard.write(KEY_MEDIA_WWW_BACK);
    else if (keys == "EMAIL") bleKeyboard.write(KEY_MEDIA_EMAIL_READER);
    
    else {
        Serial.printf("Unknown key: %s\n", keys.c_str());
        return false;
    }
    
    Serial.println("Key sent OK");
    return true;
}

void handleKey() {
    if (!httpServer.hasArg("key")) {
        httpServer.send(400, "application/json", "{\"error\":\"missing key parameter\"}");
        return;
    }
    
    String key = httpServer.arg("key");
    Serial.printf("\n[HTTP] %s\n", key.c_str());
    
    if (!bleKeyboard.isConnected()) {
        httpServer.send(503, "application/json", "{\"error\":\"BLE not connected\"}");
        return;
    }
    
    if (key.startsWith("KEY:")) {
        bool success = handleKeyCommand(key);
        if (success) {
            httpServer.send(200, "application/json", "{\"status\":\"ok\"}");
        } else {
            httpServer.send(400, "application/json", "{\"error\":\"invalid key\"}");
        }
    } else {
        // 发送文本
        Serial.printf("Typing text: %s\n", key.c_str());
        bleKeyboard.print(key);
        Serial.println("Text sent OK");
        httpServer.send(200, "application/json", "{\"status\":\"ok\"}");
    }
}

void handleReset() {
    httpServer.send(200, "application/json", "{\"ok\":1}");
    delay(1000);
    WiFiManager wm;
    wm.resetSettings();
    preferences.begin("cfg", false);
    preferences.clear();
    preferences.end();
    ESP.restart();
}

void handleNotFound() {
    httpServer.send(404, "application/json", "{\"err\":1}");
}

void setup() {
    USB.begin();
    Serial.begin(115200);
    delay(3000);

    Serial.println("\n=====================================");
    Serial.println("  ESP32-S3 BLE Keyboard");
    Serial.println("  ESP32-BLE-Keyboard by T-vK");
    Serial.println("=====================================\n");

    pinMode(TRIGGER_PIN, INPUT_PULLUP);
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);

    // 工厂重置检查
    if (digitalRead(TRIGGER_PIN) == LOW) {
        delay(3000);
        if (digitalRead(TRIGGER_PIN) == LOW) {
            Serial.println("Factory Reset...");
            WiFiManager wm;
            wm.resetSettings();
            preferences.begin("cfg", false);
            preferences.clear();
            preferences.end();
            ESP.restart();
        }
    }

    // WiFi配网
    Serial.println("Starting WiFi...");
    WiFiManager wm;
    wm.setConfigPortalTimeout(180);

    if (!wm.autoConnect("ESP32-S3-KB", "12345678")) {
        ESP.restart();
    }

    Serial.print("WiFi IP: ");
    Serial.println(WiFi.localIP());

    // HTTP服务器
    httpServer.on("/status", HTTP_GET, handleStatus);
    httpServer.on("/key", HTTP_GET, handleKey);
    httpServer.on("/reset", HTTP_GET, handleReset);
    httpServer.on("/reset", HTTP_POST, handleReset);
    httpServer.onNotFound(handleNotFound);
    httpServer.begin();
    Serial.println("HTTP Server started");

    // 启动BLE键盘
    Serial.println("\nStarting BLE Keyboard...");
    bleKeyboard.begin();
    
    // 设置按键延迟
    bleKeyboard.setDelay(10);
    
    Serial.println("BLE Keyboard started!");
    Serial.println("Waiting for connection...");
    
    Serial.println("\n=== System Ready ===");
    Serial.println("Device Name: ESP32-S3-KB");
    Serial.println("Manufacturer: Espressif");
    Serial.println("Battery Level: 100%");
    Serial.printf("HTTP API: http://%s/key?key=\n", WiFi.localIP().toString().c_str());
    Serial.println("\nSupported Keys:");
    Serial.println("  Standard: SPACE, ENTER, ESC, TAB, BACKSPACE, DELETE");
    Serial.println("  Arrows: UP, DOWN, LEFT, RIGHT");
    Serial.println("  Navigation: HOME, END, PAGEUP, PAGEDOWN, INSERT");
    Serial.println("  Function: F1-F24");
    Serial.println("  Media: NEXT, PREV, PLAYPAUSE, STOP, MUTE, VOLUP, VOLDOWN");
    Serial.println("  Extra: WWW_HOME, CALCULATOR, WWW_SEARCH, EMAIL");
    Serial.println("\nAPI Examples:");
    Serial.printf("  http://%s/key?key=KEY:SPACE\n", WiFi.localIP().toString().c_str());
    Serial.printf("  http://%s/key?key=KEY:PLAYPAUSE\n", WiFi.localIP().toString().c_str());
    Serial.printf("  http://%s/key?key=hello\n", WiFi.localIP().toString().c_str());
    Serial.printf("  http://%s/status\n", WiFi.localIP().toString().c_str());
    Serial.println("\nPlease search for 'ESP32-S3-KB' in Bluetooth settings");
    Serial.println("Library: ESP32-BLE-Keyboard by T-vK");
    Serial.println("Note: iOS compatibility may vary by device");
    Serial.println("=====================================\n");
}

void loop() {
    httpServer.handleClient();
    
    // LED指示连接状态
    static bool lastConnected = false;
    bool connected = bleKeyboard.isConnected();
    
    if (connected != lastConnected) {
        lastConnected = connected;
        digitalWrite(LED_PIN, connected ? HIGH : LOW);
        if (connected) {
            Serial.println("\n>>> BLE Connected! <<<\n");
        } else {
            Serial.println("\n>>> BLE Disconnected! <<<\n");
        }
    }
    
    // 定期打印状态
    static unsigned long lastStatusPrint = 0;
    if (millis() - lastStatusPrint > 30000) {
        lastStatusPrint = millis();
        Serial.printf("[STATUS] BLE: %s, WiFi: %s\n", 
                      connected ? "OK" : "NO",
                      WiFi.status() == WL_CONNECTED ? "OK" : "NO");
    }
    
    delay(10);
}
