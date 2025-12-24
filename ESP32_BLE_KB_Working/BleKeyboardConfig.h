/**
 * BLE Keyboard Configuration Override
 * 这个文件会在BleKeyboard.h之前被包含，覆盖默认配置
 */

#ifndef BLE_KEYBOARD_CONFIG_H
#define BLE_KEYBOARD_CONFIG_H

// 定义这个宏来禁用配对
#define CONFIG_BT_NIMBLE_SECURITY_ENABLE 0

#endif
