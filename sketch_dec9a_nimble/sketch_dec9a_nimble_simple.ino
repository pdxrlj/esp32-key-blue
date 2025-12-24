/**
 * ESP32-S3 BLE HID Keyboard + HTTP API (简化版)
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
BLECharacteristic* output;

// HID报告描述符
const uint8_t reportMap[] = {
    0x05, 0x01,        // Usage Page (Generic Desktop)
    0x09, 0x06,        // Usage (Keyboard)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x01,        //   Report ID (1)
    0x05, 0x07,        //   Usage Page (Key Codes)
    0x19, 0xE0,        //   Usage Minimum (224)
    0x29, 0xE7,        //   Usage Maximum (231)
    0x15, 0x00,        //   Logical Minimum (0)
    0x25, 0x01,        //   Logical Maximum (1)
    0x75, 0x01,        //   Report Size (1)
    0x95, 0x08,        //   Report Count (8)
    0x81, 0x02,        //   Input (Data, Variable, Absolute)
    0x95, 0x01,        //   Report Count (1)
    0x75, 0x08,        //   Report Size (8)
    0x81, 0x01,        //   Input (Constant)
    0x19, 0x00,        //   Usage Minimum (0)
    0x29, 0x65,        //   Usage Maximum (101)
    0x15, 0x00,        //   Logical Minimum (0)
    0x25, 0x65,        //   Logical Maximum (101)
    0x75, 0x08,        //   Report Size (8)
    0x95, 0x06,        //   Report Count (6)
    0x81, 0x00,        //   Input (Data, Array)
    0xC0               // End Collection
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
    if (!bt_connected || !input) return;
    
    uint8_t report[8] = {0};
    report[2] = key;
    input->setValue(report, 8);
    input->notify();
    delay(50);
    
    memset(report, 0, 8);
    input->setValue(report, 8);
    input->notify();
    delay(50);
}

void sendText(const String &text) {
    if (!bt_connected) return;
    
    for (int i = 0; i < text.length(); i++) {
        char c = text[i];
        uint8_t report[8] = {0};
        
        if (c >= 'a' && c <= 'z') {
            report[2] = 0x04 + (c - 'a');
        }
        else if (c >= 'A' && c <= 'Z') {
            report[0] = 0x02;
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
        delay(20);
        
        memset(report, 0, 8);
        input->setValue(report, 8);
        input->notify();
        delay(20);
    }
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
        httpServer.send(400, "application/json", "{\"error\":\"missing key parameter\"}");
        return;
    }
    
    String key = httpServer.arg("key");
    Serial.printf("[%lu] HTTP RX: %s\n", millis(), key.c_str());
    
    if (!bt_connected) {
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
        sendText(key);
        httpServer.send(200, "application/json", "{\"status\":\"ok\"}");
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
    httpServer.send(404, "application/json", "{\"err\":1}");
}

void setup() {
    USB.begin();
    Serial.begin(115200);
    delay(3000);

    Serial.println("\n=====================================");
    Serial.println("  ESP32-S3 BLE Keyboard v8.0");
    Serial.println("  Built-in BLE Library");
    Serial.println("=====================================\n");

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
    output = hid->outputReport(1);

    hid->manufacturer()->setValue("Espressif");
    hid->pnp(0x02, 0xe502, 0xa111, 0x0210);
    hid->hidInfo(0x00, 0x01);
    hid->reportMap((uint8_t*)reportMap, sizeof(reportMap));
    hid->startServices();

    BLEAdvertising *pAdvertising = pServer->getAdvertising();
    pAdvertising->setAppearance(HID_KEYBOARD);
    pAdvertising->addServiceUUID(hid->hidService()->getUUID());
    pAdvertising->start();

    Serial.println("BLE Keyboard Ready!");
    Serial.println("\n=== System Ready ===");
    Serial.println("Device Name: ESP32-S3-KB");
    Serial.printf("HTTP API: http://%s/key?key=\n", WiFi.localIP().toString().c_str());
    Serial.println("\nSearch for 'ESP32-S3-KB' in Bluetooth");
    Serial.println("=====================================\n");
}

void loop() {
    httpServer.handleClient();
    delay(10);
}
