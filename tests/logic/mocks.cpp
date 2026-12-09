#include "Arduino.h"
#include "hal.h"
#include "imu.h"
uint32_t fake_ms = 0;
FakeSerial Serial;
int pots[3] = {100, 200, 300};
uint32_t keys = 0;
uint8_t wires = 7;
bool wireEvent = false;
bool led = false;
bool imuPresent = true, imuInjected = false;
int16_t accel[3] = {0, 0, 16384};
void hal_begin(){}
int hal_readPot(uint8_t i){ return pots[i]; }
uint32_t hal_scanKeys(){ return keys; }
uint8_t hal_readWires(){ return wires; }
bool hal_takeWireEvent(uint32_t &t){ bool e = wireEvent; wireEvent = false; t = fake_ms*1000UL; return e; }
void hal_led(bool on){ led = on; }
bool imu_begin(){ return imuPresent && !imuInjected; }
bool imu_readAccel(int16_t a[3]){ if(!imuPresent||imuInjected) return false; for(int i=0;i<3;i++) a[i]=accel[i]; return true; }
void imu_injectFault(bool on){ imuInjected = on; }
