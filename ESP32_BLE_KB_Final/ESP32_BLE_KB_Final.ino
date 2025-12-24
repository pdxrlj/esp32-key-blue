/**
 * ESP32-S3 BLE HID Keyboard + HTTP API - 最终版
 * 使用ESP32内置BLE库
 * 
 * 需要安装库：
 * 1. WiFiManager (by tzapu)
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
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <BLEHIDDevice.h>

#define TRIGGER_PIN 0
#define LED_PIN 2

WebServer httpServer(80);
Preferences preferences;

bool bt_connected = false;
BLEHIDDevice* hid;
BLECharacteristic* input;

// 标准HID键盘报告描述符
const uint8_t reportMap[] = {
    0x05, 0x01,                    // USAGE_PAGE (Generic Desktop)
    0x09, 0x06,                    // USAGE (Keyboard)
    0xa1, 0x01,                    // COLLECTION (Application)
    0x85, 0x01,                    //   REPORT_ID (1)
    0x05, 0x07,                    //   USAGE_PAGE (Keyboard)
    0x19, 0xe0,                    //   USAGE_MINIMUM (Keyboard LeftControl)
    0x29, 0xe7,                    //   USAGE_MAXIMUM (Keyboard Right GUI)
    0x15, 0x00,                    //   LOGICAL_MINIMUM (0)
    0x25, 0x01,                    //   LOGICAL_MAXIMUM (1)
    0x75, 0x01,                    //   REPORT_SIZE (1)
    0x95, 0x08,                    //   REPORT_COUNT (8)
    0x81, 0x02,                    //   INPUT (Data,Var,Abs)
    0x95, 0x01,                    //   REPORT_COUNT (1)
    0x75, 0x08,                    //   REPORT_SIZE (8)
    0x81, 0x03,                    //   INPUT (Cnst,Var,Abs)
    0x95, 0x05,                    //   REPORT_COUNT (5)
    0x75, 0x01,                    //   REPORT_SIZE (1)
    0x05, 0x08,                    //   USAGE_PAGE (LEDs)
    0x19, 0x01,                    //   USAGE_MINIMUM (Num Lock)
    0x29, 0x05,                    //   USAGE_MAXIMUM (Kana)
    0x91, 0x02,                    //   OUTPUT (Data,Var,Abs)
    0x95, 0x01,                    //   REPORT_COUNT (1)
    0x75, 0x03,                    //   REPORT_SIZE (3)
    0x91, 0x03,                    //   OUTPUT (Cnst,Var,Abs)
    0x95, 0x06,                    //   REPORT_COUNT (6)
    0x75, 0x08,                    //   REPORT_SIZE (8)
    0x15, 0x00,                    //   LOGICAL_MINIMUM (0)
    0x25, 0x65,                    //   LOGICAL_MAXIMUM (101)
    0x05, 0x07,                    //   USAGE_PAGE (Keyboard)
    0x19, 0x00,                    //   USAGE_MINIMUM (Reserved (no event indicated))
    0x29, 0x65,                    //   USAGE_MAXIMUM (Keyboard Application)
    0x81, 0x00,                    //   INPUT (Data,Ary,Abs)
    0xc0                           // END_COLLECTION
};

class MyCallbacks : public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
        bt_connected = true;
        digitalWrite(LED_PIN, HIGH);
        Serial.println("\n>>> BLE Connected! <<<\n");
    }

    void onDisconnect(BLEServer* pServer) {
        bt_connected = false;
        digitalWrite(LED_PIN, LOW);
        Serial.println("\n>>> BLE Disconnected! <<<\n");
        BLEDevice::startAdvertising();
    }
};

void sendKey(uint8_t key) {
    if (!bt_connected || !input) {
        Serial.println("Cannot send - not connected");
        return;
    }
    
    Serial.printf("Sending key: 0x%02X\n", key);
    
    // 标准8字节键盘报告
    uint8_t report[8] = {0};
    report[0] = 0;      // Modifier
    report[1] = 0;      // Reserved
    report[2] = key;    // Key 1
    report[3] = 0;      // Key 2
    report[4] = 0;      // Key 3
    report[5] = 0;      // Key 4
    report[6] = 0;      // Key 5
    report[7] = 0;      // Key 6
    
    input->setValue(report, 8);
    input->notify();
    delay(100);
    
    // Release
    memset(report, 0, 8);
    input->setValue(report, 8);
    input->notify();
    delay(100);
    
    Serial.println("Key sent OK");
}

void sendText(const String &text) {
    if (!bt_connected) {
        Serial.println("Not connected");
        return;
    }
    
    Serial.printf("Typing: %s (%d chars)\n", text.c_str(), text.length());
    
    for (int i = 0; i < text.length(); i++) {
        char c = text[i];
        uint8_t report[8] = {0};
        
        if (c >= 'a' && c <= 'z') {
            report[2] = 0x04 + (c - 'a');
        }
        else if (c >= 'A' && c <= 'Z') {
            report[0] = 0x02;  // Shift
            report[2] = 0x04 + (c - 'A');
        }
        else if (c >= '1' && c <= '9') {
            report[2] = 0x1E + (c - '1');
        }
        else if (c == '0') {
            report[2] = 0x27;
        }
        else if (c == ' ') {
            report[2] = 0x2C;
        }
        else {
            continue;
        }
        
        input->setValue(report, 8);
        input->notify();
        delay(50);
        
        memset(report, 0, 8);
        input->setValue(report, 8);
        input->notify();
        delay(50);
    }
    
    Serial.println("Text sent OK");
}

void handleStatus() {
    String json = "{";
    json += "\"bt\":" + String(bt_connected ? "1" : "0") + ",";
    json += "\"ip\":\"" + WiFi.localIP().toString() + "\"}";
    httpServer.send(200, "application/json", json);
}

bool handleKeyCommand(const String &cmd) {
    if (!cmd.startsWith("KEY:")) return false;
    if (!bt_connected) return false;

    String keys = cmd.substring(4);
    keys.toUpperCase();
    keys.trim();

    if (keys == "SPACE") sendKey(0x2C);
    else if (keys == "ENTER") sendKey(0x28);
    else if (keys == "UP") sendKey(0x52);
    else if (keys == "DOWN") sendKey(0x51);
    else if (keys == "LEFT") sendKey(0x50);
    else if (keys == "RIGHT") sendKey(0x4F);
    else if (keys == "ESC") sendKey(0x29);
    else if (keys == "TAB") sendKey(0x2B);
    else if (keys == "BACKSPACE") sendKey(0x2A);
    else if (keys == "DELETE") sendKey(0x4C);
    else if (keys == "PRTSC") sendKey(0x46);
    else if (keys == "F1") sendKey(0x3A);
    else if (keys == "F2") sendKey(0x3B);
    else if (keys == "F3") sendKey(0x3C);
    else if (keys == "F4") sendKey(0x3D);
    else if (keys == "F5") sendKey(0x3E);
    else if (keys == "F6") sendKey(0x3F);
    else if (keys == "F7") sendKey(0x40);
    else if (keys == "F8") sendKey(0x41);
    else if (keys == "F9") sendKey(0x42);
    else if (keys == "F10") sendKey(0x43);
    else if (keys == "F11") sendKey(0x44);
    else if (keys == "F12") sendKey(0x45);
    else return false;
    
    return true;
}

void handleKey() {
    if (!httpServer.hasArg("key")) {
        httpServer.send(400, "application/json", "{\"error\":\"missing key\"}");
        return;
    }
    
    String key = httpServer.arg("key");
    Serial.printf("\n[HTTP] %s\n", key.c_str());
    
    if (!bt_connected) {
        httpServer.send(503, "application/json", "{\"error\":\"not connected\"}");
        return;
    }
    
    if (key.startsWith("KEY:")) {
        if (handleKeyCommand(key)) {
            httpServer.send(200, "application/json", "{\"ok\":1}");
        } else {
            httpServer.send(400, "application/json", "{\"error\":\"invalid key\"}");
        }
    } else {
        sendText(key);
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

void handleNotFound() {
    httpServer.send(404, "application/json", "{\"error\":\"not found\"}");
}

void setup() {
    USB.begin();
    Serial.begin(115200);
    delay(3000);

    Serial.println("\n=================================");
    Serial.println("  ESP32-S3 BLE Keyboard");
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

    Serial.println("Starting WiFi...");
    WiFiManager wm;
    wm.setConfigPortalTimeout(180);

    if (!wm.autoConnect("ESP32-S3-KB", "12345678")) {
        ESP.restart();
    }

    Serial.print("WiFi IP: ");
    Serial.println(WiFi.localIP());

    httpServer.on("/status", HTTP_GET, handleStatus);
    httpServer.on("/key", HTTP_GET, handleKey);
    httpServer.on("/reset", HTTP_GET, handleReset);
    httpServer.onNotFound(handleNotFound);
    httpServer.begin();
    Serial.println("HTTP Server started");

    Serial.println("\nInitializing BLE...");
    BLEDevice::init("ESP32-S3-KB");
    
    BLEServer *pServer = BLEDevice::createServer();
    pServer->setCallbacks(new MyCallbacks());

    hid = new BLEHIDDevice(pServer);
    input = hid->inputReport(1);

    hid->manufacturer()->setValue("Espressif");
    hid->pnp(0x02, 0xe502, 0xa111, 0x0210);
    hid->hidInfo(0x00, 0x01);
    hid->reportMap((uint8_t*)reportMap, sizeof(reportMap));
    hid->startServices();

    BLESecurity *pSecurity = new BLESecurity();
    pSecurity->setCapability(ESP_IO_CAP_NONE);
    pSecurity->setAuthenticationMode(ESP_LE_AUTH_NO_BOND);

    BLEAdvertising *pAdvertising = pServer->getAdvertising();
    pAdvertising->setAppearance(HID_KEYBOARD);
    pAdvertising->addServiceUUID(hid->hidService()->getUUID());
    pAdvertising->start();

    Serial.println("BLE Ready!\n");
    Serial.println("=== System Ready ===");
    Serial.printf("API: http://%s/key?key=\n", WiFi.localIP().toString().c_str());
    Serial.println("\nTest: http://IP/key?key=test");
    Serial.println("=================================\n");
}

void loop() {
    httpServer.handleClient();
    delay(10);
}
