// hal.h – שכבת החומרה: כל גישה לפינים ולרגיסטרים עוברת דרך הפונקציות האלה
#pragma once
#include <Arduino.h>

void     hal_begin();
int      hal_readPot(uint8_t i);                  // 0..1023 (ADC)
uint32_t hal_scanKeys();                          // ביט r*4+c דולק = המקש בשורה r ועמודה c לחוץ
uint8_t  hal_readWires();                         // ביט i דולק = חוט i מחובר
bool     hal_takeWireEvent(uint32_t &whenUs);     // האם הייתה פסיקה של חוט מאז הקריאה הקודמת
void     hal_led(bool on);
