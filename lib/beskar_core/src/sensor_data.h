#pragma once
// Everything the loop collects, one instance (currentSensorData, src/main.cpp).
// Plain C++ with no Arduino dependency, so the native unit tests can build it.
struct SensorData {
  float frontProximityCm;
  float rearProximityCm;
  float accelX, accelY, accelZ;
  float gyroX, gyroY, gyroZ;
  float temperature; // MPU6050 internal temperature
  float hbridge1Voltage, hbridge1Current;
  float hbridge2Voltage, hbridge2Current;
  float bldcVoltage, bldcCurrent;
  float power24vVoltage, power24vCurrent; // the 24 V supply (read from the BLDC INA219)
  int hall_state_a, hall_state_b, hall_state_c; // Raw Hall sensor states
  float bldc_rpm;
};
