/*
 * ==========================================================================
 *  חדר בריחה במגדלור – הקושחה של הקופסה (Arduino Uno)
 *  Michal Kenig, Yehudit Baruchi – פרויקט גמר, Embedded Systems
 * ==========================================================================
 *  הקופסה קוראת את החוגות, המקלדת, הכפתורים, החוטים וחיישן התנועה,
 *  ומדווחת למחשב ב-UART. המשחק עצמו (החדרים והחידות) רץ בדף שבמחשב.
 *
 *  מבנה הקוד:
 *    config.h      – פינים, קבועים ותזמונים
 *    hal.*         – שכבת החומרה: ADC, GPIO, סריקת מקלדת, פסיקת החוטים, לד
 *    imu.*         – חיישן התנועה MPU6050 ב-I2C
 *    protocol.*    – קריאה ובדיקה של פקודות, ושליחת הודעות
 *    lighthouse.ino – לוגיקת המערכת: מצבים, משימות מחזוריות, תקלות
 *
 *  מצבים:
 *    IDLE    – ממתינה. הלד מהבהב קצר פעם ב-2 שניות.
 *    PLAYING – משחק רץ (מגיעה פקודת T כל שנייה). הלד כבוי, וטלטול מדווח.
 *    WIN     – ניצחון (L,1). לד המגדלור דולק.
 *    FAULT   – החיישן לא עונה. הלד מהבהב מהר, וכל ניסיון חיבור מחדש קורה כל שנייה.
 *
 *  מעברים:
 *    IDLE --T--> PLAYING --(אין T במשך 2.5s)--> IDLE
 *    IDLE/PLAYING --L,1--> WIN --L,0--> IDLE
 *    כל מצב --(3 קריאות חיישן כושלות)--> FAULT --(החיישן חזר)--> IDLE או WIN
 * ==========================================================================
 */
#include "config.h"
#include "hal.h"
#include "imu.h"
#include "protocol.h"

enum State : uint8_t { ST_IDLE, ST_PLAYING, ST_WIN, ST_FAULT };
static const char *const STATE_NAME[] = {"IDLE", "PLAYING", "WIN", "FAULT"};
static State state = ST_IDLE;

static const char KEYS[4][4] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

// ---------- מצב המשימות (הכול סטטי, בלי הקצאה דינמית) ----------
static uint32_t lastHostMs = 0;
static bool     lampOn     = false;
static bool     debugOn    = false;

static uint32_t keysRaw = 0, keysStable = 0, keysChangedMs = 0, keysChangedUs = 0, lastScanMs = 0;
static int      potSent[3] = {-100, -100, -100};
static uint32_t lastPotMs = 0;
static uint8_t  wiresStable = 0;
static bool     wirePending = false;
static uint32_t wireEventUs = 0, wireEventMs = 0, lastWirePollMs = 0;
static uint8_t  imuFails = 0;
static uint32_t lastImuMs = 0, lastShakeMs = 0;
static uint8_t  shakeCount = 0;   // כמה דגימות ברצף היו מעל הסף
static uint32_t loopMaxUs = 0, lastLoopReportMs = 0;

// ---------- מצבים ----------
static void enterState(State s) {
  if (s == state) return;
  state = s;
  proto_sendState(STATE_NAME[s]);
}

// הלד משתנה לפי המצב: זה הפלט שמראה מה הקופסה "חושבת"
static void updateLed(uint32_t now) {
  bool on = false;
  switch (state) {
    case ST_IDLE:    on = (now % 2000) < 100; break;
    case ST_PLAYING: on = false;              break;
    case ST_WIN:     on = true;               break;
    case ST_FAULT:   on = (now % 200) < 100;  break;
  }
  hal_led(on);
}

// ---------- משימות מחזוריות ----------
static void sendPotsNow() {
  for (uint8_t i = 0; i < 3; i++) potSent[i] = hal_readPot(i);
  proto_sendPots(potSent);
}

static void taskPots(uint32_t now) {
  if (now - lastPotMs < POT_PERIOD_MS) return;
  lastPotMs = now;
  for (uint8_t i = 0; i < 3; i++) {
    if (abs(hal_readPot(i) - potSent[i]) >= POT_DELTA) { sendPotsNow(); return; }
  }
}

static void taskKeys(uint32_t now) {
  if (now - lastScanMs < KEY_SCAN_MS) return;
  lastScanMs = now;
  uint32_t raw = hal_scanKeys();
  if (raw != keysRaw) { keysRaw = raw; keysChangedMs = now; keysChangedUs = micros(); }
  if (keysRaw == keysStable || now - keysChangedMs < KEY_DEBOUNCE_MS) return;

  uint32_t pressed = keysRaw & ~keysStable;   // ביטים שעברו מ-0 ל-1 = לחיצות חדשות
  keysStable = keysRaw;
  for (uint8_t i = 0; i < 20; i++) {
    if (!(pressed & (1UL << i))) continue;
    uint8_t r = i / 4, c = i % 4;
    if (r < 4) proto_sendKey(KEYS[r][c]);
    else       proto_sendButton(c);
  }
  if (debugOn && pressed) proto_sendLatency('K', micros() - keysChangedUs);
}

static void taskWires(uint32_t now) {
  uint32_t t;
  if (hal_takeWireEvent(t) && !wirePending) {   // הפסיקה רק סימנה. כאן מטפלים
    wirePending = true;
    wireEventUs = t;
    wireEventMs = now;
  }
  bool settled = wirePending && (now - wireEventMs >= WIRE_DEBOUNCE_MS);
  bool poll    = !wirePending && (now - lastWirePollMs >= WIRE_POLL_MS);   // גיבוי רק כשאין פסיקה שממתינה
  if (!settled && !poll) return;
  if (poll) lastWirePollMs = now;

  uint8_t m = hal_readWires();
  if (m != wiresStable) {
    wiresStable = m;
    proto_sendWires(m);
    if (debugOn && settled) proto_sendLatency('W', micros() - wireEventUs);
  }
  if (settled) wirePending = false;
}

// טלטול: גודל וקטור התאוצה רחוק מ-1g. משווים ריבועים, בלי שורש ובלי float
static bool isShake(const int16_t a[3]) {
  const uint32_t ONE_G = 16384;
  const uint32_t LO = (ONE_G * (1000 - SHAKE_LIMIT_MG) / 1000) * (ONE_G * (1000 - SHAKE_LIMIT_MG) / 1000);
  const uint32_t HI = (ONE_G * (1000 + SHAKE_LIMIT_MG) / 1000) * (ONE_G * (1000 + SHAKE_LIMIT_MG) / 1000);
  uint32_t m2 = 0;
  for (uint8_t i = 0; i < 3; i++) m2 += (uint32_t)((int32_t)a[i] * a[i]);
  return m2 < LO || m2 > HI;
}

static void taskImu(uint32_t now) {
  if (state == ST_FAULT) {                      // התאוששות: ניסיון חיבור כל שנייה
    if (now - lastImuMs < IMU_RETRY_MS) return;
    lastImuMs = now;
    if (imu_begin()) {
      imuFails = 0;
      proto_sendLine("OK,IMU");
      enterState(lampOn ? ST_WIN : ST_IDLE);
    }
    return;
  }
  if (now - lastImuMs < IMU_PERIOD_MS) return;
  lastImuMs = now;

  int16_t a[3];
  if (!imu_readAccel(a)) {
    if (++imuFails >= IMU_MAX_FAILS) { proto_sendError("IMU"); enterState(ST_FAULT); }
    return;
  }
    imuFails = 0;
  // טלטול נחשב רק אם הוא נמשך כמה דגימות ברצף: נגיעה או הנחה של הקופסה לא ייספרו
  if (isShake(a)) { if (shakeCount < 255) shakeCount++; }
  else            shakeCount = 0;
  if (state == ST_PLAYING && shakeCount >= SHAKE_SAMPLES && now - lastShakeMs >= SHAKE_COOLDOWN_MS) {
    lastShakeMs = now;
    shakeCount = 0;
    proto_sendShake();
  }
}

static void taskHost(uint32_t now) {
  if (state == ST_PLAYING && now - lastHostMs > HOST_TIMEOUT_MS) enterState(ST_IDLE);
}

// ---------- פקודות מהמחשב (נקראות מ-protocol.cpp אחרי בדיקה) ----------
void app_onTime(uint16_t) {
  lastHostMs = millis();
  if (state == ST_IDLE) enterState(ST_PLAYING);
}
void app_onLamp(bool on) {
  lampOn = on;
  proto_sendLine(on ? "OK,L,1" : "OK,L,0");
  if (state != ST_FAULT) enterState(on ? ST_WIN : ST_IDLE);
}
void app_onStatusRequest() {
  sendPotsNow();
  proto_sendWires(wiresStable);
  proto_sendState(STATE_NAME[state]);
}
void app_onStateQuery() { proto_sendState(STATE_NAME[state]); }
void app_onFaultInject(bool on) {
  imu_injectFault(on);
  proto_sendLine(on ? "OK,F,1" : "OK,F,0");
}
void app_onDebug(bool on) {
  debugOn = on;
  loopMaxUs = 0;
  proto_sendLine(on ? "OK,D,1" : "OK,D,0");
}

// ==========================================================================
void setup() {
  proto_begin();
  hal_begin();
  bool imuOk = imu_begin();
  wiresStable = hal_readWires();

  proto_sendLine("READY");
  sendPotsNow();
  proto_sendWires(wiresStable);
  proto_sendState(STATE_NAME[state]);
  if (!imuOk) { proto_sendError("IMU"); enterState(ST_FAULT); }
}

void loop() {
  uint32_t startUs = micros();
  uint32_t now = millis();

  proto_poll();
  taskKeys(now);
  taskWires(now);
  taskPots(now);
  taskImu(now);
  taskHost(now);
  updateLed(now);

  // מדידת זמן הלולאה: מראה שהקופסה נשארת תגובתית כשהכול רץ יחד
  uint32_t took = micros() - startUs;
  if (took > loopMaxUs) loopMaxUs = took;
  if (debugOn && now - lastLoopReportMs >= 1000) {
    lastLoopReportMs = now;
    proto_sendLatency('L', loopMaxUs);
    loopMaxUs = 0;
  }
}
