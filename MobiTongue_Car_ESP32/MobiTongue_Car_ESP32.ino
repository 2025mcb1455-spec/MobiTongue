/*
 * MobiTongue - Car firmware (ESP32 DevKit with CP2102, 2x L298N)   v11
 * ---------------------------------------------------------------
 *  - Connects DIRECTLY to the MobiTongue mouthpiece (XIAO nRF52840)
 *    over Bluetooth Low Energy. No phone or laptop in between.
 *  - Arranges the two 4x8 sensors into one pressure map in any orientation.
 *  - Weighted centre of pressure -> direction (FORWARD/REVERSE/LEFT/RIGHT/STOP).
 *  - SPEED FROM PRESSURE: total pressure above the LOW / MEDIUM / HIGH
 *    thresholds selects that speed (or choose speed manually).
 *  - Tank-style spin turns with their own power.
 *
 *  v11 (radio): Bluetooth scanning uses 30 % of the radio instead of 80 % (Wi-Fi was starved:
 *      slow to join, page not opening), shorter blocking connect + 1 s pause between retries,
 *      Wi-Fi on channel 11 (away from Bluetooth's advertising channels), Wi-Fi 11 dBm,
 *      Bluetooth +9 dBm (stronger link while the motors make electrical noise).
 *  v10: steering mode 2 = ZONE MAP (wedge map: Up/Down/Left/Right wedges, dead centre
 *      2x2 and dead corner cells; the zone with the most pressure wins).
 *  v9 (mouthpiece power + wireless update): tells the mouthpiece to DOZE after "xIdle"
 *      seconds without touch (it wakes itself on any touch), link watchdog allows for the
 *      slower doze frames, "xota" command puts the mouthpiece into Bluetooth update mode.
 *  v8 (range): "linkTo" 800 ms, new "linkOff" (disengage delay) and "resume" (continue after a short radio gap
 *      without lifting the tongue) settings, 5 s BLE supervision timeout.
 *  v7 (reliability):
 *  - Bluetooth settings back to the ones that connected reliably in v5
 *    (no radio-priority change, no data-length request, 15-30 ms interval).
 *  - BROWN-OUT protection: Wi-Fi transmit power lowered (smaller current
 *    spikes), gentler motor start, brown-out restarts counted and shown on
 *    the dashboard. After a brown-out restart the car starts on E-STOP so it
 *    can't fall into a restart loop by driving again straight away.
 *  - Status LED is ON while connecting, so it never looks dead.
 *
 *  v6 (speed + wheels):
 *  - Bluetooth gets priority over Wi-Fi on the shared radio, and the dashboard
 *    data is 4x smaller (10 updates/s, no duplicate arrays). Before, the page
 *    traffic squeezed out Bluetooth -> low fps and gaps of up to 2 s.
 *  - Link watchdog now uses the exact arrival time of every packet.
 *  - WHEEL SETUP: each of the 4 motor outputs can be assigned to any wheel
 *    position and reversed, from the dashboard (Manual test drive card).
 *    Default matches your car: driver 2 OUT1/OUT2 = REAR RIGHT, OUT3/OUT4 = REAR LEFT.
 *  - Quicker response defaults (acceleration 1500, hold 80 ms, smoothing 20 %).
 *
 *  SAFETY (v5):
 *  - ENGAGE GESTURE: press HARD in the centre for 1.5 s to engage tongue
 *    control, same gesture again to disengage. Starts DISENGAGED.
 *  - After engaging, a link drop or a safety stop you must RELEASE the
 *    tongue before the car moves again (no surprise start).
 *  - PACKET CHECKS: CRC-16 on every packet, 16-bit sequence numbers
 *    (lost / duplicate / out-of-order packets are counted and rejected).
 *  - LINK WATCHDOG: no valid packet for "linkTo" ms -> motors stop.
 *    Lost for 1 s or disconnected -> also DISENGAGED (re-engage needed).
 *  - HARDWARE WATCHDOG: if this program freezes for 8 s the ESP32 restarts
 *    (motors are off during the restart). The reason is shown on the page.
 *  - FLAT-TONGUE STOP: a very wide press (whole tongue / swallowing) is
 *    never a command -> stop; optionally also disengages (hard-stop gesture).
 *  - SPEED LIMITER (max % of power), acceleration and braking ramps,
 *    reduced reverse speed, centre dead-band, ambiguity band on diagonals.
 *  - Mouthpiece battery-low and over-temperature stop. Inactivity auto-disengage.
 *  - Slow drift tracking re-zeroes the sensors while the tongue is idle.
 *  - Optional buzzer on GPIO 25 for engage / disengage / link-loss beeps.
 *  - Status LED on GPIO 2: slow blink = searching, short blip = connected but
 *    DISENGAGED, solid = ENGAGED, fast blink = E-STOP or safety stop.
 *  - Wi-Fi dashboard (optional):  MobiTongue-Car / mobitongue -> http://192.168.4.1
 *
 * Works with mouthpiece firmware v4 (recommended: faster) or v3. Older XIAO
 * firmware sends packets without CRC; they are rejected and the page says so.
 *
 * BOARD:      "ESP32 Dev Module" (esp32 by Espressif, core 3.x)
 *             Tools > Partition Scheme > "Huge APP (3MB No OTA/1MB SPIFFS)"
 * LIBRARIES:  NimBLE-Arduino by h2zero (2.x), WebSockets by Markus Sattler
 *
 * USB serial (115200) commands for testing:
 *   F B L R = manual drive for 1 s, S = stop, 1 2 3 = speed level,
 *   arm, estop, engage, disengage, cal, clearcal, defaults, set <key> <value>
 */

#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include <esp_task_wdt.h>
#include <esp_attr.h>
#include "webpage.h"

// =====================================================================
// PINS
// =====================================================================
#define FL_IN1 13
#define FL_IN2 14
#define FL_EN  32
#define FR_IN1 26
#define FR_IN2 27
#define FR_EN  33
#define RL_IN1 18
#define RL_IN2 19
#define RL_EN  23
#define RR_IN1 21
#define RR_IN2 22
#define RR_EN  4

// The 4 motor outputs, in this order (used by the Wheel setup on the dashboard):
//   output 0 = driver 1 OUT1/OUT2, output 1 = driver 1 OUT3/OUT4,
//   output 2 = driver 2 OUT1/OUT2, output 3 = driver 2 OUT3/OUT4
const int OUT_IN1[4] = {FL_IN1, FR_IN1, RL_IN1, RR_IN1};
const int OUT_IN2[4] = {FL_IN2, FR_IN2, RL_IN2, RR_IN2};
const int OUT_EN[4]  = {FL_EN,  FR_EN,  RL_EN,  RR_EN};

#define STATUS_LED 2      // blue LED on most ESP32 DevKit boards (red LED = power, not controllable)
#define VBAT_PIN   34     // optional car battery divider (ADC1, input only)
#define BUZZER_PIN 25     // optional active buzzer (enable under Settings -> Feedback)

// =====================================================================
// NETWORK / BLE
// =====================================================================
const char* AP_SSID = "MobiTongue-Car";
const char* AP_PASS = "mobitongue";
const int   AP_CHANNEL = 11;                     // 1, 6 or 11. 11 overlaps least with Bluetooth advertising
// Wi-Fi transmit power. Higher = easier to connect, but bigger current spikes on the battery.
// WIFI_POWER_8_5dBm if the car restarts (brown-out), WIFI_POWER_13dBm if the page is hard to reach.
#define WIFI_TX_POWER WIFI_POWER_11dBm

#define SVC_UUID  "7a1e0001-5c4b-4f2e-9b6a-2d3c4e5f6071"
#define DATA_UUID "7a1e0002-5c4b-4f2e-9b6a-2d3c4e5f6071"
#define CMD_UUID  "7a1e0003-5c4b-4f2e-9b6a-2d3c4e5f6071"
#define PKT_MAGIC     0xA7     // packet version 4 (XIAO v4: CRC + read timing)
#define PKT_MAGIC_V3  0xA6     // packet version 3 (XIAO v3: CRC) - still accepted
#define PKT_MAGIC_OLD 0xA5     // v1/v2 mouthpiece firmware (no CRC) -> rejected
#define PKT_HDR   15
#define PKT_HDR_V3 12
#define PKT_CRC   2
#define NUM_CELLS 64

#define RELEASE_MS        200     // tongue must be off this long to clear "release first"
#define BROAD_DISENGAGE_MS 300    // flat-tongue press held this long -> disengage
#define WDT_TIMEOUT_MS    8000

WebServer        http(80);
WebSocketsServer ws(81);
Preferences      prefs;

// =====================================================================
// SETTINGS (all editable from the dashboard, saved in flash)
// =====================================================================
struct Config {
  int32_t mode;      // 0 = zones (4 directions), 1 = proportional joystick
  int32_t spdMode;   // 0 = AUTO: speed from pressure, 1 = MANUAL: speed buttons
  int32_t level;     // manual speed level 0 low, 1 medium, 2 high
  int32_t spdLow, spdMed, spdHigh;   // motor power (PWM 0-255) for each level
  int32_t act;       // total pressure where LOW starts (below = stop, dead-man)
  int32_t thrMed;    // total pressure where MEDIUM starts
  int32_t thrHigh;   // total pressure where HIGH starts
  int32_t turnPwr;   // PWM used for spin turns
  int32_t kickMs;    // short push at the start of a turn (0 = off)
  int32_t rev;       // % of speed used for reverse
  int32_t dzX, dzY;  // centre "Nothing" box size, %
  int32_t noise;     // per-cell noise floor
  int32_t sThld;     // threshold sent to the sensor chips
  int32_t hold;      // ms a new direction must be held before it is used
  int32_t ramp;      // acceleration, PWM per second
  int32_t minPwm;    // motor start boost
  int32_t ctrSpd;    // MANUAL mode: hold tongue in centre to cycle speed
  int32_t ctrMs;
  int32_t layout;
  int32_t flip1V, flip1H, flip2V, flip2H, swapS;
  int32_t invL, invR;    // reverse direction of a motor side
  int32_t swapLR;        // swap which motors are "left" and "right"
  int32_t autoCal, armBoot, linkTo;
  // ---- added in v7 ----
  int32_t mBat;      // 1 = a LiPo is connected to the XIAO (show its voltage)
  int32_t vEn;       // 1 = car battery voltage divider connected to GPIO 34
  int32_t vDiv;      // divider ratio x100 (30k/7.5k module = 500)
  // ---- added in v8 (safety) ----
  int32_t engReq;    // 1 = engage gesture required before the tongue can drive
  int32_t engThr;    // total pressure needed for the engage gesture
  int32_t engMs;     // how long the engage gesture must be held
  int32_t broadPct;  // % of cells touched that counts as a flat-tongue press (0 = off)
  int32_t broadDis;  // 1 = a flat-tongue press also disengages (hard-stop gesture)
  int32_t maxPct;    // speed limiter: max % of full power for every motor output
  int32_t brake;     // braking ramp, PWM per second
  int32_t drift;     // 1 = slowly re-zero the sensors while the tongue is idle
  int32_t smooth;    // moving-average smoothing of each cell, %
  int32_t diag;      // ambiguity band on the diagonals, %
  int32_t lowBat;    // mouthpiece battery stop level, mV (only if mBat)
  int32_t tMax;      // mouthpiece chip over-temperature stop, C (0 = off)
  int32_t buzz;      // 1 = buzzer on GPIO 25
  int32_t idleOff;   // auto-disengage after this many seconds without driving (0 = off)
  int32_t carLow;    // car battery warning level, mV (0 = off)
  // ---- added in v10 (wheel setup) ----
  int32_t mo0, mo1, mo2, mo3;   // wheel position of each output: 0 FL, 1 FR, 2 RL, 3 RR
  int32_t mi0, mi1, mi2, mi3;   // 1 = that output spins the wrong way -> reverse it
  // ---- added in v12 (weak link / long range) ----
  int32_t linkOff;   // link lost this long (ms) -> disengage (was fixed 1000)
  int32_t resume;    // 1 = after a short link gap, carry on while the tongue is still held (no release needed)
  // ---- added in v13 (mouthpiece power saving) ----
  int32_t xIdle;     // mouthpiece dozes after this many seconds without touch (0 = never)
  int32_t xDozeMs;   // frame period while dozing, ms (= worst extra delay of the first touch)
};

const Config DEFAULTS = {
  /*mode*/2, /*spdMode*/0, /*level*/1, /*spd*/110, 170, 240,
  /*act*/40, /*thrMed*/150, /*thrHigh*/300, /*turnPwr*/200, /*kickMs*/0, /*rev*/70,
  /*dzX*/50, /*dzY*/50, /*noise*/5, /*sThld*/20, /*hold*/80, /*ramp*/1000, /*minPwm*/0,
  /*ctrSpd*/1, /*ctrMs*/1500,
  /*layout*/0, /*flip1V*/0, /*flip1H*/1, /*flip2V*/0, /*flip2H*/1, /*swapS*/0,
  /*invL*/0, /*invR*/0, /*swapLR*/0, /*autoCal*/0, /*armBoot*/1, /*linkTo*/500,
  /*mBat*/0, /*vEn*/0, /*vDiv*/500,
  /*engReq*/1, /*engThr*/200, /*engMs*/1500, /*broadPct*/70, /*broadDis*/1,
  /*maxPct*/100, /*brake*/1800, /*drift*/1, /*smooth*/20, /*diag*/10,
  /*lowBat*/3400, /*tMax*/50, /*buzz*/0, /*idleOff*/0, /*carLow*/0,
  /*mo*/0, 1, 3, 2,        // your car: driver 2 OUT1/OUT2 = rear RIGHT, OUT3/OUT4 = rear LEFT
  /*mi*/0, 0, 0, 0,
  /*linkOff*/3000, /*resume*/1,
  /*xIdle*/20, /*xDozeMs*/200
};
Config cfg = DEFAULTS;

// sizes of older settings blocks (newer versions only appended fields)
const size_t CONFIG_V6_SIZE = offsetof(Config, mBat);
const size_t CONFIG_V7_SIZE = offsetof(Config, engReq);
const size_t CONFIG_V9_SIZE = offsetof(Config, mo0);
const size_t CONFIG_V11_SIZE = offsetof(Config, linkOff);
const size_t CONFIG_V12_SIZE = offsetof(Config, xIdle);

struct KeyDef { const char* name; int32_t* ptr; int32_t lo, hi; };
KeyDef KEYS[] = {
  {"mode", &cfg.mode, 0, 2},        {"spdMode", &cfg.spdMode, 0, 1},  {"level", &cfg.level, 0, 2},
  {"spdLow", &cfg.spdLow, 0, 255},  {"spdMed", &cfg.spdMed, 0, 255},  {"spdHigh", &cfg.spdHigh, 0, 255},
  {"act", &cfg.act, 0, 5000},       {"thrMed", &cfg.thrMed, 0, 8000}, {"thrHigh", &cfg.thrHigh, 0, 12000},
  {"turnPwr", &cfg.turnPwr, 0, 255},{"kickMs", &cfg.kickMs, 0, 300}, {"rev", &cfg.rev, 10, 100},
  {"dzX", &cfg.dzX, 5, 90},         {"dzY", &cfg.dzY, 5, 90},
  {"noise", &cfg.noise, 0, 200},    {"sThld", &cfg.sThld, 0, 500},
  {"hold", &cfg.hold, 0, 1000},     {"ramp", &cfg.ramp, 50, 3000},    {"minPwm", &cfg.minPwm, 0, 200},
  {"ctrSpd", &cfg.ctrSpd, 0, 1},    {"ctrMs", &cfg.ctrMs, 500, 4000},
  {"layout", &cfg.layout, 0, 3},
  {"flip1V", &cfg.flip1V, 0, 1},    {"flip1H", &cfg.flip1H, 0, 1},
  {"flip2V", &cfg.flip2V, 0, 1},    {"flip2H", &cfg.flip2H, 0, 1},    {"swapS", &cfg.swapS, 0, 1},
  {"invL", &cfg.invL, 0, 1},        {"invR", &cfg.invR, 0, 1},        {"swapLR", &cfg.swapLR, 0, 1},
  {"autoCal", &cfg.autoCal, 0, 1},  {"armBoot", &cfg.armBoot, 0, 1},  {"linkTo", &cfg.linkTo, 100, 2000},
  {"mBat", &cfg.mBat, 0, 1},        {"vEn", &cfg.vEn, 0, 1},          {"vDiv", &cfg.vDiv, 100, 2000},
  {"engReq", &cfg.engReq, 0, 1},    {"engThr", &cfg.engThr, 0, 5000}, {"engMs", &cfg.engMs, 500, 4000},
  {"broadPct", &cfg.broadPct, 0, 100}, {"broadDis", &cfg.broadDis, 0, 1},
  {"maxPct", &cfg.maxPct, 10, 100}, {"brake", &cfg.brake, 100, 5000},
  {"drift", &cfg.drift, 0, 1},      {"smooth", &cfg.smooth, 0, 80},   {"diag", &cfg.diag, 0, 40},
  {"lowBat", &cfg.lowBat, 3000, 3900}, {"tMax", &cfg.tMax, 0, 80},    {"buzz", &cfg.buzz, 0, 1},
  {"idleOff", &cfg.idleOff, 0, 600},{"carLow", &cfg.carLow, 0, 20000},
  {"mo0", &cfg.mo0, 0, 3}, {"mo1", &cfg.mo1, 0, 3}, {"mo2", &cfg.mo2, 0, 3}, {"mo3", &cfg.mo3, 0, 3},
  {"mi0", &cfg.mi0, 0, 1}, {"mi1", &cfg.mi1, 0, 1}, {"mi2", &cfg.mi2, 0, 1}, {"mi3", &cfg.mi3, 0, 1},
  {"linkOff", &cfg.linkOff, 500, 20000}, {"resume", &cfg.resume, 0, 1},
  {"xIdle", &cfg.xIdle, 0, 600},    {"xDozeMs", &cfg.xDozeMs, 100, 500},
};
const int NUM_KEYS = sizeof(KEYS) / sizeof(KEYS[0]);
#define CFG_VERSION 13

bool          cfgDirty = false;
unsigned long cfgDirtyAt = 0;

// =====================================================================
// STATE
// =====================================================================
static portMUX_TYPE frameMux = portMUX_INITIALIZER_UNLOCKED;
uint16_t asmVals[NUM_CELLS];
uint64_t asmMask = 0;
int32_t  asmSeq = -1;
uint16_t readyVals[NUM_CELLS];
uint8_t  readyFlags = 0;
uint16_t readyBat = 0;
volatile bool frameReady = false;

// link quality counters (written by the BLE task)
volatile uint32_t rxFrames = 0, lostCnt = 0, crcErr = 0, dupCnt = 0, oooCnt = 0;
volatile uint32_t oldFwAt = 0;
uint16_t lastSeq = 0;
bool     haveSeq = false;
volatile uint32_t lastRxMs = 0, prevRxMs = 0, maxGapMs = 0;   // packet arrival times (BLE task)
volatile uint8_t  xRead1 = 0, xRead2 = 0, xTxFail = 0;
uint32_t loopMaxUs = 0;
volatile int8_t   xTemp = 0;
volatile uint8_t  xFw = 0;
volatile uint16_t xThld = 0;
volatile bool     xWdt = false;
volatile bool     xDozing = false;        // mouthpiece reports it is dozing (packet flag bit3)
unsigned long     lastTouchMs = 0;        // last time the tongue (or a test) used the mouthpiece

NimBLEClient* bleClient = nullptr;
NimBLERemoteCharacteristic* cmdChr = nullptr;
volatile bool bleConnected = false;
volatile bool devFound = false;
NimBLEAddress devAddr;
uint16_t      bleMtu = 0;
int           bleRssi = 0;

float baseline[NUM_CELLS];
float rawClean[NUM_CELLS];
float smoothV[NUM_CELLS];
float grid[NUM_CELLS];
int   gridW = 8, gridH = 8;
float calSum[NUM_CELLS];
int   calLeft = 0;
const int CAL_FRAMES = 30;

float totalP = 0, cX = 0, cY = 0;
int   activeCells = 0;
bool  broad = false;
int   pressTier = -1;          // -1 none, 0 LOW, 1 MEDIUM, 2 HIGH (from pressure)
int   effLevel = -1;           // speed level actually used right now
bool  pressed = false, inCentre = false;
char  candDir = 'S', activeDir = 'S';
unsigned long candSince = 0;
unsigned long centreSince = 0;
bool  centreFired = false;
unsigned long kickUntil = 0;
int   badSensorFrames = 0;
uint16_t batteryMv = 0;
int   fps = 0;
uint32_t fpsCount = 0;

bool  armed = true;
float targetL = 0, targetR = 0, outL = 0, outR = 0;
int   appliedL = 9999, appliedR = 9999;
int   testOut = -1;              // wheel setup: spin only this output (-1 = normal driving)
const char* failReason = "";
const char* gateReason = "";    // why the tongue can't drive right now: "diseng", "release" or ""

// engage gesture
bool  engaged = false;
bool  needRelease = false;
bool  engLock = false;          // gesture finished, waiting for the tongue to come off
bool  gestureOn = false;
int   engProg = 0;              // 0..100 %
unsigned long engSince = 0, relSince = 0, broadSince = 0, lastMoveMs = 0;
bool  batStop = false, hotStop = false;

char manualDir = 'S';            // F B L R S, or a/b = left side fwd/back, c/d = right side fwd/back
unsigned long manualUntil = 0;

const char* LEVEL_NAMES[] = {"LOW", "MEDIUM", "HIGH"};

// =====================================================================
// CRC-16/CCITT (must match the XIAO)
// =====================================================================
uint16_t crc16(const uint8_t* d, size_t n) {
  uint16_t crc = 0xFFFF;
  while (n--) {
    crc ^= (uint16_t)(*d++) << 8;
    for (int i = 0; i < 8; i++) crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : (crc << 1);
  }
  return crc;
}

// =====================================================================
// MOTORS
// =====================================================================
void setMotor(int in1, int in2, int en, int v) {
  v = constrain(v, -255, 255);
  if (v > 0)      { digitalWrite(in1, HIGH); digitalWrite(in2, LOW);  }
  else if (v < 0) { digitalWrite(in1, LOW);  digitalWrite(in2, HIGH); }
  else            { digitalWrite(in1, LOW);  digitalWrite(in2, LOW);  }
  analogWrite(en, abs(v));
}

int boost(int v) {
  if (v == 0 || cfg.minPwm == 0) return v;
  int a = cfg.minPwm + abs(v) * (255 - cfg.minPwm) / 255;
  return v < 0 ? -a : a;
}

int outPos(int k) { const int32_t* p = &cfg.mo0; return p[k]; }
bool outRev(int k) { const int32_t* p = &cfg.mi0; return p[k]; }

// left = power for the LEFT wheels, right = power for the RIGHT wheels (+ forward, - backward)
// Each output gets the power of the side its wheel is on (Wheel setup).
void drive(int left, int right) {
  if (left == appliedL && right == appliedR) return;
  appliedL = left; appliedR = right;
  int l = boost(cfg.invL ? -left : left);
  int r = boost(cfg.invR ? -right : right);
  if (cfg.swapLR) { int t = l; l = r; r = t; }
  for (int k = 0; k < 4; k++) {
    int pos = outPos(k);                       // 0 FL, 1 FR, 2 RL, 3 RR
    int v = (pos == 0 || pos == 2) ? l : r;
    if (outRev(k)) v = -v;
    setMotor(OUT_IN1[k], OUT_IN2[k], OUT_EN[k], v);
  }
}

// Wheel setup test: spin ONE output "forward" (after its reverse setting), all others off
void driveTestOutput(int k, int pwr) {
  appliedL = appliedR = 9999;                  // force a full update when normal driving resumes
  for (int i = 0; i < 4; i++) {
    int v = (i == k) ? boost(outRev(i) ? -pwr : pwr) : 0;
    setMotor(OUT_IN1[i], OUT_IN2[i], OUT_EN[i], v);
  }
}

void hardStop() { targetL = targetR = outL = outR = 0; kickUntil = 0; testOut = -1; appliedL = appliedR = 9999; drive(0, 0); }

// =====================================================================
// BUZZER (optional, non-blocking)
// =====================================================================
int  bzLeft = 0, bzOn = 0, bzOff = 0;
bool bzState = false;
unsigned long bzNext = 0;

void beep(int count, int onMs, int offMs) {
  if (!cfg.buzz) return;
  bzLeft = count; bzOn = onMs; bzOff = offMs; bzState = false; bzNext = 0;
}

void updateBuzzer(unsigned long now) {
  if (!cfg.buzz) { digitalWrite(BUZZER_PIN, LOW); bzLeft = 0; bzState = false; return; }
  if (now < bzNext) return;
  if (bzState) { bzState = false; digitalWrite(BUZZER_PIN, LOW); bzNext = now + bzOff; bzLeft--; }
  else if (bzLeft > 0) { bzState = true; digitalWrite(BUZZER_PIN, HIGH); bzNext = now + bzOn; }
}

// =====================================================================
// DASHBOARD MESSAGES
// =====================================================================
void wsLog(const String& msg) {
  Serial.println(msg);
  String j = "{\"t\":\"log\",\"m\":\"" + msg + "\"}";
  ws.broadcastTXT(j);
}

String cfgJson() {
  String j = "{\"t\":\"cfg\"";
  for (int i = 0; i < NUM_KEYS; i++) {
    j += ",\""; j += KEYS[i].name; j += "\":"; j += *KEYS[i].ptr;
  }
  return j + "}";
}

void broadcastCfg() { String c = cfgJson(); ws.broadcastTXT(c); }

// survives restarts (not power-off): how many brown-out restarts since power-on
RTC_NOINIT_ATTR uint32_t boMagic;
RTC_NOINIT_ATTR uint32_t boCount;
bool bootedFromBrownout = false;

const char* resetReasonText() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:  return "power switched on";
    case ESP_RST_EXT:      return "reset pin";
    case ESP_RST_SW:       return "software restart";
    case ESP_RST_PANIC:    return "CRASH (program error)";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:      return "WATCHDOG (program froze)";
    case ESP_RST_BROWNOUT: return "BROWN-OUT (supply voltage dipped - check the battery / motor wiring)";
    case ESP_RST_DEEPSLEEP:return "wake from sleep";
    default:               return "unknown";
  }
}

// =====================================================================
// SETTINGS STORAGE
// =====================================================================
void clearBaseline() {
  for (int i = 0; i < NUM_CELLS; i++) baseline[i] = 0;
  prefs.remove("base");
}

void saveConfig() {
  prefs.putInt("ver", CFG_VERSION);
  prefs.putBytes("cfg", &cfg, sizeof(Config));
  cfgDirty = false;
}

void loadConfig() {
  prefs.begin("mobitongue", false);
  int ver = prefs.getInt("ver", 0);
  size_t len = prefs.getBytesLength("cfg");
  // every version only added fields at the end, so older settings load directly
  size_t oldSize = ver == 6 ? CONFIG_V6_SIZE : ver == 7 ? CONFIG_V7_SIZE :
                   (ver == 8 || ver == 9) ? CONFIG_V9_SIZE : (ver == 10 || ver == 11) ? CONFIG_V11_SIZE :
                   ver == 12 ? CONFIG_V12_SIZE : ver == CFG_VERSION ? sizeof(Config) : 0;
  cfg = DEFAULTS;
  if (oldSize == 0 || len != oldSize) {          // nothing usable stored
    saveConfig();
    clearBaseline();
    return;
  }
  prefs.getBytes("cfg", &cfg, oldSize);
  if (ver < CFG_VERSION) {
    if (ver <= 6) cfg.kickMs = 0;                          // the full-power kick caused a jerk
    if (ver <= 8 && cfg.broadPct == 50) cfg.broadPct = 70;
    if (ver <= 9) {
      // v6 car firmware: faster radio link, so the link watchdog can be used again
      if (cfg.linkTo < 500 || cfg.linkTo >= 1000) cfg.linkTo = 500;
      if (cfg.ramp == 600)  cfg.ramp = 1000;               // quicker start
      if (cfg.hold == 120)  cfg.hold = 80;
      if (cfg.smooth == 30) cfg.smooth = 20;
    }
    if (ver <= 10 && cfg.ramp > 1000) cfg.ramp = 1000;     // gentler motor start (brown-outs)
    if (ver <= 11 && cfg.linkTo < 800) cfg.linkTo = 800;   // more forgiving at a distance
    saveConfig();
  }
  if (prefs.getBytesLength("base") == sizeof(baseline)) prefs.getBytes("base", baseline, sizeof(baseline));
  else clearBaseline();
}

void markDirty() { cfgDirty = true; cfgDirtyAt = millis(); }

// =====================================================================
// COMMANDS -> XIAO
// =====================================================================
void sendSensorThreshold() {
  if (!bleConnected) return;
  if (!cmdChr) { wsLog("Mouthpiece firmware is old - re-upload the XIAO sketch"); return; }
  uint8_t b[3] = {'T', (uint8_t)(cfg.sThld & 0xFF), (uint8_t)(cfg.sThld >> 8)};
  if (cmdChr->writeValue(b, 3, false)) wsLog("Sensor chip threshold set to " + String(cfg.sThld));
}

// tells the mouthpiece the engage state so its green LED can show it
void sendStateToXiao() {
  static int lastSent = -1;
  static unsigned long lastAt = 0;
  if (!bleConnected || !cmdChr) { lastSent = -1; return; }
  int st = !armed ? 2 : (engaged ? 1 : 0);
  unsigned long now = millis();
  if (st == lastSent && now - lastAt < 2000) return;      // also repeat every 2 s
  uint8_t b[2] = {'E', (uint8_t)st};
  cmdChr->writeValue(b, 2, false);
  lastSent = st; lastAt = now;
}

void setEngaged(bool on, const String& why);

// DOZE: no touch for "xIdle" s -> tell the mouthpiece to doze (slow frames, it wakes
// itself on any touch). Re-sent every 2 s while the mouthpiece's state disagrees.
void updateDoze(unsigned long now) {
  static int lastSent = -1;
  static unsigned long lastAt = 0;
  static bool lastLogged = false;
  if (!bleConnected || !cmdChr || xFw < 6) { lastSent = -1; lastLogged = false; return; }
  bool busy = pressed || broad || gestureOn || calLeft > 0 || now < manualUntil ||
              totalP >= cfg.act * 0.5f || fabsf(outL) > 1 || fabsf(outR) > 1;
  if (busy) lastTouchMs = now;
  bool want = cfg.xIdle > 0 && now - lastTouchMs >= (unsigned long)cfg.xIdle * 1000UL;
  bool dz = xDozing;
  if (dz != lastLogged) {
    wsLog(dz ? "Mouthpiece dozing to save battery (no touch for " + String(cfg.xIdle) + " s) - any touch wakes it"
             : "Mouthpiece awake");
    lastLogged = dz;
  }
  // resend only if the mouthpiece has disagreed for 2 s (e.g. it woke itself on a
  // touch: the next frame shows the press and "want" becomes false by itself)
  static unsigned long mismatchSince = 0;
  if (want == dz) mismatchSince = 0;
  else if (mismatchSince == 0) mismatchSince = now;
  bool stuck = mismatchSince != 0 && now - mismatchSince >= 2000 && now - lastAt >= 2000;
  if ((int)want == lastSent && !stuck) return;
  uint8_t b[4] = {'Z', (uint8_t)(want ? 1 : 0), (uint8_t)(cfg.xDozeMs & 0xFF), (uint8_t)(cfg.xDozeMs >> 8)};
  cmdChr->writeValue(b, 4, false);
  lastSent = want; lastAt = now;
}

// WIRELESS UPDATE: puts the car on E-STOP, then restarts the mouthpiece into its
// Bluetooth bootloader. It then shows up as "AdaDFU" in the nRF Connect app.
void startMouthpieceUpdate() {
  if (!bleConnected || !cmdChr) { wsLog("Update mode: the mouthpiece is not connected"); return; }
  if (xFw < 6) { wsLog("Update mode needs mouthpiece firmware v6 or newer - upload it once by USB"); return; }
  if (activeDir != 'S' || fabsf(outL) > 1 || fabsf(outR) > 1) { wsLog("Update mode: stop the car first"); return; }
  armed = false;
  hardStop();
  setEngaged(false, "mouthpiece update");
  uint8_t e[2] = {'E', 2};                    // the mouthpiece refuses while it thinks it is engaged
  cmdChr->writeValue(e, 2, true);
  uint8_t u[3] = {'U', 'P', 'D'};
  if (cmdChr->writeValue(u, 3, true)) {
    wsLog("Mouthpiece is restarting into UPDATE MODE. Car is on E-STOP. In the nRF Connect app connect to "
          "'AdaDFU' and send MobiTongue_XIAO.ino.zip (README v9). To cancel: press the mouthpiece reset button.");
  } else wsLog("Update mode: the command did not reach the mouthpiece - try again");
}

// =====================================================================
// ENGAGE / DISENGAGE
// =====================================================================
void setEngaged(bool on, const String& why) {
  if (!cfg.engReq) { if (!on) { needRelease = true; relSince = 0; } return; }   // gesture off: only "release first"
  if (engaged == on) return;
  engaged = on;
  needRelease = true;              // tongue must come off before anything moves
  relSince = 0;
  lastMoveMs = millis();
  if (on) { wsLog("ENGAGED - " + why + ". Release your tongue, then steer."); beep(2, 70, 90); }
  else    { wsLog("DISENGAGED - " + why);                                    beep(1, 450, 50); }
}

// =====================================================================
// COMMANDS (from dashboard or USB serial)
// =====================================================================
void startCalibration() {
  for (int i = 0; i < NUM_CELLS; i++) calSum[i] = 0;
  calLeft = CAL_FRAMES;
  wsLog("Calibrating - keep tongue OFF the sensors");
}

void setLevel(int lv) {
  cfg.level = constrain(lv, 0, 2);
  markDirty();
  broadcastCfg();
  wsLog(String("Manual speed level: ") + LEVEL_NAMES[cfg.level]);
}

void handleCommand(String s) {
  s.trim();
  if (s.length() == 0) return;

  if (s.startsWith("set ")) {
    int sp = s.indexOf(' ', 4);
    if (sp < 0) return;
    String key = s.substring(4, sp);
    long val = s.substring(sp + 1).toInt();
    if (key == "level") { setLevel(val); return; }
    for (int i = 0; i < NUM_KEYS; i++) {
      if (key == KEYS[i].name) {
        *KEYS[i].ptr = constrain(val, KEYS[i].lo, KEYS[i].hi);
        appliedL = appliedR = 9999;
        markDirty();
        broadcastCfg();
        if (key == "sThld") sendSensorThreshold();
        if (key == "spdMode") wsLog(cfg.spdMode == 0 ? "Speed mode: AUTO (from pressure)" : "Speed mode: MANUAL (buttons)");
        if (key == "maxPct") wsLog("Speed limiter: " + String(cfg.maxPct) + " % of full power");
        if (key == "engReq") wsLog(cfg.engReq ? "Engage gesture is now REQUIRED" : "Engage gesture turned OFF - tongue always active when armed");
        if (key == "buzz" && cfg.buzz) beep(1, 120, 50);
        return;
      }
    }
    wsLog("Unknown setting: " + key);
    return;
  }
  if (s == "arm")       { armed = true; needRelease = true; relSince = 0; wsLog("ARMED - caregiver permission given. User must engage with the gesture."); return; }
  if (s == "estop")     { armed = false; hardStop(); setEngaged(false, "E-STOP pressed"); wsLog("E-STOP - motors off"); return; }
  if (s == "engage")    { if (!armed) { wsLog("Can't engage: E-STOP is active - press ARM first"); return; }
                          setEngaged(true, "from the dashboard"); return; }
  if (s == "disengage") { setEngaged(false, "from the dashboard"); return; }
  if (s == "cal")       { startCalibration(); return; }
  if (s == "clearcal")  { calLeft = 0; clearBaseline(); wsLog("Calibration cleared (baseline = 0)"); return; }
  if (s == "xota")      { startMouthpieceUpdate(); return; }
  if (s == "resetstats"){ lostCnt = crcErr = dupCnt = oooCnt = 0; maxGapMs = 0; loopMaxUs = 0; wsLog("Link counters reset"); return; }
  if (s == "defaults")  { cfg = DEFAULTS; saveConfig(); broadcastCfg(); sendSensorThreshold(); wsLog("Defaults restored"); return; }
  if (s.startsWith("man ")) {
    char d = s.charAt(4);
    if (d == 'X') manualUntil = 0;
    else if (d && strchr("FBLRSabcd0123", d)) { manualDir = d; manualUntil = millis() + 400; }
    return;
  }
  if (s.length() == 1) {
    char c = toupper(s.charAt(0));
    if (c && strchr("FBLR", c)) { manualDir = c; manualUntil = millis() + 1000; return; }
    if (c == 'S') { manualDir = 'S'; manualUntil = 0; hardStop(); return; }
    if (c >= '1' && c <= '3') { cfg.spdMode = 1; setLevel(c - '1'); return; }
  }
  wsLog("Unknown command: " + s);
}

// =====================================================================
// BLE CLIENT (connects to the mouthpiece) - packet checks happen here
// =====================================================================
void onSensorNotify(NimBLERemoteCharacteristic* chr, uint8_t* d, size_t len, bool isNotify) {
  if (len >= 1 && d[0] == PKT_MAGIC_OLD) { oldFwAt = millis(); return; }      // old XIAO firmware
  int hdr = (len >= 1 && d[0] == PKT_MAGIC) ? PKT_HDR : (len >= 1 && d[0] == PKT_MAGIC_V3) ? PKT_HDR_V3 : 0;
  if (hdr == 0 || len < (size_t)(hdr + PKT_CRC)) { crcErr++; return; }
  uint8_t start = d[4], n = d[5];
  if (start + n > NUM_CELLS || len != (size_t)(hdr + 2 * n + PKT_CRC)) { crcErr++; return; }
  uint16_t got = d[len - 2] | (d[len - 1] << 8);
  if (crc16(d, len - PKT_CRC) != got) { crcErr++; return; }                  // corrupted -> drop

  uint16_t seq = d[1] | (d[2] << 8);
  if ((int32_t)seq != asmSeq) { asmSeq = seq; asmMask = 0; }
  for (int i = 0; i < n; i++) {
    asmVals[start + i] = d[hdr + 2 * i] | (d[hdr + 2 * i + 1] << 8);
    asmMask |= (1ULL << (start + i));
  }
  if (asmMask != 0xFFFFFFFFFFFFFFFFULL) return;
  asmMask = 0;

  // sequence check on the complete frame
  if (haveSeq) {
    int16_t diff = (int16_t)(seq - lastSeq);
    if (diff == 0) { dupCnt++; return; }       // duplicate
    if (diff < 0)  { oooCnt++; return; }       // older than what we already used
    if (diff > 1)  lostCnt += diff - 1;        // some frames never arrived
  }
  lastSeq = seq; haveSeq = true;
  rxFrames++;
  // arrival time of this valid frame -> link watchdog and "longest gap"
  uint32_t t = millis();
  uint32_t gap = t - prevRxMs;
  static bool prevDoze = false;
  bool dz = d[3] & 0x08;
  if (!dz && !prevDoze && gap > maxGapMs) maxGapMs = gap;   // slow doze frames are not "gaps"
  prevDoze = dz;
  xDozing = dz;
  prevRxMs = t;
  lastRxMs = t;
  xTemp = (int8_t)d[8]; xFw = d[9]; xThld = d[10] | (d[11] << 8); xWdt = d[3] & 0x04;
  if (hdr == PKT_HDR) { xRead1 = d[12]; xRead2 = d[13]; xTxFail = d[14]; }
  else { xRead1 = xRead2 = 0; xTxFail = 0; }

  portENTER_CRITICAL(&frameMux);
  memcpy(readyVals, asmVals, sizeof(readyVals));
  readyFlags = d[3];
  readyBat = d[6] | (d[7] << 8);
  frameReady = true;
  portEXIT_CRITICAL(&frameMux);
}

class ScanCB : public NimBLEScanCallbacks {
  void onResult(const NimBLEAdvertisedDevice* dev) override {
    if (dev->isAdvertisingService(NimBLEUUID(SVC_UUID))) {
      devAddr = dev->getAddress();
      devFound = true;
      NimBLEDevice::getScan()->stop();
    }
  }
} scanCB;

class ClientCB : public NimBLEClientCallbacks {
  void onDisconnect(NimBLEClient* c, int reason) override {
    bleConnected = false;
    Serial.printf("Mouthpiece disconnected (reason %d)\n", reason);
  }
} clientCB;

bool connectMouthpiece() {
  hardStop();                                    // connecting blocks for a few seconds: motors off first
  if (!bleClient) {
    bleClient = NimBLEDevice::createClient();
    bleClient->setClientCallbacks(&clientCB, false);
    // 15-30 ms connection interval, 5 s supervision timeout (survives short drop-outs at a distance)
    bleClient->setConnectionParams(12, 24, 0, 500);
    bleClient->setConnectTimeout(2000);           // blocks the page meanwhile: keep it short
  }
  wsLog("Mouthpiece found - connecting...");
  digitalWrite(STATUS_LED, HIGH);                // LED on while connecting (this call blocks)
  if (!bleClient->connect(devAddr)) { wsLog("Connect failed - will retry"); return false; }

  NimBLERemoteService* svc = bleClient->getService(SVC_UUID);
  NimBLERemoteCharacteristic* chr = svc ? svc->getCharacteristic(DATA_UUID) : nullptr;
  if (!chr || !chr->canNotify() || !chr->subscribe(true, onSensorNotify)) {
    wsLog("Mouthpiece service not found - disconnecting");
    bleClient->disconnect();
    return false;
  }
  cmdChr = svc->getCharacteristic(CMD_UUID);
  bleMtu = bleClient->getMTU();
  asmSeq = -1; asmMask = 0; haveSeq = false;
  lastRxMs = prevRxMs = millis();
  lastTouchMs = millis();
  xDozing = false;
  bleConnected = true;
  wsLog("Mouthpiece connected, MTU " + String(bleMtu));
  sendSensorThreshold();
  if (cfg.autoCal) startCalibration();
  return true;
}

void bleService() {
  if (bleConnected) return;
  cmdChr = nullptr;
  static unsigned long retryAt = 0;
  if (devFound) {
    devFound = false;
    if (!connectMouthpiece()) retryAt = millis() + 1000;   // give Wi-Fi a moment between tries
    return;
  }
  if ((long)(millis() - retryAt) < 0) return;
  NimBLEScan* scan = NimBLEDevice::getScan();
  if (!scan->isScanning()) scan->start(0, false, true);
}

// =====================================================================
// SENSOR LAYOUT
// =====================================================================
// raw index = s*32 + r*8 + c   (sensor s 0/1, row r 0..3, column c 0..7)
// layout 0: side by side, upright  -> map 8 wide x 8 tall
// layout 1: stacked,  flat         -> map 8 wide x 8 tall
// layout 2: side by side, flat     -> map 16 wide x 4 tall
// layout 3: stacked,  upright      -> map 4 wide x 16 tall
int mapCell(int s, int r, int c) {
  bool upright    = (cfg.layout == 0 || cfg.layout == 3);
  bool sideBySide = (cfg.layout == 0 || cfg.layout == 2);
  int sw = upright ? 4 : 8, sh = upright ? 8 : 4;
  bool fV = s == 0 ? cfg.flip1V : cfg.flip2V;
  bool fH = s == 0 ? cfg.flip1H : cfg.flip2H;
  int side = cfg.swapS ? 1 - s : s;
  int gr, gc;
  if (upright) { gr = fV ? 7 - c : c; gc = fH ? 3 - r : r; }
  else         { gr = fV ? 3 - r : r; gc = fH ? 7 - c : c; }
  int W = sideBySide ? 2 * sw : sw;
  int rowOff = sideBySide ? 0 : side * sh;
  int colOff = sideBySide ? side * sw : 0;
  return (rowOff + gr) * W + colOff + gc;
}

void updateGridSize() {
  bool upright    = (cfg.layout == 0 || cfg.layout == 3);
  bool sideBySide = (cfg.layout == 0 || cfg.layout == 2);
  int sw = upright ? 4 : 8, sh = upright ? 8 : 4;
  gridW = sideBySide ? 2 * sw : sw;
  gridH = sideBySide ? sh : 2 * sh;
}

// =====================================================================
// SPEED FROM PRESSURE
// =====================================================================
// Going UP a level is immediate; going DOWN needs the pressure to fall
// 10 % below that level's threshold, so the speed doesn't flicker.
int tierFromPressure(float p, int current) {
  float tLow  = cfg.act;
  float tMed  = max((float)cfg.thrMed,  tLow + 1);
  float tHigh = max((float)cfg.thrHigh, tMed + 1);
  if (p <= 0) return -1;
  int t = p >= tHigh ? 2 : p >= tMed ? 1 : p >= tLow ? 0 : -1;
  if (current > t) {
    float thrCur = current == 2 ? tHigh : current == 1 ? tMed : tLow;
    if (p >= thrCur * 0.9f) t = current;
  }
  return t;
}

// =====================================================================
// SIGNAL PROCESSING
// =====================================================================
void processFrame(const uint16_t* raw, uint8_t flags) {
  if ((flags & 0x03) != 0x03) badSensorFrames++; else badSensorFrames = 0;

  if (calLeft > 0) {
    for (int i = 0; i < NUM_CELLS; i++) calSum[i] += raw[i];
    if (--calLeft == 0) {
      for (int i = 0; i < NUM_CELLS; i++) baseline[i] = calSum[i] / CAL_FRAMES;
      prefs.putBytes("base", baseline, sizeof(baseline));
      wsLog("Calibration done");
    }
  }

  updateGridSize();
  float a = cfg.smooth / 100.0f;                 // moving average (0 = off)
  for (int s = 0; s < 2; s++)
    for (int r = 0; r < 4; r++)
      for (int c = 0; c < 8; c++) {
        int ri = s * 32 + r * 8 + c;
        float p = (float)raw[ri] - baseline[ri];
        if (p < cfg.noise) p = 0;
        // smoothing only while pressing; a released cell drops to 0 at once (no stop delay)
        smoothV[ri] = p <= 0 ? 0 : smoothV[ri] * a + p * (1.0f - a);
        rawClean[ri] = smoothV[ri];
        grid[mapCell(s, r, c)] = smoothV[ri];
      }

  float sx = 0, sy = 0;
  totalP = 0;
  activeCells = 0;
  for (int i = 0; i < NUM_CELLS; i++) {
    float w = grid[i];
    if (w > 0) activeCells++;
    totalP += w;
    sx += w * ((i % gridW) + 0.5f);
    sy += w * ((i / gridW) + 0.5f);
  }
  float hw = gridW / 2.0f, hh = gridH / 2.0f;
  if (totalP > 0) {
    cX = (sx / totalP - hw) / hw;
    cY = (hh - sy / totalP) / hh;
  } else { cX = cY = 0; }

  broad = cfg.broadPct > 0 && totalP >= cfg.act && activeCells * 100 >= cfg.broadPct * NUM_CELLS;
  pressTier = (calLeft > 0) ? -1 : tierFromPressure(totalP, pressTier);
  pressed = pressTier >= 0;

  // DRIFT TRACKING: while the tongue is idle, slowly pull the zero point
  // towards what the sensors read now (down quickly, up slowly). RAM only.
  if (cfg.drift && calLeft == 0 && totalP < cfg.act * 0.5f) {
    float upLimit = max(20.0f, cfg.noise * 4.0f);
    for (int i = 0; i < NUM_CELLS; i++) {
      float diff = (float)raw[i] - baseline[i];
      if (diff < 0)            baseline[i] += diff * 0.05f;
      else if (diff < upLimit) baseline[i] += diff * 0.01f;
      if (baseline[i] < 0) baseline[i] = 0;
    }
  }
}

// power for each wheel side for a given command
void commandTargets(char d, float b, float& l, float& r) {
  float rv = cfg.rev / 100.0f, tp = cfg.turnPwr;
  switch (d) {
    case 'F': l = b;       r = b;       break;
    case 'B': l = -b * rv; r = -b * rv; break;
    case 'R': l = tp;      r = -tp;     break;   // RIGHT: left wheels forward, right wheels backward
    case 'L': l = -tp;     r = tp;      break;   // LEFT:  left wheels backward, right wheels forward
    case 'a': l = tp;      r = 0;       break;   // motor tests
    case 'b': l = -tp;     r = 0;       break;
    case 'c': l = 0;       r = tp;      break;
    case 'd': l = 0;       r = -tp;     break;
    default:  l = 0;       r = 0;
  }
}

int speedPwm(int lv) { return lv == 0 ? cfg.spdLow : lv == 1 ? cfg.spdMed : lv == 2 ? cfg.spdHigh : 0; }
float limitPwm() { return 255.0f * cfg.maxPct / 100.0f; }

void applyLimiter() {
  float lim = limitPwm();
  targetL = constrain(targetL, -lim, lim);
  targetR = constrain(targetR, -lim, lim);
}

float axisAmount(float v, float dz, float edge) {
  float a = fabsf(v) - dz;
  if (a <= 0) return 0;
  float span = edge - dz;
  if (span < 0.05f) span = 0.05f;
  a /= span;
  if (a > 1) a = 1;
  return v < 0 ? -a : a;
}

// safety checks that stop the car at once. Returns the reason or "".
uint32_t staleMs(unsigned long now) {
  uint32_t last = lastRxMs;                       // written by the Bluetooth task
  int32_t d = (int32_t)(now - last);
  return d > 0 ? (uint32_t)d : 0;
}

// link watchdog time: while the mouthpiece dozes, frames come every xDozeMs,
// so allow for that (the tongue is not touching it, so the car is not driving)
uint32_t linkLimit() {
  uint32_t lt = cfg.linkTo;
  if (xDozing) lt = max(lt, (uint32_t)(cfg.xDozeMs * 3 + 300));
  return lt;
}

const char* safetyFault(unsigned long now) {
  uint32_t stale = staleMs(now);
  if (bleConnected && now - oldFwAt < 1500 && oldFwAt != 0) return "oldfw";
  if (!bleConnected || stale > linkLimit()) return "link";
  if (badSensorFrames >= 3) return "sensor";

  if (cfg.mBat && batteryMv > 2500) {
    if (batteryMv < cfg.lowBat) batStop = true;
    else if (batteryMv > cfg.lowBat + 100) batStop = false;
  } else batStop = false;
  if (batStop) return "battery";

  if (cfg.tMax > 0) {
    if (xTemp >= cfg.tMax) hotStop = true;
    else if (xTemp < cfg.tMax - 3) hotStop = false;
  } else hotStop = false;
  if (hotStop) return "hot";
  return "";
}

// returns true if outputs must cut to zero immediately (no ramp)
// ZONE MAP (steering mode 2): every cell belongs to one zone.
//   0 = Up/forward, 1 = Down/reverse, 2 = Left, 3 = Right, -1 = dead (nothing)
// Wedges along the diagonals; a cell exactly on a diagonal belongs to Up/Down.
// Dead: the 2x2 cells in the middle and the 4 corner cells.
int8_t cellZone(int c, int r) {
  float nx = ((c + 0.5f) / gridW) * 2.0f - 1.0f;
  float ny = 1.0f - ((r + 0.5f) / gridH) * 2.0f;
  float ax = fabsf(nx), ay = fabsf(ny);
  if (ax < 2.0f / gridW && ay < 2.0f / gridH) return -1;                    // centre
  if (ax > 1.0f - 1.5f / gridW && ay > 1.0f - 1.5f / gridH) return -1;      // corner
  if (ay >= ax - 1e-4f) return ny > 0 ? 0 : 1;
  return nx < 0 ? 2 : 3;
}

bool computeTargets(unsigned long now) {
  failReason = "";
  gateReason = "";
  inCentre = false;
  effLevel = -1;
  gestureOn = false;
  if (!cfg.engReq) engaged = true;               // gesture turned off: always engaged

  if (!armed) {
    failReason = "estop"; activeDir = 'S'; candDir = 'S'; engProg = 0; engSince = 0;
    return true;
  }

  // dashboard test buttons (caregiver) work whenever the car is armed
  if (now < manualUntil && manualDir >= '0' && manualDir <= '3') {   // wheel setup: one output
    activeDir = manualDir;
    testOut = manualDir - '0';
    targetL = targetR = 0;
    return false;
  }
  testOut = -1;
  if (now < manualUntil) {
    activeDir = manualDir;
    effLevel = cfg.spdMode == 0 && pressTier >= 0 ? pressTier : cfg.level;
    commandTargets(manualDir, speedPwm(effLevel), targetL, targetR);
    applyLimiter();
    return false;
  }

  // ---------------- hard safety stops ----------------
  const char* fault = safetyFault(now);
  if (fault[0]) {
    failReason = fault;
    // COMMUNICATION RECOVERY: if the car was moving when this happened, the tongue
    // must be released before it moves again. A glitch while parked changes nothing.
    // Exception ("resume" setting): a short radio gap only - fresh data arrives again and
    // the car simply follows the tongue as it is now, no need to lift it.
    bool shortGap = cfg.resume && strcmp(fault, "link") == 0;
    if (!shortGap && (activeDir != 'S' || fabsf(outL) > 1 || fabsf(outR) > 1)) { needRelease = true; relSince = 0; }
    activeDir = 'S'; candDir = 'S'; engProg = 0; engSince = 0;
    uint32_t stale = staleMs(now);
    if (strcmp(fault, "link") == 0) {
      if (stale > max((uint32_t)cfg.linkOff, linkLimit() + 500)) setEngaged(false, "link to mouthpiece lost");
    } else if (strcmp(fault, "sensor") == 0)  setEngaged(false, "sensor read errors");
    else if (strcmp(fault, "battery") == 0)   setEngaged(false, "mouthpiece battery low");
    else if (strcmp(fault, "hot") == 0)       setEngaged(false, "mouthpiece too hot");
    else if (strcmp(fault, "oldfw") == 0)     setEngaged(false, "mouthpiece firmware too old");
    return true;
  }

  // ---------------- flat-tongue press = never a command ----------------
  if (broad) {
    if (broadSince == 0) broadSince = now;
    failReason = "broad";
    if (activeDir != 'S' || fabsf(outL) > 1 || fabsf(outR) > 1) { needRelease = true; relSince = 0; }
    activeDir = 'S'; candDir = 'S'; engProg = 0; engSince = 0;
    if (cfg.broadDis && cfg.engReq && now - broadSince >= BROAD_DISENGAGE_MS)
      setEngaged(false, "flat-tongue stop gesture");
    return true;
  }
  broadSince = 0;

  float dzx = cfg.dzX / 100.0f, dzy = cfg.dzY / 100.0f;
  float ex = 1.0f - 1.0f / gridW, ey = 1.0f - 1.0f / gridH;
  float ax = fabsf(cX), ay = fabsf(cY);
  // centre "Nothing" area: the box sliders, or (zone map) the middle 2x2 cells
  float cbx = cfg.mode == 2 ? 2.4f / gridW : dzx, cby = cfg.mode == 2 ? 2.4f / gridH : dzy;
  bool centreBox = totalP > 0 && ax < cbx && ay < cby;
  inCentre = pressed && centreBox;

  // ---------------- ENGAGE GESTURE: hard press in the centre, held ----------------
  bool g = cfg.engReq && calLeft == 0 && centreBox && totalP >= cfg.engThr;
  if (g && !engLock) {
    if (engSince == 0) engSince = now;
    engProg = min(100, (int)((now - engSince) * 100 / cfg.engMs));
    if (now - engSince >= (unsigned long)cfg.engMs) {
      setEngaged(!engaged, "centre hold gesture");
      engLock = true;                    // don't toggle again until the press ends
    }
  } else if (!g) {
    engSince = 0; engLock = false;
  }
  gestureOn = g && !engLock;             // gesture in progress (shown on the page and the LED)
  if (!gestureOn) engProg = 0;

  // ---------------- release-first latch ----------------
  if (needRelease) {
    if (!pressed && totalP < cfg.act) {
      if (relSince == 0) relSince = now;
      if (now - relSince >= RELEASE_MS) needRelease = false;
    } else relSince = 0;
  }

  // ---------------- direction from the centre of pressure ----------------
  float px = 0, py = 0;
  char dir = 'S';
  if (pressed && !inCentre) {
    if (cfg.mode == 0) {
      if (ax < dzx)       dir = cY > 0 ? 'F' : 'B';
      else if (ay < dzy)  dir = cX < 0 ? 'L' : 'R';
      else {
        float nx = ax / ex, ny = ay / ey;
        char vDir = cY > 0 ? 'F' : 'B', hDir = cX < 0 ? 'L' : 'R';
        if (fabsf(ny - nx) < cfg.diag / 100.0f) {
          // ambiguous diagonal: keep the current command if it is one of the two, else nothing
          dir = (activeDir == vDir || activeDir == hDir) ? activeDir : 'S';
        } else dir = ny >= nx ? vDir : hDir;
      }
    } else if (cfg.mode == 2) {
      // ZONE MAP: the zone with the most pressure wins
      float zs[4] = {0, 0, 0, 0};
      for (int i = 0; i < gridW * gridH && i < NUM_CELLS; i++) {
        if (grid[i] <= 0) continue;
        int8_t z = cellZone(i % gridW, i / gridW);
        if (z >= 0) zs[z] += grid[i];
      }
      int best = 0;
      for (int k = 1; k < 4; k++) if (zs[k] > zs[best]) best = k;
      static const char ZD[4] = {'F', 'B', 'L', 'R'};
      if (zs[best] > 0) {
        dir = ZD[best];
        // keep the current direction unless another zone is clearly stronger ("diag" %)
        int cur = activeDir == 'F' ? 0 : activeDir == 'B' ? 1 : activeDir == 'L' ? 2 : activeDir == 'R' ? 3 : -1;
        if (cur >= 0 && cur != best && zs[cur] >= zs[best] * (1.0f - cfg.diag / 100.0f)) dir = activeDir;
      }
    } else {
      px = axisAmount(cX, dzx, ex);
      py = axisAmount(cY, dzy, ey);
      if (px != 0 || py != 0)
        dir = fabsf(py) >= fabsf(px) ? (py > 0 ? 'F' : 'B') : (px < 0 ? 'L' : 'R');
    }
  }

  // MANUAL speed mode only: hold tongue LIGHTLY in the centre to cycle the level
  bool lightCentre = inCentre && (!cfg.engReq || totalP < cfg.engThr * 0.8f);
  if (cfg.spdMode == 1 && cfg.ctrSpd && engaged && lightCentre) {
    if (centreSince == 0) centreSince = now;
    if (!centreFired && now - centreSince >= (unsigned long)cfg.ctrMs) {
      setLevel((cfg.level + 1) % 3);
      centreFired = true;
    }
  } else { centreSince = 0; centreFired = false; }

  if (dir != candDir) { candDir = dir; candSince = now; }

  // ---------------- may the tongue drive? ----------------
  if (!engaged)          gateReason = "diseng";
  else if (needRelease)  gateReason = "release";
  if (gateReason[0]) { activeDir = 'S'; targetL = targetR = 0; return false; }

  if (dir == 'S') activeDir = 'S';
  else if (now - candSince >= (unsigned long)cfg.hold) activeDir = dir;

  effLevel = pressed ? (cfg.spdMode == 0 ? pressTier : cfg.level) : -1;
  float b = speedPwm(effLevel);

  targetL = targetR = 0;
  if (activeDir != 'S') {
    lastMoveMs = now;
    if (cfg.mode != 1) {
      commandTargets(activeDir, b, targetL, targetR);
    } else {
      float thr = py * b * (py < 0 ? cfg.rev / 100.0f : 1.0f);
      float trn = px * cfg.turnPwr;
      float L = thr + trn, R = thr - trn;
      float m = max(fabsf(L), fabsf(R));
      if (m > 255) { L = L * 255 / m; R = R * 255 / m; }
      targetL = L; targetR = R;
    }
  }
  applyLimiter();

  // inactivity auto-disengage
  if (cfg.engReq && cfg.idleOff > 0 && engaged && now - lastMoveMs > (unsigned long)cfg.idleOff * 1000UL && !gestureOn)
    setEngaged(false, "no driving for " + String(cfg.idleOff) + " s");
  return false;
}

// ramp limiter: accelerate at "ramp", brake at "brake" (PWM per second)
float approach(float cur, float tgt, float accelStep, float brakeStep) {
  bool slowing = fabsf(tgt) < fabsf(cur) || tgt * cur < 0;
  float step = slowing ? brakeStep : accelStep;
  if (cur < tgt) return min(tgt, cur + step);
  return max(tgt, cur - step);
}

// kick power = 25 % above the turn power (never above the limiter)
float kickPower(float v) {
  float k = min(limitPwm(), cfg.turnPwr * 1.25f);
  return v > 0 ? k : (v < 0 ? -k : 0);
}

// =====================================================================
// CAR BATTERY (optional voltage divider on GPIO 34)
// =====================================================================
float carMv = 0;
void readCarBattery(unsigned long now) {
  static unsigned long last = 0;
  static bool warned = false;
  if (!cfg.vEn) { carMv = 0; return; }
  if (now - last < 200) return;
  last = now;
  float mv = analogReadMilliVolts(VBAT_PIN) * (cfg.vDiv / 100.0f);
  carMv = carMv == 0 ? mv : carMv * 0.8f + mv * 0.2f;
  bool low = cfg.carLow > 0 && carMv > 500 && carMv < cfg.carLow;
  if (low && !warned) wsLog("WARNING: car battery low (" + String(carMv / 1000.0f, 2) + " V)");
  if (!low && carMv > cfg.carLow + 200) warned = false; else if (low) warned = true;
}

// =====================================================================
// STATUS LED (GPIO 2)
// =====================================================================
void updateStatusLed(unsigned long now) {
  bool on;
  if (!bleConnected)          on = (now / 500) % 2;          // slow blink: searching for mouthpiece
  else if (!armed || failReason[0]) on = (now / 100) % 2;    // fast blink: E-STOP or safety stop
  else if (gestureOn)         on = (now / 250) % 2;          // medium blink: engage gesture in progress
  else if (!engaged)          on = (now % 1000) < 100;       // short blip: connected, DISENGAGED
  else                        on = true;                     // solid: ENGAGED
  digitalWrite(STATUS_LED, on ? HIGH : LOW);
}

// =====================================================================
// COMMAND LOG + TELEMETRY
// =====================================================================
const char* dirName(char d) {
  switch (d) {
    case 'F': return "FORWARD";
    case 'B': return "REVERSE";
    case 'L': return "TURN LEFT";
    case 'R': return "TURN RIGHT";
    case 'a': return "TEST left wheels forward";
    case 'b': return "TEST left wheels backward";
    case 'c': return "TEST right wheels forward";
    case 'd': return "TEST right wheels backward";
    case '0': return "TEST output 1 (driver 1 OUT1/OUT2)";
    case '1': return "TEST output 2 (driver 1 OUT3/OUT4)";
    case '2': return "TEST output 3 (driver 2 OUT1/OUT2)";
    case '3': return "TEST output 4 (driver 2 OUT3/OUT4)";
    default:  return "STOP";
  }
}

const char* faultText(const char* f) {
  if (!strcmp(f, "link"))    return "STOPPED by safety: no valid data from the mouthpiece (link watchdog)";
  if (!strcmp(f, "sensor"))  return "STOPPED by safety: sensor read errors";
  if (!strcmp(f, "battery")) return "STOPPED by safety: mouthpiece battery low";
  if (!strcmp(f, "hot"))     return "STOPPED by safety: mouthpiece chip too hot";
  if (!strcmp(f, "broad"))   return "STOPPED by safety: flat-tongue press (whole tongue touching)";
  if (!strcmp(f, "oldfw"))   return "STOPPED by safety: mouthpiece firmware too old - re-upload MobiTongue_XIAO.ino v3";
  if (!strcmp(f, "estop"))   return "E-STOP active";
  return f;
}

void logCommandChanges() {
  static char lastDir = 'S';
  static int  lastLevel = -1;
  static const char* lastFail = "";
  static bool lastNeedRel = false;
  bool moving = activeDir != 'S';
  bool levelMatters = moving && (activeDir == 'F' || activeDir == 'B');
  if (activeDir != lastDir || (levelMatters && effLevel != lastLevel)) {
    String src = millis() < manualUntil ? "manual" : "tongue";
    String m = String("Command: ") + dirName(activeDir);
    if (levelMatters && effLevel >= 0) m += String(" - ") + LEVEL_NAMES[effLevel] + " speed (" + src + ")";
    else if (moving) m += String(" (") + src + ")";
    wsLog(m);
    lastDir = activeDir;
    lastLevel = effLevel;
  }
  if (strcmp(failReason, lastFail) != 0) {
    if (failReason[0] && strcmp(failReason, "estop") != 0) {
      wsLog(faultText(failReason));
      if (!strcmp(failReason, "link")) beep(3, 60, 80);
    } else if (lastFail[0] && strcmp(lastFail, "estop") != 0 && !failReason[0]) {
      wsLog("Safety stop cleared");
    }
    lastFail = failReason;
  }
  if (needRelease != lastNeedRel) {
    if (!needRelease && engaged && armed) wsLog("Ready - tongue released, you can steer now");
    lastNeedRel = needRelease;
  }
}

void sendTelemetry() {
  // the page rebuilds the raw sensor grids from the map, so only the map is sent
  static char buf[1400];
  int n = snprintf(buf, sizeof(buf), "{\"t\":\"s\",\"w\":%d,\"h\":%d,\"g\":[", gridW, gridH);
  for (int i = 0; i < NUM_CELLS; i++)
    n += snprintf(buf + n, sizeof(buf) - n, i ? ",%d" : "%d", (int)grid[i]);
  int jx = (int)((outL - outR) / 2.0f / 255.0f * 100.0f);    // joystick-equivalent X/Y, -100..100
  int jy = (int)((outL + outR) / 2.0f / 255.0f * 100.0f);
  n += snprintf(buf + n, sizeof(buf) - n,
    "],\"x\":%.3f,\"y\":%.3f,\"p\":%d,\"pr\":%d,\"ti\":%d,\"ev\":%d,\"ic\":%d,\"d\":\"%c\",\"c\":\"%c\","
    "\"tl\":%d,\"tr\":%d,\"l\":%d,\"r\":%d,\"k\":%d,\"a\":%d,\"b\":%d,\"mtu\":%d,"
    "\"fps\":%d,\"bat\":%d,\"vc\":%d,\"m\":%d,\"f\":\"%s\",\"cal\":%d,"
    "\"en\":%d,\"ep\":%d,\"go\":%d,\"gt\":\"%s\",\"ac\":%d,\"jx\":%d,\"jy\":%d}",
    cX, cY, (int)totalP, pressed ? 1 : 0, pressTier, effLevel, inCentre ? 1 : 0, activeDir, candDir,
    (int)targetL, (int)targetR, (int)outL, (int)outR, millis() < kickUntil ? 1 : 0,
    armed ? 1 : 0, bleConnected ? 1 : 0, bleMtu, fps, cfg.mBat ? batteryMv : 0, (int)carMv,
    millis() < manualUntil ? 1 : 0, failReason, calLeft > 0 ? 1 : 0,
    engaged ? 1 : 0, engProg, gestureOn ? 1 : 0, gateReason, activeCells, jx, jy);
  ws.broadcastTXT(buf, n);
}

// once per second: link quality and heartbeat details
void sendLinkStats(unsigned long now) {
  static uint32_t lastRx = 0;
  uint32_t rx = rxFrames;
  int hz = rx - lastRx;
  lastRx = rx;
  if (bleConnected && bleClient) bleRssi = bleClient->getRssi();
  // the current gap also counts (no packet at all for a while)
  uint32_t g = maxGapMs, cur = staleMs(now);
  if (bleConnected && !xDozing && cur > g) g = cur;
  char buf[420];
  int n = snprintf(buf, sizeof(buf),
    "{\"t\":\"lk\",\"hz\":%d,\"lost\":%lu,\"crc\":%lu,\"dup\":%lu,\"ooo\":%lu,\"gap\":%lu,\"rssi\":%d,"
    "\"xt\":%d,\"xf\":%d,\"xth\":%d,\"xw\":%d,\"old\":%d,\"up\":%lu,\"b\":%d,"
    "\"r1\":%d,\"r2\":%d,\"txf\":%d,\"lp\":%lu,\"bo\":%lu,\"dz\":%d}",
    hz, (unsigned long)lostCnt, (unsigned long)crcErr, (unsigned long)dupCnt, (unsigned long)oooCnt,
    (unsigned long)g, bleConnected ? bleRssi : 0, (int)xTemp, (int)xFw, (int)xThld, xWdt ? 1 : 0,
    (oldFwAt != 0 && now - oldFwAt < 1500) ? 1 : 0, now / 1000, bleConnected ? 1 : 0,
    (int)xRead1, (int)xRead2, (int)xTxFail, (unsigned long)(loopMaxUs / 1000), (unsigned long)boCount,
    (bleConnected && xDozing) ? 1 : 0);
  ws.broadcastTXT(buf, n);
  maxGapMs = 0;
  loopMaxUs = 0;
}

void onWsEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  if (type == WStype_CONNECTED) {
    String c = cfgJson();
    ws.sendTXT(num, c);
    String hello = "{\"t\":\"log\",\"m\":\"Dashboard connected. Car firmware v11. Last car restart: " + String(resetReasonText()) + "\"}";
    ws.sendTXT(num, hello);
    if (bootedFromBrownout) {
      String w = "{\"t\":\"log\",\"m\":\"WARNING: the car restarted because its supply voltage dipped (BROWN-OUT, " + String(boCount) +
                 " time(s) since power-on). It started on E-STOP. Usually the motors pull the battery down - see README v7.\"}";
      ws.sendTXT(num, w);
    }
  } else if (type == WStype_TEXT) {
    String s; s.reserve(length);
    for (size_t i = 0; i < length; i++) s += (char)payload[i];
    handleCommand(s);
  }
}

// =====================================================================
// SETUP / LOOP
// =====================================================================
void setup() {
  Serial.begin(115200);

  int pins[] = {FL_IN1, FL_IN2, FL_EN, FR_IN1, FR_IN2, FR_EN,
                RL_IN1, RL_IN2, RL_EN, RR_IN1, RR_IN2, RR_EN};
  for (int i = 0; i < 12; i++) { pinMode(pins[i], OUTPUT); digitalWrite(pins[i], LOW); }
  pinMode(STATUS_LED, OUTPUT);
  digitalWrite(STATUS_LED, LOW);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  hardStop();

  loadConfig();
  armed = cfg.armBoot;
  if (esp_reset_reason() == ESP_RST_BROWNOUT) {
    if (boMagic != 0xB0B0CAFE) { boMagic = 0xB0B0CAFE; boCount = 0; }
    boCount++;
    bootedFromBrownout = true;
    armed = false;               // don't drive straight into another brown-out
  } else if (esp_reset_reason() == ESP_RST_POWERON || boMagic != 0xB0B0CAFE) {
    boMagic = 0xB0B0CAFE; boCount = 0;
  }
  engaged = !cfg.engReq;          // the user must engage with the gesture after every power-on
  needRelease = true;
  updateGridSize();

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS, AP_CHANNEL);
  // Lower Wi-Fi transmit power: plenty for a phone next to the car, and much
  // smaller current spikes on a battery that also runs the motors.
  WiFi.setTxPower(WIFI_TX_POWER);
  http.on("/", []() { http.send_P(200, "text/html", INDEX_HTML); });
  http.onNotFound([]() { http.sendHeader("Location", "/"); http.send(302); });
  http.begin();
  ws.begin();
  ws.onEvent(onWsEvent);

  NimBLEDevice::init("MobiTongue-Car");
  NimBLEDevice::setMTU(247);
  NimBLEScan* scan = NimBLEDevice::getScan();
  scan->setScanCallbacks(&scanCB, false);
  scan->setActiveScan(true);
  // Wi-Fi and Bluetooth share ONE radio. Scanning 80 % of the time starved Wi-Fi
  // (slow to join, page not loading). 30 % still finds the mouthpiece within a
  // second or two, because it advertises every 20 ms.
  scan->setInterval(100);
  scan->setWindow(30);
  NimBLEDevice::setPower(9);       // +9 dBm: stronger link while the motors make electrical noise


  // HARDWARE WATCHDOG: restart if loop() stops running for 8 s
  esp_task_wdt_config_t wcfg;
  wcfg.timeout_ms = WDT_TIMEOUT_MS;
  wcfg.idle_core_mask = 0;
  wcfg.trigger_panic = true;
  if (esp_task_wdt_reconfigure(&wcfg) != ESP_OK) esp_task_wdt_init(&wcfg);
  enableLoopWDT();                 // the Arduino core feeds it after every loop()

  Serial.println();
  Serial.println("MobiTongue car ready (v11)");
  Serial.printf("Last restart: %s\n", resetReasonText());
  Serial.printf("Wi-Fi: %s / %s  ->  http://%s\n", AP_SSID, AP_PASS, WiFi.softAPIP().toString().c_str());
  if (bootedFromBrownout) Serial.printf("WARNING: BROWN-OUT restart #%lu - starting on E-STOP\n", (unsigned long)boCount);
  Serial.println(armed ? "Armed at boot" : "Disarmed at boot - press ARM on the dashboard");
  if (cfg.engReq) Serial.println("Engage: press HARD in the centre and hold to start tongue control");
}

void loop() {
  unsigned long now = millis();
  uint32_t loopStartUs = micros();

  http.handleClient();
  ws.loop();
  bleService();
  now = millis();                  // bleService may have blocked while connecting
  updateStatusLed(now);
  updateBuzzer(now);

  static String line;
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\n' || ch == '\r') { handleCommand(line); line = ""; }
    else if (line.length() < 64) line += ch;
  }

  if (frameReady) {
    uint16_t raw[NUM_CELLS]; uint8_t flags; uint16_t bat;
    portENTER_CRITICAL(&frameMux);
    memcpy(raw, readyVals, sizeof(raw)); flags = readyFlags; bat = readyBat; frameReady = false;
    portEXIT_CRITICAL(&frameMux);
    batteryMv = bat;
    fpsCount++;
    processFrame(raw, flags);
  }

  static unsigned long lastCtl = 0;
  static char prevDir = 'S';
  if (now - lastCtl >= 10) {
    float dt = (now - lastCtl) / 1000.0f;
    if (dt > 0.1f) dt = 0.1f;
    lastCtl = now;
    bool cut = computeTargets(now);

    bool turning = activeDir == 'L' || activeDir == 'R';
    if (activeDir != prevDir) {
      kickUntil = (turning && cfg.kickMs > 0) ? now + cfg.kickMs : 0;
      prevDir = activeDir;
    }

    if (cut) { targetL = targetR = outL = outR = 0; kickUntil = 0; testOut = -1; }
    else if (turning && now < kickUntil) { outL = kickPower(targetL); outR = kickPower(targetR); }
    else {
      outL = approach(outL, targetL, cfg.ramp * dt, cfg.brake * dt);
      outR = approach(outR, targetR, cfg.ramp * dt, cfg.brake * dt);
    }
    if (testOut >= 0) { outL = outR = 0; driveTestOutput(testOut, (int)min((float)cfg.turnPwr, limitPwm())); }
    else drive((int)outL, (int)outR);
    logCommandChanges();
    sendStateToXiao();
    updateDoze(now);
  }

  static unsigned long lastSec = 0;
  static uint32_t rxAtSec = 0;
  if (now - lastSec >= 1000) {
    uint32_t rx = rxFrames;
    fps = rx - rxAtSec; rxAtSec = rx;            // valid frames per second (counted on arrival)
    fpsCount = 0; lastSec = now;
    if (ws.connectedClients() > 0) sendLinkStats(now);
  }

  static unsigned long lastTx = 0;
  if (now - lastTx >= 100 && ws.connectedClients() > 0) { lastTx = now; sendTelemetry(); }   // 10 per second

  if (cfgDirty && now - cfgDirtyAt > 500) { saveConfig(); wsLog("Settings saved on the car"); }

  readCarBattery(now);

  uint32_t took = micros() - loopStartUs;
  if (took > loopMaxUs) loopMaxUs = took;
}
