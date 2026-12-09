// config.h – כל ההגדרות של החומרה והתזמון במקום אחד
#pragma once
#include <Arduino.h>

// ---------- פינים ----------
const uint8_t PIN_POT[3]  = {A0, A1, A2};       // חדר השעונים: לונדון, ניו יורק, טוקיו (ADC)
const uint8_t PIN_ROW[5]  = {2, 3, 4, 5, A3};   // 4 שורות המקלדת + "שורה" של 4 הכפתורים הצבעוניים
const uint8_t PIN_COL[4]  = {6, 7, 8, 9};       // 4 עמודות, משותפות למקלדת ולכפתורים
const uint8_t PIN_WIRE[3] = {10, 11, 12};       // חוטי החידה: כחול, אדום, צהוב (PB2, PB3, PB4)
const uint8_t PIN_LED     = 13;                 // לד המגדלור (וגם הלד L שעל הלוח)
// A4 = SDA, A5 = SCL: חיישן התנועה MPU6050 ב-I2C

// מסכת הביטים של החוטים ברגיסטר PINB / PCMSK0
const uint8_t WIRE_BIT[3] = {PB2, PB3, PB4};

// ---------- UART ----------
const uint32_t SERIAL_BAUD = 115200;
const uint8_t  LINE_MAX    = 24;      // אורך מקסימלי של פקודה (כולל סוף מחרוזת)

// ---------- תזמון (מילי-שניות) ----------
const uint16_t KEY_SCAN_MS       = 5;     // סריקת מקלדת וכפתורים: 200 פעמים בשנייה
const uint16_t KEY_DEBOUNCE_MS   = 20;    // לחיצה נחשבת רק אחרי 20ms יציבים
const uint16_t POT_PERIOD_MS     = 40;    // דגימת חוגות: 25 פעמים בשנייה
const uint8_t  POT_DELTA         = 4;     // שולחים רק אם הערך זז ב-4 לפחות (מתוך 1023)
const uint16_t IMU_PERIOD_MS     = 20;    // דגימת חיישן התנועה: 50 פעמים בשנייה
const uint16_t WIRE_DEBOUNCE_MS  = 30;    // אחרי פסיקה של חוט: מחכים 30ms לייצוב
const uint16_t WIRE_POLL_MS      = 100;   // גיבוי: בדיקת חוטים גם בלי פסיקה
const uint16_t HOST_TIMEOUT_MS   = 2500;  // בלי T מהמחשב 2.5 שניות = המשחק לא רץ
const uint16_t IMU_RETRY_MS      = 1000;  // בזמן תקלה: ניסיון לחבר את החיישן מחדש כל שנייה
const uint8_t  IMU_MAX_FAILS     = 3;     // 3 קריאות כושלות ברצף = תקלה
const uint16_t SHAKE_COOLDOWN_MS = 2000;  // אחרי טלטול: לא מדווחים שוב במשך 2 שניות
const uint16_t SHAKE_LIMIT_MG    = 900;   // סטייה של 0.9g מכוח הכובד = טלטול
const uint8_t  SHAKE_SAMPLES     = 3;     // כמה דגימות ברצף מעל הסף (3 = 60ms) כדי שזה ייחשב טלטול

// ---------- יעדי תגובה (לבדיקה ולדוח) ----------
// לחיצה על מקש/כפתור -> הודעה למחשב: עד 50ms
// שליפת חוט -> הודעה למחשב: עד 50ms
// טלטול -> הודעה למחשב: עד 100ms
