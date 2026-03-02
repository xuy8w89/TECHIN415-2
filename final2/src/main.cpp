#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

/* ------------------ Sensor ------------------ */
#define SENSOR_PIN 0
#define SAMPLE_NUM 20

/* ------------------ Motor Pins ------------------ */
#define AIN1 D0
#define AIN2 D1
#define BIN1 D2
#define BIN2 D3

/* ------------------ Random UUID ------------------ */
#define SERVICE_UUID        "9f2d8c1a-4b63-4e12-9f3b-0a7e1c9d2e11"
#define CHARACTERISTIC_UUID "3c6b1e94-2a7f-4a5d-b8d4-7e1f3c9a0b55"

BLECharacteristic *pCharacteristic;
bool deviceConnected = false;

/* ------------------ Stepper Motor Parameters ------------------ */
int currentStep = 0;

int stepSequence[4][4] = {
  {1, 0, 1, 0},
  {0, 1, 1, 0},
  {0, 1, 0, 1},
  {1, 0, 0, 1}
};

class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
        deviceConnected = true;
        Serial.println("Device Connected");
    };

    void onDisconnect(BLEServer* pServer) {
        deviceConnected = false;
        Serial.println("Device Disconnected");
        pServer->startAdvertising();
    }
};

/* ------------------ Motor Control Functions ------------------ */

// Set coil states based on step index
void setStep(int stepIndex) {
  digitalWrite(AIN1, stepSequence[stepIndex][0]);
  digitalWrite(AIN2, stepSequence[stepIndex][1]);
  digitalWrite(BIN1, stepSequence[stepIndex][2]);
  digitalWrite(BIN2, stepSequence[stepIndex][3]);
}

// Move one step in given direction (1 or -1)
void stepMotor(int direction) {
  currentStep += direction;

  if (currentStep > 3) currentStep = 0;
  if (currentStep < 0) currentStep = 3;

  setStep(currentStep);
}

/* ------------------ Setup ------------------ */

void setup() {
    Serial.begin(115200);

    // Configure ADC resolution and attenuation
    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);

    // Configure motor pins as outputs
    pinMode(AIN1, OUTPUT);
    pinMode(AIN2, OUTPUT);
    pinMode(BIN1, OUTPUT);
    pinMode(BIN2, OUTPUT);

    /* BLE Initialization */
    BLEDevice::init("PressureMotorDevice");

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

/* ------------------ Main Loop ------------------ */

void loop() {

    /* ---- Read Pressure Sensor ---- */
    long sum = 0;
    for(int i = 0; i < SAMPLE_NUM; i++){
        sum += analogRead(SENSOR_PIN);
        delay(2);  // Small delay between samples
    }

    float raw = sum / (float)SAMPLE_NUM;
    float voltage = raw * 3.3 / 4095.0;

    /* ---- Control Motor Based on Pressure ---- */
    if (voltage > 1.5) {
        stepMotor(1);   // Rotate clockwise
    } else if (voltage > 0.5) {
        stepMotor(-1);  // Rotate counterclockwise
    }

    delayMicroseconds(2000);   // Control motor speed

    /* ---- Send Data via BLE ---- */
    if (deviceConnected) {
        char buffer[20];
        sprintf(buffer, "%.3f", voltage);

        pCharacteristic->setValue(buffer);
        pCharacteristic->notify();

        Serial.print("Sent Voltage: ");
        Serial.println(buffer);
    }

    delay(50);  // Loop delay
}