// imu.h – חיישן התנועה MPU6050 ב-I2C
#pragma once
#include <Arduino.h>

bool imu_begin();                       // מעיר את החיישן ובודק שהוא עונה
bool imu_readAccel(int16_t accel[3]);   // תאוצה ב-3 צירים (16384 = 1g). false = תקלת I2C
void imu_injectFault(bool on);          // לבדיקות: מדמה חיישן מנותק
