#include <Arduino.h>

#define SENSOR_PIN 0   // GPIO0 (ADC1_CH0)

void setup() {
    Serial.begin(115200);

    analogReadResolution(12);      // 12-bit ADC (0~4095)
    analogSetAttenuation(ADC_11db); // 允许读取 0~3.3V
}

void loop() {

    int raw = analogRead(SENSOR_PIN);

    float voltage = raw * 3.3 / 4095.0;

    Serial.print("ADC Raw: ");
    Serial.print(raw);
    Serial.print("  Voltage: ");
    Serial.println(voltage, 4);

    delay(200);
}