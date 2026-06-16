#include "temperature_measurement.h"

double interpolate(const float *digits, const float *temperature, float correctedVoltageDigits) {
  if (correctedVoltageDigits <= digits[0]) return temperature[0];
  if (correctedVoltageDigits >= digits[TABLE_SIZE - 1]) return temperature[TABLE_SIZE - 1];

  for (size_t i = 1; i < TABLE_SIZE; i++) {
    if (correctedVoltageDigits < digits[i]) {
      float x0 = digits[i - 1];
      float x1 = digits[i];
      float y0 = temperature[i - 1];
      float y1 = temperature[i];
      return y0 + (y1 - y0) * (correctedVoltageDigits - x0) / (x1 - x0);
    }
  }
  return -100; // Should never reach here,
}

double perform_temperature_measurement() {
    // Buffer to receive data from the sensor
    uint8_t receiveBuffer[4] = {0, 0, 0, 0};

    // DO NOT USE Wire.beginTransmission() here, it is not needed and will cause issues
    Wire.requestFrom(I2C_ADDR, I2C_LENGTH);
    for (int i = 0; i < I2C_LENGTH && Wire.available(); i++) {
      receiveBuffer[i] = Wire.read();
    }
    // DO NOT USE Wire.endTransmission() here, it is not needed and will cause issues
    // decode the data
    uint32_t thermoVoltage = (receiveBuffer[0] << 8) | receiveBuffer[1];
    uint32_t rawTemperature = (receiveBuffer[2] << 8) | receiveBuffer[3];

    // Check for errors
    if (thermoVoltage & 0x8000 || rawTemperature & 0x8000) {
      Serial.println("[ERROR] Sensor error detectado.");
      return -100;
    }

    // Clear error bits
    thermoVoltage &= 0x7FFF;
    rawTemperature &= 0x7FFF;

    // Calculation of the provisional temperature
    float provisTemperature = (rawTemperature / 256.0f) - 32.0f;
    float correctedThermoVoltage = thermoVoltage + 39.7f * provisTemperature;

    // Interpolation to obtain the final temperature
    double temperature = interpolate(thermovoltageDigits, temperaturesPoints, correctedThermoVoltage);

    //TODO: Remove Serial prints and replace with appropriate logging or handle data in task below
    Serial.print("Raw Temperature Value: ");
    Serial.println(rawTemperature);

    Serial.print("Provisional Temperature: ");
    Serial.println(provisTemperature);

    Serial.print("Corrected Thermovoltage: ");
    Serial.println(correctedThermoVoltage);

    Serial.print("Final Temperature Value: ");
    Serial.println(temperature);

    return temperature;
}

[[noreturn]] void task_measure_temperature(void *parameters) {
    double current_measured_temperature;
    while(true) {
        current_measured_temperature = perform_temperature_measurement();
        //process measured temperature
        vTaskDelay(REPEAT_INTERVAL/portTICK_PERIOD_MS);
    }
}




