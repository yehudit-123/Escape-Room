// imu.cpp – קריאת MPU6050 ישירות מהרגיסטרים שלו, בעזרת ספריית Wire
#include "imu.h"
#include <Wire.h>

static const uint8_t MPU_ADDR      = 0x68;   // AD0 לא מחובר
static const uint8_t REG_PWR_MGMT1 = 0x6B;
static const uint8_t REG_ACCEL_X_H = 0x3B;
static const uint8_t REG_WHO_AM_I  = 0x75;

static bool injected = false;

static bool writeReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

bool imu_begin() {
  Wire.begin();
  Wire.setClock(400000);
  Wire.setWireTimeout(3000, true);   // אם החיישן מתנתק באמצע, I2C לא ייתקע לנצח
  if (injected) return false;
  if (!writeReg(REG_PWR_MGMT1, 0x00)) return false;   // יציאה ממצב שינה
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(REG_WHO_AM_I);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MPU_ADDR, (uint8_t)1) != 1) return false;
  uint8_t who = Wire.read();
  return who != 0x00 && who != 0xFF;
}

bool imu_readAccel(int16_t accel[3]) {
  if (injected) return false;
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(REG_ACCEL_X_H);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MPU_ADDR, (uint8_t)6) != 6) return false;
  for (uint8_t i = 0; i < 3; i++) {
    uint8_t hi = Wire.read();
    uint8_t lo = Wire.read();
    accel[i] = (int16_t)((hi << 8) | lo);   // שני בייטים -> מספר של 16 ביט
  }
  return true;
}

void imu_injectFault(bool on) {
  injected = on;
}
