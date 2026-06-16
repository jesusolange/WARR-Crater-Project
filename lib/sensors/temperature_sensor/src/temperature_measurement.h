#ifndef EXPLORATION_ESP32_FIRMWARE_TEMPERATURE_MEASUREMENT_H
#define EXPLORATION_ESP32_FIRMWARE_TEMPERATURE_MEASUREMENT_H

#include <Arduino.h>
#include <Wire.h> //lo usamos para manejar la comunicacion con el I1C
// TODO: Add check if Wire was started before starting task
// allows communication via SDA and SCL
// I2C Configuration
#define SDA_PIN 21 // sda
#define SCL_PIN 22   // scl
#define I2C_ADDR 0x78 // I2C address of the sensor
#define I2C_LENGTH 4  // 4 bytes
#define REPEAT_INTERVAL 200 //ms

// Tablas de corrección
//son tablas para calcular la temperatura
const float thermovoltageDigits[] = {6609, 8946, 10611, 12500, 14523, 16596, 20638, 24709, 28897}; // lista de valores que el voltaje devuelve
const float temperaturesPoints[] = {-200.0, -100.0, -50.0, 0.0, 50.0, 100.0, 200.0, 300.0, 400.0};//lista de valores correspondentes a la tabla anterior
#define TABLE_SIZE sizeof(thermovoltageDigits) / sizeof(thermovoltageDigits[0]) //num de elementos en tabla
static unsigned long lastTime = 0;

/**
 * @brief Interpolates a temperature value based on corrected voltage digits.
 *
 * This function performs linear interpolation to calculate the temperature
 * corresponding to a given corrected voltage digit value. It uses a lookup
 * table of voltage digits and corresponding temperatures.
 *
 * @param digits Array of voltage digit values.
 * @param temperature Array of temperature values corresponding to the voltage digits.
 * @param correctedVoltageDigits The corrected voltage digit value to interpolate.
 * @return The interpolated temperature value, or -100 if an error occurs.
 */
double interpolate(const float*, const float*, float);

/**
 * @brief Performs a temperature measurement using data from a sensor.
 *
 * This function reads data from a sensor via I2C, decodes the data, checks for errors,
 * and calculates the final temperature using interpolation.
 *
 * @return The final temperature value as double. Returns -100 if a sensor error is detected.
 */
double perform_temperature_measurement();

/**
 * @brief Task function to measure temperature.
 *
 * This function is a FreeRTOS task that continuously measures the temperature
 * using the perform_temperature_measurement() function. It delays for a specified
 * interval between measurements.
 *
 * @param parameter Unused task parameter.
 */
[[noreturn]] void task_measure_temperature(void*);

#endif //EXPLORATION_ESP32_FIRMWARE_TEMPERATURE_MEASUREMENT_H
