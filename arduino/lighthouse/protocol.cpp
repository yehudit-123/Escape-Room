// protocol.cpp – קריאה ובדיקה של פקודות, ושליחת הודעות
#include "protocol.h"
#include "config.h"

static char    line[LINE_MAX];
static uint8_t lineLen  = 0;
static bool    overflow = false;

void proto_begin() {
  Serial.begin(SERIAL_BAUD);
}

// מספר שלם חיובי בלבד, ספרות בלבד, עד 4 ספרות
static bool parseNumber(const char *s, uint16_t &out) {
  uint8_t n = 0;
  uint16_t v = 0;
  if (*s == '\0') return false;
  while (*s) {
    if (*s < '0' || *s > '9' || ++n > 4) return false;
    v = v * 10 + (*s - '0');
    s++;
  }
  out = v;
  return true;
}

// פקודה עם ארגומנט 0 או 1, למשל "L,1"
static bool parseFlag(const char *s, bool &out) {
  if ((s[0] == '0' || s[0] == '1') && s[1] == '\0') { out = (s[0] == '1'); return true; }
  return false;
}

static void handleLine() {
  bool flag;
  uint16_t num;
  if (strcmp(line, "S") == 0) { app_onStatusRequest(); return; }
  if (strcmp(line, "?") == 0) { app_onStateQuery(); return; }
  if (lineLen >= 2 && line[1] == ',') {
    const char *arg = line + 2;
    switch (line[0]) {
      case 'T': if (parseNumber(arg, num) && num <= 5999) { app_onTime(num); return; } break;
      case 'L': if (parseFlag(arg, flag)) { app_onLamp(flag);        return; } break;
      case 'F': if (parseFlag(arg, flag)) { app_onFaultInject(flag); return; } break;
      case 'D': if (parseFlag(arg, flag)) { app_onDebug(flag);       return; } break;
      default:  proto_sendError("CMD"); return;
    }
    proto_sendError("ARG");   // הפקודה מוכרת, הערך לא תקין
    return;
  }
  proto_sendError("CMD");
}

void proto_poll() {
  while (Serial.available() > 0) {
    char ch = Serial.read();
    if (ch == '\n' || ch == '\r') {
      if (overflow)          proto_sendError("LEN");   // שורה ארוכה מדי נזרקת כולה
      else if (lineLen > 0) { line[lineLen] = '\0'; handleLine(); }
      lineLen = 0;
      overflow = false;
    } else if (lineLen < LINE_MAX - 1) {
      line[lineLen++] = ch;
    } else {
      overflow = true;                                 // לא כותבים מעבר לגבול המאגר
    }
  }
}

void proto_sendLine(const char *text) { Serial.println(text); }

void proto_sendPots(const int v[3]) {
  Serial.print('P');
  for (uint8_t i = 0; i < 3; i++) { Serial.print(','); Serial.print(v[i]); }
  Serial.println();
}
void proto_sendKey(char key)        { Serial.print("K,"); Serial.println(key); }
void proto_sendButton(uint8_t i)    { Serial.print("B,"); Serial.println(i); }
void proto_sendWires(uint8_t mask) {
  Serial.print('W');
  for (uint8_t i = 0; i < 3; i++) { Serial.print(','); Serial.print((mask >> i) & 1); }
  Serial.println();
}
void proto_sendShake()              { Serial.println("M,1"); }
void proto_sendState(const char *n) { Serial.print("STATE,"); Serial.println(n); }
void proto_sendError(const char *c) { Serial.print("ERR,"); Serial.println(c); }
void proto_sendLatency(char kind, uint32_t us) {
  Serial.print("LAT,"); Serial.print(kind); Serial.print(','); Serial.println(us);
}
