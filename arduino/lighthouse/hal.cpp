// hal.cpp – מימוש שכבת החומרה
#include "hal.h"
#include "config.h"
#include <util/atomic.h>

// ---------- מידע משותף בין הפסיקה ללולאה הראשית ----------
// volatile: הקומפיילר יקרא מהזיכרון בכל פעם. זה לא מבטיח קריאה אטומית של 32 ביט,
// ולכן הקריאה בלולאה נעשית בתוך ATOMIC_BLOCK (הפסיקות כבויות לרגע).
static volatile bool     wireEventPending = false;
static volatile uint32_t wireEventUs      = 0;

// פסיקת Pin Change של פורט B (פינים 8–13). מופעלת רק לביטים של החוטים (PCMSK0).
// ISR קצר: רק רושם שהיה שינוי ומתי. כל העיבוד קורה בלולאה הראשית.
ISR(PCINT0_vect) {
  if (!wireEventPending) wireEventUs = micros();
  wireEventPending = true;
}

void hal_begin() {
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);

  for (uint8_t r = 0; r < 5; r++) pinMode(PIN_ROW[r], INPUT);          // שורות "כבויות"
  for (uint8_t c = 0; c < 4; c++) pinMode(PIN_COL[c], INPUT_PULLUP);   // עמודות נקראות
  for (uint8_t w = 0; w < 3; w++) pinMode(PIN_WIRE[w], INPUT_PULLUP);  // חוט ל-GND = LOW

  // הפעלת פסיקת Pin Change לשלושת החוטים, ישירות ברגיסטרים:
  // PCMSK0 – אילו פינים בפורט B מעוררים פסיקה. PCICR – הפעלת קבוצת הפסיקה של פורט B.
  PCMSK0 |= _BV(PCINT2) | _BV(PCINT3) | _BV(PCINT4);   // D10, D11, D12
  PCIFR   = _BV(PCIF0);                                 // ניקוי דגל ישן
  PCICR  |= _BV(PCIE0);
}

int hal_readPot(uint8_t i) {
  return analogRead(PIN_POT[i]);
}

// מורידים שורה אחת ל-LOW בכל פעם, ובודקים איזו עמודה "נמשכה" ל-LOW
uint32_t hal_scanKeys() {
  uint32_t pressed = 0;
  for (uint8_t r = 0; r < 5; r++) {
    pinMode(PIN_ROW[r], OUTPUT);
    digitalWrite(PIN_ROW[r], LOW);
    delayMicroseconds(10);
    for (uint8_t c = 0; c < 4; c++) {
      if (digitalRead(PIN_COL[c]) == LOW) pressed |= (1UL << (r * 4 + c));
    }
    pinMode(PIN_ROW[r], INPUT);
  }
  return pressed;
}

// קריאה אחת של רגיסטר PINB נותנת את שלושת החוטים באותו רגע
uint8_t hal_readWires() {
  uint8_t pinb = PINB;
  uint8_t mask = 0;
  for (uint8_t i = 0; i < 3; i++) {
    if (!(pinb & _BV(WIRE_BIT[i]))) mask |= (1 << i);   // LOW = מחובר ל-GND
  }
  return mask;
}

bool hal_takeWireEvent(uint32_t &whenUs) {
  bool pending;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    pending = wireEventPending;
    whenUs = wireEventUs;
    wireEventPending = false;
  }
  return pending;
}

void hal_led(bool on) {
  digitalWrite(PIN_LED, on ? HIGH : LOW);
}
