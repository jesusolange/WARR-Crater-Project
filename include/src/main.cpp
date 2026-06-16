#include <Arduino.h>
#include "lib_includes.h"

//definition of tasks for rover states
[[noreturn]] void task_measure_rail_data(void *parameter);

void setup() {
    Serial.begin(115200);
    xTaskCreatePinnedToCore(task_measure_rail_data, "measure rail data", 8192,
                            nullptr, 1, nullptr, 1);
    xTaskCreatePinnedToCore(task_measure_temperature, "measure temperature", 8192,
                            nullptr, 1, nullptr, 1);
}

void loop() {
// write your code here
}

[[noreturn]] void task_measure_rail_data(void *parameter) {
    for (;;) {
        //measure rail data
        vTaskDelay(100/portTICK_PERIOD_MS);
    }
}