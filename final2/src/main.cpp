#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

#define SENSOR_PIN 0
#define SAMPLE_NUM 20

BLECharacteristic *pCharacteristic;
bool deviceConnected = false;

// 自定义 UUID
#define SERVICE_UUID        "12345678-1234-1234-1234-1234567890ab"
#define CHARACTERISTIC_UUID "abcd1234-5678-1234-5678-1234567890ab"

class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
        deviceConnected = true;
    };

    void onDisconnect(BLEServer* pServer) {
        deviceConnected = false;
    }
};

void setup() {
    Serial.begin(115200);

    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);

    // 初始化 BLE
    BLEDevice::init("PressureDevice");
    BLEServer *pServer = BLEDevice::createServer();
    pServer->setCallbacks(new MyServerCallbacks());

    BLEService *pService = pServer->createService(SERVICE_UUID);

    pCharacteristic = pService->createCharacteristic(
                        CHARACTERISTIC_UUID,
                        BLECharacteristic::PROPERTY_NOTIFY
                      );

    pCharacteristic->addDescriptor(new BLE2902());

    pService->start();
    pServer->getAdvertising()->start();

    Serial.println("Waiting for BLE connection...");
}

void loop() {

    long sum = 0;

    for(int i = 0; i < SAMPLE_NUM; i++){
        sum += analogRead(SENSOR_PIN);
        delay(2);
    }

    float raw = sum / (float)SAMPLE_NUM;
    float voltage = raw * 3.3 / 4095.0;

    if (deviceConnected) {

        char buffer[20];
        sprintf(buffer, "%.3f", voltage);

        pCharacteristic->setValue(buffer);
        pCharacteristic->notify();

        Serial.print("Sent Voltage: ");
        Serial.println(buffer);
    }

    delay(100);
}