// Runs the sketch itself against pretend chips on the I2C wires, a turning rotor and a tipping
// bucket. Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>

#include "weather_station.ino"

static int failures_ = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures_++; } } while (0)

uint32_t fakeMs = 0;
std::map<std::string, std::vector<uint8_t>> fakeFiles;
std::map<uint8_t, int32_t> fakeSettings;
int fakeWrites = 0;

// ---------- The world ----------

static float turnsPerSecond = 0;
static bool rotorParkedClosed = false, bucketClosed = false, shorted = false;
static float vaneDegrees = 40;
static bool magnetThere = true;
static double nextTurnAt = 0;
static void (*rotorInterrupt)() = nullptr;

void attachInterrupt(uint8_t pin, void (*f)(), int mode) {
  CHECK(pin == D0 && mode == FALLING);
  rotorInterrupt = f;
}
void delay(uint32_t ms) {
  const uint32_t end = fakeMs + ms;
  if (turnsPerSecond > 0) {
    if (nextTurnAt < fakeMs) nextTurnAt = fakeMs + 500 / turnsPerSecond;
    while (nextTurnAt < end) {
      fakeMs = static_cast<uint32_t>(nextTurnAt);
      rotorInterrupt();
      nextTurnAt += 1000 / turnsPerSecond;
    }
  }
  fakeMs = end;
}
static eAnalogReference reference = AR_INTERNAL_3_0;
void analogReference(eAnalogReference r) { reference = r; }
uint32_t analogRead(uint8_t pin) {
  CHECK(pin == D0 && reference == AR_VDD4);
  if (shorted) return 3;
  // The dip after the rotor's switch closed lasts under a millisecond.
  if (turnsPerSecond > 0 && nextTurnAt - fakeMs > 1000 / turnsPerSecond - 1) return 1200;
  const float down = (bucketClosed ? 1 / 470.0f : 0) + (rotorParkedClosed ? 1 / 1001.0f : 0);
  return static_cast<uint32_t>(4095 / (1 + 100 * down));
}

// ---------- Pretend I2C chips: registers behind an address ----------

struct FakeChip {
  uint8_t address;
  bool fitted;
  uint8_t reg[256];
  uint8_t pointer;
  uint8_t written[4];
  int count;
};
static FakeChip air = {0x44, true, {}, 0, {}, 0}, baro = {0x76, true, {}, 0, {}, 0};
static FakeChip qmcL = {0x0D, true, {}, 0, {}, 0}, qmcP = {0x2C, false, {}, 0, {}, 0}, hmc = {0x1E, false, {}, 0, {}, 0};
static FakeChip* const chips[] = {&air, &baro, &qmcL, &qmcP, &hmc};
static bool airIsFour = false, airDamaged = false;
static float airC = 26.3f, airPercent = 61.2f;
static int pressureStarts = 0;

static void word(uint8_t* at, int v, bool lowFirst) {
  at[lowFirst ? 0 : 1] = v & 0xFF;
  at[lowFirst ? 1 : 0] = v >> 8 & 0xFF;
}
static float gaussX() { return 0.4f + (magnetThere ? 4.5f * cosf(-vaneDegrees / 57.29578f) : 0); }
static float gaussY() { return -0.3f + (magnetThere ? 4.5f * sinf(-vaneDegrees / 57.29578f) : 0); }

// A whole message was written to the chip.
static void obeyMessage(FakeChip& c) {
  if (&c == &air) {
    const bool known = airIsFour ? c.count == 1 && c.written[0] == 0xFD : c.count == 2 && c.written[0] == 0x24 && c.written[1] == 0;
    if (!known) return;
    word(c.reg, static_cast<uint16_t>((airC + 45) / 175 * 65535), false);
    word(c.reg + 3, static_cast<uint16_t>((airIsFour ? (airPercent + 6) / 125 : airPercent / 100) * 65535), false);
    c.reg[2] = climate::crc8(c.reg, 2) ^ (airDamaged ? 1 : 0);
    c.reg[5] = climate::crc8(c.reg + 3, 2);
    c.pointer = 0;
    return;
  }
  if (c.count == 0) return;
  c.pointer = c.written[0];
  if (c.count < 2) return;
  c.reg[c.written[0]] = c.written[1];
  if (&c == &baro && c.written[0] == 0xF4 && (c.written[1] & 3) == 1) {
    pressureStarts++;
    const uint8_t data[6] = {415148 >> 12 & 0xFF, 415148 >> 4 & 0xFF, (415148 & 15) << 4, 519888 >> 12 & 0xFF, 519888 >> 4 & 0xFF, (519888 & 15) << 4};
    memcpy(c.reg + 0xF7, data, 6);
  }
  if (&c == &qmcL && c.written[0] == 0x09 && c.written[1] == 0x1D) {
    word(c.reg + 0, lroundf(gaussX() * 3000), true);
    word(c.reg + 2, lroundf(gaussY() * 3000), true);
    c.reg[0x06] = 1;
  }
  if (&c == &qmcP && c.written[0] == 0x0A && (c.written[1] & 3) == 1) {
    word(c.reg + 1, lroundf(gaussX() * 3750), true);
    word(c.reg + 3, lroundf(gaussY() * 3750), true);
    c.reg[0x09] = 1;
  }
  if (&c == &hmc && c.written[0] == 0x02) {
    word(c.reg + 3, lroundf(gaussX() * 230), false);
    word(c.reg + 5, 1234, false);
    word(c.reg + 7, lroundf(gaussY() * 230), false);
  }
}

static bool hostClock = true, hostData = true, pullData = false, acknowledging = false;
static enum { kIdle, kAddress, kWrite, kRead } state = kIdle;
static int bits = 0;
static uint8_t shift = 0;
static FakeChip* chosen = nullptr;

static void offer() { pullData = !(chosen->reg[chosen->pointer] >> (7 - bits) & 1); }
static void wiresMoved(bool clock, bool data) {
  const bool oldClock = hostClock, oldData = hostData;
  hostClock = clock;
  hostData = data;
  if (oldClock && clock && oldData != data) {  // start or stop
    if (data && state == kWrite && chosen) obeyMessage(*chosen);
    state = data ? kIdle : kAddress;
    bits = 0;
    acknowledging = pullData = false;
    return;
  }
  if (state == kIdle) return;
  if (!oldClock && clock) {
    if (acknowledging) {
      if (state == kRead && data) state = kIdle;  // the host has had enough
    } else {
      if (state != kRead) shift = shift << 1 | data;
      bits++;
    }
    return;
  }
  if (!(oldClock && !clock)) return;
  if (acknowledging) {
    acknowledging = pullData = false;
    bits = 0;
    if (state == kAddress) {
      state = shift & 1 ? kRead : kWrite;
      if (state == kWrite) chosen->count = 0;
    } else if (state == kRead) {
      chosen->pointer++;
    }
    if (state == kRead) offer();
    return;
  }
  if (bits < 8) {
    if (state == kRead) offer();
    return;
  }
  pullData = false;
  if (state == kAddress) {
    chosen = nullptr;
    for (FakeChip* c : chips) if (c->fitted && c->address == shift >> 1) chosen = c;
    if (!chosen) {
      state = kIdle;
      return;
    }
    pullData = true;
  } else if (state == kWrite) {
    if (chosen->count < 4) chosen->written[chosen->count++] = shift;
    pullData = true;
  }
  acknowledging = true;
}

static uint8_t mode[8] = {}, level[8] = {};
static void apply() {
  // Nobody may push a wire up: another chip could be pulling it down.
  CHECK(!(mode[D6] == OUTPUT && level[D6] == HIGH) && !(mode[D7] == OUTPUT && level[D7] == HIGH));
  wiresMoved(mode[D6] != OUTPUT, mode[D7] != OUTPUT);
}
void pinMode(uint8_t pin, uint8_t m) {
  mode[pin] = m;
  if (pin == D0) CHECK(m == INPUT);
  else apply();
}
void digitalWrite(uint8_t pin, uint8_t l) { level[pin] = l; apply(); }
int digitalRead(uint8_t pin) { return pin == D7 && mode[D7] != OUTPUT && !pullData ? HIGH : LOW; }

// ---------- The sensor's life ----------

static bool receiverThere = true;
static int early = 0;
static sensorlink::Report round() {
  sensorlink::Report r;
  r.batteryMv = 4000;
  measure(r, 25);
  reported(receiverThere);
  CHECK(reference == AR_INTERNAL_3_0);
  return r;
}
// Sleeps as sensor_node.h does, and sends the report of an early wake.
static sensorlink::Report lastEarly;
static void sleepSeconds(uint32_t seconds) {
  const uint32_t start = millis();
  while (millis() - start < seconds * 1000) {
    if (reportNow()) {
      early++;
      lastEarly = round();
    }
    delay(SLEEP_STEP_MS);
  }
}
static int32_t value(const sensorlink::Report& r, uint8_t code) { return r.values.get(code, -9999); }
static void turnVaneRound() {
  const float before = vaneDegrees;
  for (int i = 0; i < 40; i++) {
    vaneDegrees += 9;
    sleepSeconds(1);
  }
  vaneDegrees = before;
}
static void restart() {  // as after a power cut: only the files stay
  windLog = wind::WindLog();
  rainLog = rain::RainLog();
  bucket = rain::BucketInput();
  bucketKnown = filesLoaded = false;
  circle = vane::Circle();
  direction = vane::MeanDirection();
  compass = Compass(wires);
  airSensor = AirSensor(wires);
  setup();
}

int main() {
  baro.reg[0xD0] = 0x58;
  const int calibration[12] = {27504, 26435, -1000, 36477, -10685, 3024, 2855, 140, -7, 15500, -14600, 6000};
  for (int i = 0; i < 12; i++) word(baro.reg + 0x88 + 2 * i, calibration[i], true);
  qmcP.reg[0] = 0x80;
  memcpy(hmc.reg + 0x0A, "H43", 3);

  setup();
  sensorlink::Report r = round();
  CHECK(r.values.list[0].code == sensorlink::kTemperature && r.values.list[0].value == 263);
  CHECK(value(r, sensorlink::kHumidity) == 612);
  CHECK(value(r, sensorlink::kAirPressure) == 10065);
  CHECK(value(r, sensorlink::kWindSpeed) == 0 && value(r, sensorlink::kWindGust) == 0);
  CHECK(value(r, sensorlink::kRain) == 0 && value(r, sensorlink::kRain24h) == 0 && value(r, sensorlink::kRainRate) == 0);
  CHECK(!r.values.find(sensorlink::kWindDirection));  // the circle isn't known yet
  CHECK(value(r, sensorlink::kSensorFault) == 0);

  // Turned round once by hand: known from now on, but told only when there is wind
  turnVaneRound();
  CHECK(circle.ready() && fakeFiles.count("/vane"));
  CHECK(!round().values.find(sensorlink::kWindDirection));
  turnsPerSecond = 5;  // 6.5 m/s
  vaneDegrees = 355;
  sleepSeconds(300);
  vaneDegrees = 15;
  sleepSeconds(300);
  r = round();
  CHECK(abs(value(r, sensorlink::kWindDirection) - 5) <= 2);
  CHECK(abs(value(r, sensorlink::kWindSpeed) - 234) <= 20 && abs(value(r, sensorlink::kWindGust) - 234) <= 5);
  CHECK(early == 0);
  // From north to east it goes from 0 to 90, and the setting for north is added
  vaneDegrees = 90;
  fakeSettings[sensorlink::kOffset] = -20;
  sleepSeconds(600);
  CHECK(abs(value(round(), sensorlink::kWindDirection) - 70) <= 2);
  fakeSettings.clear();

  // Rain while the rotor turns: every tip counts, and the first one is told at once
  early = 0;
  for (int i = 0; i < 25; i++) {
    bucketClosed = !bucketClosed;
    sleepSeconds(6);
  }
  CHECK(early == 1 && value(lastEarly, sensorlink::kRain) == 2);
  r = round();
  CHECK(value(r, sensorlink::kRain) == 50 && value(r, sensorlink::kRain24h) == 50 && value(r, sensorlink::kRainRate) == 300);
  // Rain while the rotor stands with its switch closed
  turnsPerSecond = 0;
  rotorParkedClosed = true;
  for (int i = 0; i < 10; i++) {
    bucketClosed = !bucketClosed;
    sleepSeconds(30);
  }
  CHECK(value(round(), sensorlink::kRain) == 70);
  rotorParkedClosed = false;
  sleepSeconds(1200);
  r = round();
  CHECK(value(r, sensorlink::kRain) == 70 && value(r, sensorlink::kRainRate) == 0 && value(r, sensorlink::kSensorFault) == 0);
  CHECK(!r.values.find(sensorlink::kWindDirection));  // calm

  // Storm: 40 turns a second, told at once and only once, and rain still counts
  early = 0;
  turnsPerSecond = 40;
  sleepSeconds(20);
  CHECK(early == 1 && abs(value(lastEarly, sensorlink::kWindGust) - 1872) <= 60);
  bucketClosed = !bucketClosed;
  sleepSeconds(10);
  CHECK(value(round(), sensorlink::kRain) == 72);
  // A lost report: its gust comes with the next one
  turnsPerSecond = 0;
  sleepSeconds(700);
  round();
  turnsPerSecond = 20;
  sleepSeconds(10);
  turnsPerSecond = 0;
  receiverThere = false;
  round();
  receiverThere = true;
  CHECK(abs(value(round(), sensorlink::kWindGust) - 936) <= 40);

  // Height above the sea
  fakeSettings[sensorlink::kHeightM] = 900;
  CHECK(value(round(), sensorlink::kAirPressure) > 11000);
  fakeSettings.clear();

  // After a power cut the total and the circle are still there, and the bucket's side is no tip
  beforeRestart();
  restart();
  turnsPerSecond = 4;
  vaneDegrees = 200;
  sleepSeconds(60);
  r = round();
  CHECK(value(r, sensorlink::kRain) == 72 && value(r, sensorlink::kRain24h) == 0);
  CHECK(abs(value(r, sensorlink::kWindDirection) - 200) <= 2);

  // The flash is spared: a day of rain and wind is only a few writes
  fakeWrites = 0;
  for (int i = 0; i < 144; i++) {
    bucketClosed = !bucketClosed;
    vaneDegrees = (i * 77) % 360;
    sleepSeconds(600);
    round();
  }
  CHECK(fakeWrites <= 10);

  // Other chips on the boards: SHT4x, and the two other compass chips
  airIsFour = true;
  air.address = 0x45;
  airSensor = AirSensor(wires);
  airC = -4.5f;
  CHECK(value(round(), sensorlink::kTemperature) == -45);
  for (FakeChip* c : {&qmcP, &hmc}) {
    qmcL.fitted = qmcP.fitted = hmc.fitted = false;
    c->fitted = true;
    vaneDegrees = 130;
    sleepSeconds(700);
    r = round();
    CHECK(abs(value(r, sensorlink::kWindDirection) - 130) <= 3);
    CHECK(value(r, sensorlink::kSensorFault) == 0);
  }

  // Faults: each part alone, and good again afterwards. No old numbers are sent.
  bool* const parts[] = {&air.fitted, &baro.fitted, &hmc.fitted};
  const uint8_t codes[] = {sensorlink::kTemperature, sensorlink::kAirPressure, sensorlink::kWindDirection};
  for (int i = 0; i < 3; i++) {
    *parts[i] = false;
    for (int n = 0; n < 4; n++) {
      sleepSeconds(600);
      r = round();
    }
    CHECK(value(r, sensorlink::kSensorFault) == 1 && !r.values.find(codes[i]));
    CHECK(r.values.find(sensorlink::kRain) && r.values.find(sensorlink::kWindSpeed));
    *parts[i] = true;
    sleepSeconds(600);
    r = round();
    CHECK(value(r, sensorlink::kSensorFault) == 0 && r.values.find(codes[i]));
  }
  airDamaged = true;
  CHECK(!round().values.find(sensorlink::kTemperature));
  airDamaged = false;
  shorted = true;
  sleepSeconds(90);
  CHECK(value(round(), sensorlink::kSensorFault) == 1);
  shorted = false;
  sleepSeconds(5);
  CHECK(value(round(), sensorlink::kSensorFault) == 0);
  // The vane's magnet falls out
  magnetThere = false;
  sleepSeconds(1800);
  r = round();
  CHECK(value(r, sensorlink::kSensorFault) == 1 && !r.values.find(sensorlink::kWindDirection));

  std::printf(failures_ ? "%d checks failed\n" : "Sketch: all checks passed\n", failures_);
  return failures_ ? EXIT_FAILURE : EXIT_SUCCESS;
}
