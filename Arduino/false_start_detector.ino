/*
  False Start Detection System for Athletics
  -----------------------------------------
  This program reads force sensor data using an ADS1256 24-bit ADC,
  performs tare and calibration operations, and streams real-time
  force measurements via Serial to a Python application.

  Hardware:
  - Arduino
  - ADS1256 ADC (SPI)
  - Force sensor / load cell

  Author: Andreas
*/

#include <SPI.h>
#include "ADS1256.h"

// ---------- Pin configuration ----------
#define CS_PIN   10
#define DRDY_PIN 9
#define RST_PIN  8

// ---------- ADC configuration ----------
ADS1256 adc(CS_PIN, DRDY_PIN, RST_PIN);

// ---------- Global variables ----------
float tareOffset = 0.0;
float calibrationFactor = 1.0;
bool isRecording = false;

// ---------- Function prototypes ----------
void tare();
void calibration();
void recordData();
float readAverageVoltage(int samples);

// ---------- Setup ----------
void setup() {
  Serial.begin(115200);
  while (!Serial);

  SPI.begin();

  adc.begin();
  adc.setGain(ADS1256_GAIN_1);
  adc.setDataRate(ADS1256_DRATE_1000SPS);

  Serial.println("False Start Detection System Ready");
  Serial.println("Commands:");
  Serial.println("T -> Tare");
  Serial.println("C -> Calibration");
  Serial.println("S -> Start recording");
}

// ---------- Main loop ----------
void loop() {
  if (Serial.available()) {
    char command = Serial.read();

    if (command == 'T') {
      tare();
    }
    else if (command == 'C') {
      calibration();
    }
    else if (command == 'S') {
      recordData();
    }
  }
}

// ---------- Tare function ----------
void tare() {
  Serial.println("Taring... Please ensure no load is applied.");

  delay(1000);

  tareOffset = readAverageVoltage(50);

  Serial.print("Tare offset set to: ");
  Serial.println(tareOffset, 6);
}

// ---------- Calibration function ----------
void calibration() {
  Serial.println("Calibration started.");
  Serial.println("Enter calibration weight in grams via Python.");

  while (!Serial.available());
  float calibrationWeight = Serial.parseFloat();

  delay(1000);

  float measuredVoltage = readAverageVoltage(50) - tareOffset;

  calibrationFactor = calibrationWeight / measuredVoltage;

  Serial.print("Calibration factor: ");
  Serial.println(calibrationFactor, 6);
}

// ---------- Data recording ----------
void recordData() {
  Serial.println("Recording started.");
  Serial.println("Time_ms,Force_g");

  unsigned long startTime = millis();

  while (true) {
    if (Serial.available()) {
      char stopCmd = Serial.read();
      if (stopCmd == 'Q') {
        Serial.println("Recording stopped.");
        break;
      }
    }

    unsigned long currentTime = millis() - startTime;
    float voltage = readAverageVoltage(10) - tareOffset;
    float force = voltage * calibrationFactor;

    Serial.print(currentTime);
    Serial.print(",");
    Serial.println(force, 3);

    delay(10);
  }
}

// ---------- Voltage averaging ----------
float readAverageVoltage(int samples) {
  float sum = 0.0;

  for (int i = 0; i < samples; i++) {
    adc.waitDRDY();
    long rawValue = adc.readCurrentChannel();
    float voltage = adc.convertToVoltage(rawValue);
    sum += voltage;
  }

  return sum / samples;
}
