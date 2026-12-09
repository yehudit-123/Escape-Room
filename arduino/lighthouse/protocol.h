// protocol.h – התקשורת עם המחשב (UART, 115200)
#pragma once
#include <Arduino.h>

void proto_begin();
void proto_poll();   // קורא תווים, מרכיב שורה, בודק אותה ומפעיל את הפקודה

// פקודות תקינות מהמחשב (המימוש באפליקציה, lighthouse.ino)
void app_onTime(uint16_t seconds);   // T,<0..5999>  – פעימת "המשחק רץ"
void app_onLamp(bool on);            // L,0 / L,1    – לד המגדלור
void app_onStatusRequest();          // S            – שלח את כל המצב
void app_onStateQuery();             // ?            – איזה מצב עכשיו
void app_onFaultInject(bool on);     // F,0 / F,1    – הזרקת תקלה לבדיקה
void app_onDebug(bool on);           // D,0 / D,1    – דיווחי זמני תגובה

// הודעות לקופסה -> מחשב
void proto_sendLine(const char *text);
void proto_sendPots(const int v[3]);
void proto_sendKey(char key);
void proto_sendButton(uint8_t index);
void proto_sendWires(uint8_t mask);
void proto_sendShake();
void proto_sendState(const char *name);
void proto_sendError(const char *code);
void proto_sendLatency(char kind, uint32_t us);
