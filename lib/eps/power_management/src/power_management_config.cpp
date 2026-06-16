#include "power_management_config.h"

float rawAdcCurrent [51] = {0.007, 0.016, 0.027, 0.038, 0.053, 0.062, 0.074, 0.084, 0.096, 0.107, 
                     0.12, 0.128, 0.14, 0.151, 0.162, 0.175, 0.185, 0.197, 0.209, 0.22, 
                     0.232, 0.242, 0.254, 0.265, 0.276, 0.289, 0.303, 0.314, 0.325, 0.336, 
                     0.348, 0.36, 0.373, 0.382, 0.394, 0.404, 0.416, 0.428, 0.439, 0.451, 
                     0.461, 0.473, 0.484, 0.497, 0.507, 0.518, 0.53, 0.544, 0.555, 0.565, 0.578};

float batteryCurrentValue [51] = {0.118, 0.281, 0.465, 0.64, 0.834, 1.031, 1.24, 1.409, 1.609, 1.793, 
                    2.003, 2.15, 2.343, 2.531, 2.721, 2.924, 3.093, 3.29, 3.481, 3.681, 
                    3.871, 4.046, 4.234, 4.431, 4.612, 4.831, 5.062, 5.246, 5.421, 5.615, 
                    5.809, 6.003, 6.215, 6.378, 6.568, 6.746, 6.953, 7.15, 7.324, 7.521, 
                    7.696, 7.893, 8.074, 8.29, 8.449, 8.659, 8.84, 9.065, 9.262, 9.421, 9.621};

float rawAdcVoltageValue [21] = {-2.52, -2.44, -2.2, -1.95, -1.71, -1.45, -1.22, -0.96, -0.74, -0.48, -0.25, 0, 0.23, 0.47, 0.71, 0.95, 1.18, 1.41, 1.63, 1.86, 2.08};
int batteryVoltageValue [21] = {40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60};


float printBatteryVoltage(float measuredVoltage){

    return 0.0106*measuredVoltage*measuredVoltage + 4.2228*measuredVoltage + 51.066;
  
}

float printBatteryVoltage_interpolation(float measuredVoltage){                   //Use quadratic interpolation for approximating Battery Voltage
    if (measuredVoltage <= rawAdcVoltageValue[0]) {
        return batteryVoltageValue[0];
    } else if (measuredVoltage >= rawAdcVoltageValue[20]) {
        return batteryVoltageValue[20];
    }
    
     for (int i = 1; i < 20; i++) {
        if (measuredVoltage >= rawAdcVoltageValue[i - 1] && measuredVoltage <= rawAdcVoltageValue[i + 1]) {
            float x0 = rawAdcVoltageValue[i - 1];
            float x1 = rawAdcVoltageValue[i];
            float x2 = rawAdcVoltageValue[i + 1];
            float y0 = batteryVoltageValue[i - 1];
            float y1 = batteryVoltageValue[i];
            float y2 = batteryVoltageValue[i + 1];

            // Coefficients of the quadratic polynomial
            float a = (y0 / ((x0 - x1) * (x0 - x2))) + (y1 / ((x1 - x0) * (x1 - x2))) + (y2 / ((x2 - x0) * (x2 - x1)));
            float b = (-y0 * (x1 + x2) / ((x0 - x1) * (x0 - x2))) + (-y1 * (x0 + x2) / ((x1 - x0) * (x1 - x2))) + (-y2 * (x0 + x1) / ((x2 - x0) * (x2 - x1)));
            float c = (y0 * x1 * x2 / ((x0 - x1) * (x0 - x2))) + (y1 * x0 * x2 / ((x1 - x0) * (x1 - x2))) + (y2 * x0 * x1 / ((x2 - x0) * (x2 - x1)));

            // Calculate the interpolated value
            return a * measuredVoltage * measuredVoltage + b * measuredVoltage + c;
        }
    }

    
    return batteryVoltageValue[0];
}

float printBatteryVoltage_CubicSplineInterpolation(float measuredVoltage) {
    if (measuredVoltage <= rawAdcVoltageValue[0]) {
        return batteryVoltageValue[0];
    } else if (measuredVoltage >= rawAdcVoltageValue[20]) {
        return batteryVoltageValue[20];
    }

    const int n = 21; 
    float h[n - 1], alpha[n - 1], l[n], mu[n], z[n], c[n], b[n - 1], d[n - 1];

    for (int i = 0; i < n - 1; i++) {
        h[i] = rawAdcVoltageValue[i + 1] - rawAdcVoltageValue[i];
    }

    for (int i = 1; i < n - 1; i++) {
        alpha[i] = (3 / h[i]) * (batteryVoltageValue[i + 1] - batteryVoltageValue[i]) - (3 / h[i - 1]) * (batteryVoltageValue[i] - batteryVoltageValue[i - 1]);
    }

    l[0] = 1;
    mu[0] = 0;
    z[0] = 0;

    for (int i = 1; i < n - 1; i++) {
        l[i] = 2 * (rawAdcVoltageValue[i + 1] - rawAdcVoltageValue[i - 1]) - h[i - 1] * mu[i - 1];
        mu[i] = h[i] / l[i];
        z[i] = (alpha[i] - h[i - 1] * z[i - 1]) / l[i];
    }
    l[n - 1] = 1;
    z[n - 1] = 0;
    c[n - 1] = 0;

    for (int j = n - 2; j >= 0; j--) {
        c[j] = z[j] - mu[j] * c[j + 1];
        b[j] = (batteryVoltageValue[j + 1] - batteryVoltageValue[j]) / h[j] - h[j] * (c[j + 1] + 2 * c[j]) / 3;
        d[j] = (c[j + 1] - c[j]) / (3 * h[j]);
    }

    for (int i = 0; i < n - 1; i++) {
        if (measuredVoltage >= rawAdcVoltageValue[i] && measuredVoltage <= rawAdcVoltageValue[i + 1]) {
            float x = measuredVoltage - rawAdcVoltageValue[i];
            return batteryVoltageValue[i] + b[i] * x + c[i] * x * x + d[i] * x * x * x;
        }
    }

    return batteryVoltageValue[0];
}

bool trip(float pastCurrents[]){
    bool batSwitch = true;                                            //batSwitch true means, supply does not have to be tripped
    float averageCurrent3 = 0;                                        //average current of last 3 iterations (300ms)
    float averageCurrent6 = 0;                                        //average current of last 6 iterations (600ms)
    float averageCurrent9 = 0;                                        //average current of last 9 iterations (900ms)
    float averageCurrent14 = 0;                                       //average current of last 14 iterations (1400ms)
    float sum = 0;

    for (int i = 0; i < 3; ++i) {
        sum += pastCurrents[i];
    }
    averageCurrent3 = sum/3;
    double tripAvg3 = printTripTime(averageCurrent3);

    for (int i = 0; i < 6; ++i) {
        sum += pastCurrents[i];
    }
    averageCurrent6 = sum/6;
    double tripAvg6 = printTripTime(averageCurrent6);

    for (int i = 0; i < 9; ++i) {
        sum += pastCurrents[i];
    }
    averageCurrent9 = sum/9;
    double tripAvg9 = printTripTime(averageCurrent9);

    for (int i = 0; i < 14; ++i) {
        sum += pastCurrents[i];                                                     //sums last n current values together
    }
    averageCurrent14 = sum/14;                                                  //gets average value of last n current value
    double tripAvg14 = printTripTime(averageCurrent14);                          //gives trip time of the average current value

    if(tripAvg3<0.3){                                                           //checks whether triptime is smaller than time passed
        batSwitch = false;                                                        //if yes, then supply is cut off
    }else if(tripAvg6<0.6){
        batSwitch = false;
    }else if(tripAvg9<0.9){
        batSwitch = false;
    }else if(tripAvg14<1.4){
        batSwitch = false;
    }

    return batSwitch;

}

double printTripTime(float batteryCurrent){
    if(batteryCurrent>5){
      return 0.0515/(pow((batteryCurrent / 5), 1.1)-1) + 0.114;                               //Function is just defined like that
    } else {
      return 1000;
    }
}

double printSoC(float batteryVoltageValue){
  if(batteryVoltageValue > 54.4){
  return 3.125*batteryVoltageValue - 80;          
  } else {
  return 21.875*batteryVoltageValue - 1100;
  }
}

float printMissionDuration(float pastCurrents[]){
  float sum = 0;
  for (int i = 0; i < 10; ++i) {
    sum += pastCurrents[i];
  }
  float averageCurrent = sum/10;
  float remainingTime = (7.92/averageCurrent)*60;                 //time in minutes
  return remainingTime;
}