#pragma once

#include <Arduino.h>

constexpr uint8_t BUTTON_UP_PIN = 32;
constexpr uint8_t BUTTON_DOWN_PIN = 33;
constexpr uint8_t BUTTON_OK_PIN = 25;

constexpr uint8_t IR_LED_PIN = 26;
constexpr uint8_t IR_PWM_CHANNEL = 0;
constexpr uint32_t IR_CARRIER_HZ = 38000;

constexpr uint8_t I2C_SDA_PIN = 21;
constexpr uint8_t I2C_SCL_PIN = 22;

constexpr uint8_t PN532_IRQ_PIN = 27;
constexpr uint8_t PN532_RESET_PIN = 14;

#define PN532_TRANSPORT_I2C 1
#define PN532_TRANSPORT_SPI 2
#define PN532_TRANSPORT_HSU 3
#define PN532_TRANSPORT PN532_TRANSPORT_I2C

constexpr uint8_t PN532_HSU_RX_PIN = 16;
constexpr uint8_t PN532_HSU_TX_PIN = 17;

constexpr uint8_t PN532_SPI_SS_PIN = 5;

constexpr uint8_t SCREEN_WIDTH = 128;
constexpr uint8_t SCREEN_HEIGHT = 64;
constexpr uint8_t OLED_ADDRESS = 0x3C;

constexpr char WIFI_HOSTNAME[] = "DarkZero";
constexpr char WIFI_AP_SSID[] = "DarkZero-AP";
constexpr char WIFI_AP_PASSWORD[] = "darkzero123";
constexpr char WIFI_OTA_PASSWORD[] = "darkzero";
constexpr char WIFI_MQTT_TOPIC[] = "darkzero/status";