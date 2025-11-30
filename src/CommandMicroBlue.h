#pragma once

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLE2902.h>
#include <BLEServer.h>
#include <map>

#include "CommandIdEnum.h"
#include "TypeArrayUtils.h"
#include "rtos/RTOSTaskWrapper.h"
#include "rtos/RTOSSupplyUtils.h"

#define SERVICE_UUID           "6E400011-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_RX "6E400012-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_TX "6E400013-B5A3-F393-E0A9-E50E24DCCA9E"

#define KEEP_ALIVE_INTERVAL_MS 3000
#define AUTO_RECONNECT_INTERVAL_MS    3000

const String ALPHANUMERIC_CHARS = "abcdefghijklmnopqrstuvwxyz,ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890";

template<typename T>
class CommandMicroBlue;

template<typename T>
class ServerCallbackDelegate final : public BLEServerCallbacks {
private:
    CommandMicroBlue<T> *owner = nullptr;

public:
    explicit ServerCallbackDelegate(CommandMicroBlue<T> *owner) : owner(owner) {
    }

    void onConnect(BLEServer *p) override {
        if (owner != nullptr) {
            owner->onConnect();
        }
    }

    void onDisconnect(BLEServer *p) override {
        if (owner != nullptr) {
            owner->onDisconnect();
        }
    }
};

template<typename T>
class CharacteristicCallbackDelegate : public BLECharacteristicCallbacks {
private:
    CommandMicroBlue<T> *owner = nullptr;

public:
    explicit CharacteristicCallbackDelegate(CommandMicroBlue<T> *owner) : owner(owner) {
    }

    void onWrite(BLECharacteristic *pCharacteristic) override {
        String message = pCharacteristic->getValue().c_str();
        String key = "";
        String value = "";
        int counter = 0;

        for (int i = 0; i < message.length(); i++) {
            if (ALPHANUMERIC_CHARS.indexOf(message[i]) == -1) {
                counter++;
            }
            if (counter == 1 && i > 0) {
                key.concat(message[i]);
            } else if (counter == 2 && i > key.length() + 1) {
                value.concat(message[i]);
            } else if (key.length() > 0 && value.length() > 0) {
                if (owner) {
                    owner->consumeRxData(key, value);
                }
            }
        }
    }
};

template<typename T>
class CommandMicroBlue : public RTOSTaskWrapper {
    static_assert(is_frame_data_value<T>::value,
                  "BLETransport<T>: T must be trivially copyable, Arduino String, or std::string");
    static_assert(std::is_default_constructible<T>::value,
                  "BLETransport<T>: T must have a public default constructor (T()).");

    friend ServerCallbackDelegate<T>;
    friend CharacteristicCallbackDelegate<T>;

public:
    explicit CommandMicroBlue(std::map<String, CommandIdEnum> commandMapping, String bleName = "NB-DIY")
        : RTOSTaskWrapper("BLETransport", [this]() { this->setup(); }, [this]() { this->loop(); }),
          bleName(std::move(bleName)),
          commandMapping(std::move(commandMapping)) {
    }

private:
    BLEServer *p_Server = nullptr;
    BLECharacteristic *p_TxCharacteristic = nullptr;
    String bleName;
    std::map<String, CommandIdEnum> commandMapping;
    volatile bool isConnected = false;

    void setup() {
        BLEDevice::init(bleName.c_str());
        p_Server = BLEDevice::createServer();
        p_Server->setCallbacks(new ServerCallbackDelegate<T>(this));

        BLEService *pService = p_Server->createService(SERVICE_UUID);

        p_TxCharacteristic = pService->createCharacteristic(
            CHARACTERISTIC_UUID_TX,
            BLECharacteristic::PROPERTY_NOTIFY
        );
        p_TxCharacteristic->addDescriptor(new BLE2902());

        BLECharacteristic *pRxCharacteristic = pService->createCharacteristic(
            CHARACTERISTIC_UUID_RX,
            BLECharacteristic::PROPERTY_WRITE
        );
        pRxCharacteristic->setCallbacks(new CharacteristicCallbackDelegate<T>(this));

        pService->start();
        p_Server->getAdvertising()->start();
    }

    void loop() {
        keepAlive();
        autoReconnect();
        // consumeTxData();
    }

    void onConnect() {
        isConnected = true;
#ifdef LOG_DEBUG
        Serial.print("BleTransport::onConnect");
        Serial.print(", bleName: ");
        Serial.print(bleName);
        Serial.println();
#endif
    }

    void onDisconnect() {
        isConnected = false;
#ifdef LOG_DEBUG
        Serial.print("BleTransport::onDisconnect");
        Serial.print(", bleName: ");
        Serial.print(bleName);
        Serial.println();
#endif
    }

    void keepAlive() {
        static uint8_t value = 0;
        static unsigned long lastKeepAliveFrameTimeMs = millis();
        if (millis() - lastKeepAliveFrameTimeMs > KEEP_ALIVE_INTERVAL_MS) {
            if (isConnected && p_TxCharacteristic != nullptr) {
                lastKeepAliveFrameTimeMs = millis();
                p_TxCharacteristic->setValue(&value, 1);
                p_TxCharacteristic->notify();
                value = (value + 1) % 255;
            }
        }
    }

    void autoReconnect() {
        static unsigned long lastAutoConnectFrameTimeMs = millis();
        if (millis() - lastAutoConnectFrameTimeMs > AUTO_RECONNECT_INTERVAL_MS) {
            if (p_Server != nullptr) {
                lastAutoConnectFrameTimeMs = millis();
                p_Server->startAdvertising();
            }
        }
    }

    void doSendData(uint8_t *data, size_t size) {
        if (isConnected && p_TxCharacteristic != nullptr) {
            p_TxCharacteristic->setValue(data, size);
        }
    }

    void consumeRxData(const String &key, const String &value) {
        if (key == "" || value == "") {
            return;
        }
        if (commandMapping.find(key) == commandMapping.end()) {
#ifdef LOG_DEBUG
            Serial.print("BleTransport::consume, no mapping key!");
            Serial.print(", key: ");
            Serial.print(key);
            Serial.print(", value: ");
            Serial.print(value);
            Serial.println();
#endif
            return;
        }
        const std::pair<const uint8_t * const, size_t> valuePair = TypeArrayUtils<String>::obj2BytesPoint(value);
        RTOSSupplyUtils::sendMessageBufferTask(commandMapping[key], valuePair.first, valuePair.second);
    }
};
