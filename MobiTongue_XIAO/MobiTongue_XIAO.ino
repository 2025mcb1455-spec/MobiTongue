/*
 * MobiTongue - Mouthpiece firmware (Seeed Studio XIAO nRF52840)   v6
 * ---------------------------------------------------------------
 * Reads two DFRobot SEN0705 4x8 tactile arrays on one UART bus
 * (address 1 and address 2) and streams every frame to the car
 * (ESP32) over Bluetooth Low Energy. No phone or laptop in between.
 *
 * All steering maths runs on the ESP32 so every setting can be changed
 * live from the web dashboard.
 *
 * NEW IN v6 (battery + wireless update):
 *   - DOZE: when nothing has touched the mouthpiece for a while (time set in the
 *     dashboard), the car tells the XIAO to doze. It then reads the sensors only
 *     5 times a second and sleeps in between. Any touch wakes it AT ONCE by itself
 *     (no need to wait for the car). Each packet says whether it is dozing.
 *   - The processor now sleeps between frames (before, loop() spun at 100 %).
 *   - No car connected: sensors checked once a second, slow advertising after
 *     30 s (1 per second) -> much less power while the car is off.
 *   - DEEP SLEEP (optional, off by default): no car for DEEP_SLEEP_MIN minutes
 *     -> System OFF (about 5 uA for the XIAO itself). Wakes from: the wake button
 *     (WAKE_PIN), plugging in USB, or the reset button.
 *   - WIRELESS UPDATE: the dashboard button "Mouthpiece update mode" restarts the
 *     XIAO into its Bluetooth bootloader ("AdaDFU"). Then update it from a phone
 *     with the nRF Connect app and the .zip from Arduino. See README v9.
 *     Refused while the user is ENGAGED.
 *
 * NEW IN v5 (reliability):
 *   - USB serial messages can never freeze the program any more. (On this
 *     board a USB print waits forever if a PC program has the port open but
 *     isn't reading it. v4 printed every 2 s, so it could hang: green LED
 *     stuck on, no data to the car.)
 *   - LOOP GUARD: if the main program ever stops for 3 s, the XIAO restarts
 *     itself automatically (works during uploads too, unlike the hardware watchdog).
 *   - Green LED is also switched directly on connect / disconnect.
 *   - Receive-buffer flush is limited, frame rate 33 per second.
 *
 * NEW IN v4 (speed):
 *   - Sensors switched to 50 Hz scanning (factory default 20 Hz made every
 *     read wait up to 50 ms, so only ~8 frames per second got through).
 *   - Shorter read timeout and a fast receive-buffer flush before each read.
 *   - Up to 40 frames per second (was 25).
 *   - Each packet reports how long each sensor read took and how many
 *     Bluetooth sends failed, so the dashboard can show where any delay comes from.
 *
 * NEW IN v3 (safety):
 *   - Every packet carries a CRC-16 so the car can reject corrupted data.
 *   - 16-bit sequence number so the car can spot lost, duplicated or
 *     out-of-order packets.
 *   - Every packet is also a HEARTBEAT: it carries the XIAO status
 *     (chip temperature, battery, sensor threshold, firmware version).
 *     If the packets stop, the car's watchdog stops the motors.
 *   - Green LED shows whether the user has ENGAGED tongue control
 *     (the car tells the XIAO).
 *   - Optional hardware watchdog (see XIAO_HW_WATCHDOG below).
 *
 * BOARD PACKAGE: "Seeed nRF52 Boards"  (NOT "mbed-enabled")
 *   Board:       Seeed XIAO nRF52840
 * LIBRARIES:     DFRobot_TactileSensor  (Bluefruit is built into the core)
 *
 * LEDs:  blue blinking  = waiting for the car (handled by Bluefruit)
 *        green blinking = connected, tongue control DISENGAGED
 *        green solid    = connected and ENGAGED (car can be driven)
 *        red solid      = a sensor is not answering
 *
 * Data packet v4 (notification, little-endian):
 *   [0]  0xA7 (packet version 4)
 *   [1-2] frame sequence number (uint16)
 *   [3]  flags: bit0 sensor 1 ok, bit1 sensor 2 ok, bit2 last restart was a watchdog reset,
 *              bit3 dozing (slow frames, wakes on touch)
 *   [4]  first cell in this packet   [5] number of cells in this packet
 *   [6-7] battery mV   [8] chip temperature (int8, degrees C)   [9] firmware version (3)
 *   [10-11] sensor-chip threshold currently applied
 *   [12] sensor 1 read time (ms)  [13] sensor 2 read time (ms)  [14] failed Bluetooth sends (counter)
 *   [15..] uint16 cells (cells 0..31 = sensor 1 row*8+col, 32..63 = sensor 2)
 *   [last 2] CRC-16/CCITT (poly 0x1021, start 0xFFFF) of every byte before it
 *
 * Command packet (written by the ESP32):
 *   'T' lo hi  -> set threshold on both sensors
 *   'E' state  -> 0 disengaged, 1 engaged, 2 E-STOP (only changes the green LED)
 *   'Z' on lo hi -> on=1 doze with a frame every (lo|hi<<8) ms, on=0 wake up
 *   'U' 'P' 'D'  -> restart into the Bluetooth update bootloader (not while engaged)
 */

#include <bluefruit.h>
#include <nrf_soc.h>        // sd_temp_get (chip temperature)
#include "DFRobot_TactileSensor.h"

// ------------------------- settings ---------------------------------
#define SENSOR_ARRAY_SIZE 32
#define FRAME_PERIOD_MS   30      // up to 33 frames per second (each frame = one heartbeat)
#define LOOP_GUARD_MS     3000    // restart if loop() is stuck this long
#define SERIAL_REPORT     1       // 1 = timing report on USB serial every 2 s (never blocks)
#define SENSOR_TIMEOUT_MS 60      // give up on a sensor reply after this long (library default 100)
#define DEFAULT_THLD      20      // sensor-chip threshold at power-on (factory default is 50)
#define DEBUG_CSV         0       // 1 = also print CSV frames to USB serial
#define FW_VERSION        6

// ---- power saving ----
#define DOZE_DEFAULT_MS   200     // frame period while dozing (the car sends its own value)
#define WAKE_DELTA        30      // a cell changing this much (raw counts) wakes the XIAO at once
#define NO_CAR_PERIOD_MS  1000    // sensor check period while no car is connected
// DEEP SLEEP: minutes with no car before the XIAO switches itself fully off.
// 0 = never (default). While it is off it can't be found by the car: it wakes
// only from the WAKE_PIN button, plugging in USB, or the reset button.
#define DEEP_SLEEP_MIN    0
// Optional wake button: a push button between this pin and GND (e.g. D1).
// -1 = no button. Never use D6/D7 (sensor UART).
#define WAKE_PIN          -1
// Optional sensor power switch: a pin that turns the sensors' supply on (HIGH)
// through a load switch / P-MOSFET circuit, so deep sleep also cuts their current.
// -1 = sensors are powered directly (default).
#define SENSOR_PWR_PIN    -1

// Hardware watchdog: restarts the XIAO if the program freezes for 8 s.
// The car already stops by itself when packets stop, so this only adds
// automatic recovery. Leave it 0 while you are still uploading new code
// often: once the watchdog runs, some bootloader versions don't feed it,
// so an upload can be cut off. If that happens, double-tap RESET and upload again.
#define XIAO_HW_WATCHDOG  0

// 128-bit UUIDs (must match the ESP32 sketch)
// Service  7a1e0001-5c4b-4f2e-9b6a-2d3c4e5f6071
// Data     7a1e0002-...   (notify, XIAO -> ESP32)
// Command  7a1e0003-...   (write,  ESP32 -> XIAO)
const uint8_t SVC_UUID[16]  = {0x71,0x60,0x5F,0x4E,0x3C,0x2D,0x6A,0x9B,0x2E,0x4F,0x4B,0x5C,0x01,0x00,0x1E,0x7A};
const uint8_t DATA_UUID[16] = {0x71,0x60,0x5F,0x4E,0x3C,0x2D,0x6A,0x9B,0x2E,0x4F,0x4B,0x5C,0x02,0x00,0x1E,0x7A};
const uint8_t CMD_UUID[16]  = {0x71,0x60,0x5F,0x4E,0x3C,0x2D,0x6A,0x9B,0x2E,0x4F,0x4B,0x5C,0x03,0x00,0x1E,0x7A};

#define PKT_MAGIC  0xA7
#define PKT_HDR    15
#define PKT_CRC    2
#define NUM_CELLS  64

// ------------------------- objects ----------------------------------
DFRobot_TactileSensor sensor1(1, &Serial1);
DFRobot_TactileSensor sensor2(2, &Serial1);

BLEService        mtService(SVC_UUID);
BLECharacteristic dataChr(DATA_UUID);
BLECharacteristic cmdChr(CMD_UUID);

volatile uint16_t connHandle = BLE_CONN_HANDLE_INVALID;
volatile int      pendingThld = -1;     // set by the BLE write callback, applied in loop()
volatile uint8_t  carState = 0;         // 0 disengaged, 1 engaged, 2 E-STOP (sent by the car)
uint16_t cells[NUM_CELLS];
uint16_t frameSeq = 0;
uint16_t currentThld = DEFAULT_THLD;
float    vbatFiltered = 0;
int8_t   chipTempC = 0;
bool     wdtResetSeen = false;
volatile int8_t   pendingDoze = -1;     // set by the 'Z' command, applied in loop()
volatile uint16_t pendingDozeMs = DOZE_DEFAULT_MS;
volatile bool     pendingOta = false;   // set by the 'U' 'P' 'D' command
bool     dozing = false;
uint16_t dozeMs = DOZE_DEFAULT_MS;
uint16_t dozeRef[NUM_CELLS];             // sensor values when the doze started
unsigned long noCarSince = 0;            // for deep sleep
uint8_t  readMs[2] = {0, 0};         // how long the last read of each sensor took
uint8_t  txFails = 0;                // Bluetooth sends that timed out (wraps at 255)

// ------------------------- loop guard -------------------------------
// A FreeRTOS timer checks that loop() is still running. Before restarting it
// sets a mark in the retained register GPREGRET2, so the next start can report it.
SoftwareTimer loopGuard;
volatile uint32_t loopBeat = 0;
#define GUARD_MARK 0x4C
bool guardResetSeen = false;

void loopGuardCheck(TimerHandle_t) {
  static uint32_t lastBeat = 0, sameFor = 0;
  if (loopBeat != lastBeat) { lastBeat = loopBeat; sameFor = 0; return; }
  sameFor += 500;
  if (sameFor >= LOOP_GUARD_MS) {
    sd_power_gpregret_set(1, GUARD_MARK);     // register 1 = GPREGRET2 (SoftDevice API)
    NVIC_SystemReset();
  }
}

// ------------------------- non-blocking USB serial ------------------
// Only prints when there is room in the USB buffer, so it can never block.
void say(const char* msg) {
  size_t n = strlen(msg);
  if (Serial && Serial.availableForWrite() >= (int)(n + 2)) { Serial.write(msg, n); Serial.write("\r\n"); }
}

// ------------------------- CRC-16/CCITT -----------------------------
uint16_t crc16(const uint8_t* d, size_t n) {
  uint16_t crc = 0xFFFF;
  while (n--) {
    crc ^= (uint16_t)(*d++) << 8;
    for (int i = 0; i < 8; i++) crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : (crc << 1);
  }
  return crc;
}

// ------------------------- LEDs (active LOW on XIAO) ----------------
void led(int pin, bool on) {
  digitalWrite(pin, on ? LOW : HIGH);
}

void updateGreenLed() {
#ifdef LED_GREEN
  bool on;
  unsigned long t = millis();
  if (connHandle == BLE_CONN_HANDLE_INVALID) on = false;
  else if (carState == 1) on = true;                 // engaged: solid
  else if (carState == 2) on = (t / 150) % 2;        // E-STOP: fast blink
  else if (dozing) on = (t % 3000) < 40;             // dozing: tiny blink every 3 s
  else on = (t % 1000) < 120;                        // disengaged: short blink every second
  led(LED_GREEN, on);
#endif
}

// ------------------------- BLE callbacks ----------------------------
void onConnect(uint16_t handle) {
  connHandle = handle;
  carState = 0;
  dozing = false;
  say("Car connected");
}

void onDisconnect(uint16_t handle, uint8_t reason) {
  (void)handle;
  connHandle = BLE_CONN_HANDLE_INVALID;
  carState = 0;
  dozing = false;
  noCarSince = millis();
#ifdef LED_GREEN
  led(LED_GREEN, false);                  // don't rely on loop() for this
#endif
  char m[48];
  snprintf(m, sizeof(m), "Car disconnected, reason 0x%02X", reason);
  say(m);
}

void onCommand(uint16_t handle, BLECharacteristic* chr, uint8_t* data, uint16_t len) {
  (void)handle; (void)chr;
  if (len >= 3 && data[0] == 'T') pendingThld = data[1] | (data[2] << 8);   // applied in loop()
  else if (len >= 2 && data[0] == 'E') carState = data[1];
  else if (len >= 2 && data[0] == 'Z') {
    if (len >= 4) pendingDozeMs = constrain(data[2] | (data[3] << 8), 50, 1000);
    pendingDoze = data[1] ? 1 : 0;
  }
  else if (len >= 3 && data[0] == 'U' && data[1] == 'P' && data[2] == 'D') pendingOta = true;
}

// ------------------------- battery / temperature --------------------
uint16_t readBatteryMilliVolts() {
#if defined(PIN_VBAT) && defined(VBAT_ENABLE)
  uint32_t raw = analogRead(PIN_VBAT);                 // 12-bit, 3.6 V reference
  float v = raw * 3600.0f / 4095.0f * (1510.0f / 510.0f);
  if (vbatFiltered == 0) vbatFiltered = v;
  vbatFiltered = vbatFiltered * 0.9f + v * 0.1f;
  return (uint16_t)vbatFiltered;
#else
  return 0;
#endif
}

void readChipTemperature() {
  static unsigned long last = 0;
  if (millis() - last < 1000) return;
  last = millis();
  int32_t t4 = 0;                                     // 0.25 degree steps
  if (sd_temp_get(&t4) == NRF_SUCCESS) chipTempC = (int8_t)constrain(t4 / 4, -40, 125);
}

// ------------------------- hardware watchdog ------------------------
void watchdogStart() {
#if XIAO_HW_WATCHDOG
  NRF_WDT->CONFIG = (WDT_CONFIG_HALT_Pause << WDT_CONFIG_HALT_Pos) | (WDT_CONFIG_SLEEP_Run << WDT_CONFIG_SLEEP_Pos);
  NRF_WDT->CRV = 8 * 32768;                           // 8 seconds
  NRF_WDT->RREN = WDT_RREN_RR0_Msk;
  NRF_WDT->TASKS_START = 1;
#endif
}

void watchdogFeed() {
#if XIAO_HW_WATCHDOG
  NRF_WDT->RR[0] = WDT_RR_RR_Reload;
#endif
}

// ------------------------- sensors ----------------------------------
bool readSensor(DFRobot_TactileSensor& s, int offset) {
  // Throw away any stray bytes quickly. (The library also does this, but
  // waits 2 ms per byte, which can add over 100 ms after a late reply.)
  for (int i = 0; i < 300 && Serial1.available(); i++) Serial1.read();
  unsigned long t0 = millis();
  sAdcDatas_t d = s.getDatas();
  unsigned long dt = millis() - t0;
  readMs[offset ? 1 : 0] = dt > 255 ? 255 : dt;
  if (d.result != 0) {
    for (int i = 0; i < 32; i++) cells[offset + i] = 0;
    return false;
  }
  for (int r = 0; r < 4; r++)
    for (int c = 0; c < 8; c++)
      cells[offset + r * 8 + c] = (uint16_t)d.adcval[r][c];
  return true;
}

void applyThreshold(uint16_t t) {
  sensor1.setThld(t);
  delay(5);
  sensor2.setThld(t);
  delay(5);
  currentThld = t;
  char m[40];
  snprintf(m, sizeof(m), "Sensor threshold set to %u", t);
  say(m);
}

// ------------------------- sending ----------------------------------
void sendFrame(uint8_t flags, uint16_t vbat) {
  uint16_t h = connHandle;
  if (h == BLE_CONN_HANDLE_INVALID) return;
  if (!dataChr.notifyEnabled(h)) return;

  BLEConnection* conn = Bluefruit.Connection(h);
  uint16_t mtu = conn ? conn->getMtu() : 23;
  int maxPayload = (int)mtu - 3;
  if (maxPayload > 244) maxPayload = 244;
  int perPacket = (maxPayload - PKT_HDR - PKT_CRC) / 2;
  if (perPacket > NUM_CELLS) perPacket = NUM_CELLS;
  if (perPacket < 1) return;

  uint8_t buf[244];
  for (int start = 0; start < NUM_CELLS; start += perPacket) {
    int n = min(perPacket, NUM_CELLS - start);
    buf[0]  = PKT_MAGIC;
    buf[1]  = frameSeq & 0xFF;
    buf[2]  = frameSeq >> 8;
    buf[3]  = flags;
    buf[4]  = (uint8_t)start;
    buf[5]  = (uint8_t)n;
    buf[6]  = vbat & 0xFF;
    buf[7]  = vbat >> 8;
    buf[8]  = (uint8_t)chipTempC;
    buf[9]  = FW_VERSION;
    buf[10] = currentThld & 0xFF;
    buf[11] = currentThld >> 8;
    buf[12] = readMs[0];
    buf[13] = readMs[1];
    buf[14] = txFails;
    for (int i = 0; i < n; i++) {
      buf[PKT_HDR + 2 * i]     = cells[start + i] & 0xFF;
      buf[PKT_HDR + 2 * i + 1] = cells[start + i] >> 8;
    }
    int len = PKT_HDR + 2 * n;
    uint16_t crc = crc16(buf, len);
    buf[len]     = crc & 0xFF;
    buf[len + 1] = crc >> 8;
    if (!dataChr.notify(h, buf, len + PKT_CRC)) txFails++;   // waited 100 ms for a free slot
  }
  frameSeq++;
}

void printCsv(uint8_t flags) {
  for (int s = 0; s < 2; s++) {
    if (!(flags & (1 << s))) { Serial.print("E,"); Serial.println(s + 1); continue; }
    Serial.print("S"); Serial.print(s + 1);
    for (int i = 0; i < 32; i++) { Serial.print(","); Serial.print(cells[s * 32 + i]); }
    Serial.println();
  }
}

// ------------------------- wireless update ---------------------------
// Restart into the Adafruit/Seeed bootloader in Bluetooth update mode. It then
// advertises as "AdaDFU" and waits (no time limit) for the nRF Connect app.
// Pressing reset (or power off/on) without updating just starts this program again.
void startOtaUpdate() {
  pendingOta = false;
  if (carState == 1) { say("Update refused: user is ENGAGED"); return; }
  say("Restarting into Bluetooth update mode (AdaDFU)...");
  uint16_t h = connHandle;
  if (h != BLE_CONN_HANDLE_INVALID) Bluefruit.disconnect(h);
  for (int i = 0; i < 6; i++) {                     // quick green/red flash, also lets the disconnect go out
#ifdef LED_GREEN
    led(LED_GREEN, i % 2 == 0);
#endif
#ifdef LED_RED
    led(LED_RED, i % 2 == 1);
#endif
    delay(80);
  }
  // GPREGRET = 0xA8 tells the bootloader to start in Bluetooth (OTA) update mode.
  // Written through the SoftDevice, because the radio stack owns the POWER registers.
  sd_power_gpregret_clr(0, 0xFF);
  sd_power_gpregret_set(0, 0xA8);
  NVIC_SystemReset();
}

// ------------------------- deep sleep -------------------------------
bool usbPowered() {
  uint32_t st = 0;
  sd_power_usbregstatus_get(&st);
  return st & POWER_USBREGSTATUS_VBUSDETECT_Msk;
}

void deepSleep() {
  say("No car for a long time - switching off (deep sleep)");
  delay(50);
  Bluefruit.autoConnLed(false);                     // stop Bluefruit driving the blue LED
  Bluefruit.Advertising.stop();
#ifdef LED_GREEN
  led(LED_GREEN, false);
#endif
#ifdef LED_RED
  led(LED_RED, false);
#endif
#ifdef LED_BLUE
  led(LED_BLUE, false);
#endif
#if SENSOR_PWR_PIN >= 0
  digitalWrite(SENSOR_PWR_PIN, LOW);               // sensors off (pin state is kept while off)
#endif
  loopGuard.stop();
#if WAKE_PIN >= 0
  systemOff(WAKE_PIN, 0);                           // wake when the button pulls the pin LOW
#else
  sd_power_system_off();                            // wake from USB plug-in or reset only
#endif
  // System OFF never returns: waking up is a fresh start of setup()
}

// ------------------------- doze -------------------------------------
// true if any cell moved more than WAKE_DELTA from the value when the doze began
bool touchedSinceDoze() {
  for (int i = 0; i < NUM_CELLS; i++) {
    int d = (int)cells[i] - (int)dozeRef[i];
    if (d > WAKE_DELTA || d < -WAKE_DELTA) return true;
  }
  return false;
}

// ------------------------- setup ------------------------------------
void startAdvertising() {
  Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
  Bluefruit.Advertising.addTxPower();
  Bluefruit.Advertising.addService(mtService);      // the ESP32 looks for this UUID
  Bluefruit.ScanResponse.addName();
  Bluefruit.Advertising.restartOnDisconnect(true);
  Bluefruit.Advertising.setInterval(32, 1600);       // 20 ms for 30 s, then 1 s (saves power)
  Bluefruit.Advertising.setFastTimeout(30);
  Bluefruit.Advertising.start(0);                    // advertise forever
}

void setup() {
  // Was the last restart caused by the watchdog? (read before the SoftDevice starts)
  wdtResetSeen = (NRF_POWER->RESETREAS & POWER_RESETREAS_DOG_Msk) != 0;
  NRF_POWER->RESETREAS = 0xFFFFFFFF;                 // clear for next time
  guardResetSeen = (NRF_POWER->GPREGRET2 & 0xFF) == GUARD_MARK;   // SoftDevice not started yet
  NRF_POWER->GPREGRET2 = 0;

  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 2000) delay(10);
  if (wdtResetSeen)   say("NOTE: restarted by the hardware watchdog");
  if (guardResetSeen) say("NOTE: restarted by the loop guard (the program had stopped)");

#if SENSOR_PWR_PIN >= 0
  pinMode(SENSOR_PWR_PIN, OUTPUT);
  digitalWrite(SENSOR_PWR_PIN, HIGH);               // sensors on
  delay(100);
#endif
#ifdef LED_GREEN
  pinMode(LED_GREEN, OUTPUT); led(LED_GREEN, false);
#endif
#ifdef LED_RED
  pinMode(LED_RED, OUTPUT);   led(LED_RED, false);
#endif
#if defined(PIN_VBAT) && defined(VBAT_ENABLE)
  pinMode(VBAT_ENABLE, OUTPUT);
  digitalWrite(VBAT_ENABLE, LOW);
  analogReadResolution(12);
#endif

  // ---- sensors ----
  Serial1.begin(115200);
  delay(200);
  for (int tries = 0; tries < 5; tries++) {
    bool ok1 = sensor1.begin(SENSOR_ARRAY_SIZE) == 0;
    bool ok2 = sensor2.begin(SENSOR_ARRAY_SIZE) == 0;
    char m[48];
    snprintf(m, sizeof(m), "Sensor 1: %s   Sensor 2: %s", ok1 ? "OK" : "FAILED", ok2 ? "OK" : "FAILED");
    say(m);
    if (ok1 && ok2) break;
    delay(300);
  }
  sensor1.setTimeoutTimeMs(SENSOR_TIMEOUT_MS);
  sensor2.setTimeoutTimeMs(SENSOR_TIMEOUT_MS);
  sensor1.setSampleRate(eSampleRate50Hz);       // 50 scans per second instead of 20
  sensor2.setSampleRate(eSampleRate50Hz);
  applyThreshold(DEFAULT_THLD);

  // ---- BLE ----
  Bluefruit.configPrphBandwidth(BANDWIDTH_MAX);  // allows MTU 247 -> whole frame in one packet
  Bluefruit.begin();
  Bluefruit.setTxPower(8);                       // maximum radio power: better range
  Bluefruit.setName("MobiTongue");
  Bluefruit.Periph.setConnectCallback(onConnect);
  Bluefruit.Periph.setDisconnectCallback(onDisconnect);
  Bluefruit.Periph.setConnInterval(8, 12);       // 10-15 ms (the car asks for the same)

  mtService.begin();

  dataChr.setProperties(CHR_PROPS_NOTIFY);
  dataChr.setPermission(SECMODE_OPEN, SECMODE_NO_ACCESS);
  dataChr.setMaxLen(244);
  dataChr.begin();

  cmdChr.setProperties(CHR_PROPS_WRITE | CHR_PROPS_WRITE_WO_RESP);
  cmdChr.setPermission(SECMODE_NO_ACCESS, SECMODE_OPEN);
  cmdChr.setMaxLen(20);
  cmdChr.setWriteCallback(onCommand);
  cmdChr.begin();

  startAdvertising();
  watchdogStart();
  loopGuard.begin(500, loopGuardCheck);
  loopGuard.start();
  noCarSince = millis();
  say("MobiTongue mouthpiece v6 ready - advertising as 'MobiTongue'");
}

// ------------------------- loop -------------------------------------
void loop() {
  loopBeat++;
  watchdogFeed();
  updateGreenLed();
  readChipTemperature();

  if (pendingThld >= 0) {
    int t = pendingThld;
    pendingThld = -1;
    applyThreshold((uint16_t)t);
  }
  if (pendingOta) startOtaUpdate();
  if (pendingDoze >= 0) {
    bool on = pendingDoze == 1;
    pendingDoze = -1;
    dozeMs = pendingDozeMs;
    if (on && !dozing) { memcpy(dozeRef, cells, sizeof(cells)); say("Dozing (no touch)"); }
    if (!on && dozing) say("Awake (car asked)");
    dozing = on && connHandle != BLE_CONN_HANDLE_INVALID;
  }

  bool connected = connHandle != BLE_CONN_HANDLE_INVALID;
  unsigned long now = millis();
#if DEEP_SLEEP_MIN > 0
  if (!connected && now - noCarSince >= DEEP_SLEEP_MIN * 60000UL && !usbPowered()) deepSleep();
#endif

  static unsigned long lastFrame = 0;
  uint32_t period = !connected ? NO_CAR_PERIOD_MS : dozing ? dozeMs : FRAME_PERIOD_MS;
  unsigned long since = now - lastFrame;
  if (since < period) {
    // sleep until the next frame is due (max 10 ms so the LED and commands stay responsive)
    unsigned long wait = period - since;
    delay(wait > 10 ? 10 : wait);
    return;
  }
  lastFrame = now;

  uint8_t flags = 0;
  if (readSensor(sensor1, 0))  flags |= 0x01;
  delay(2);
  if (readSensor(sensor2, 32)) flags |= 0x02;
  if (wdtResetSeen || guardResetSeen) flags |= 0x04;

  // a touch while dozing wakes the XIAO at once; this frame already goes out at full detail
  if (dozing && touchedSinceDoze()) { dozing = false; say("Awake (touch)"); }
  if (dozing) flags |= 0x08;

#ifdef LED_RED
  led(LED_RED, (flags & 0x03) != 0x03);
#endif

  uint16_t vbat = readBatteryMilliVolts();
  sendFrame(flags, vbat);

#if SERIAL_REPORT
  // once every 2 s: timing report on USB serial (never blocks)
  static unsigned long lastRep = 0;
  static uint16_t framesSinceRep = 0;
  framesSinceRep++;
  if (now - lastRep >= 2000) {
    static char m[112];
    snprintf(m, sizeof(m), "frames/s: %d   read time: sensor1 %d ms, sensor2 %d ms   failed sends: %d   %s",
             (int)(framesSinceRep * 1000UL / (now - lastRep)), readMs[0], readMs[1], txFails,
             !connected ? "waiting for car" : dozing ? "car connected, dozing" : "car connected");
    say(m);
    framesSinceRep = 0;
    lastRep = now;
  }
#endif

#if DEBUG_CSV
  printCsv(flags);
#endif
}
