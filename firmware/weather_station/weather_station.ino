// Solar weather station: Seeed XIAO nRF52840 + Wio-SX1262 with a three-cup wind rotor, a wind vane, a
// tipping bucket for rain, and sensors for the air and its pressure. Counts and samples while the
// chip mostly sleeps, and reports every ten minutes, or at once when a shower starts or a strong gust
// comes. Sleeping, radio, LoRaWAN and settings are in sensor_node.h, which every sensor product shares.
#include "i2c_sensors.h"
#include "rain_math.h"
#include "sensor_node.h"
#include "shared_pin.h"
#include "vane_math.h"
#include "wind_math.h"

// The rotor's and the bucket's switch: see shared_pin.h. This pin of the XIAO must not be joined to
// the radio board, which pulls it up through 10 k: cut it, as the README shows.
constexpr uint8_t PIN_SWITCHES = D0;
constexpr uint8_t PIN_CLOCK = D6;  // SCL
constexpr uint8_t PIN_DATA = D7;   // SDA

constexpr uint8_t FAULT_AFTER = 3;  // failed readings in a row, so that one bad moment is no fault

// Counts failures in a row.
class Health {
 public:
  bool note(bool good) {
    failures_ = good ? 0 : failures_ < FAULT_AFTER ? failures_ + 1 : FAULT_AFTER;
    return good;
  }
  bool faulty() const { return failures_ >= FAULT_AFTER; }

 private:
  uint8_t failures_ = 0;
};

TwoWires wires(PIN_CLOCK, PIN_DATA);

// ---------- Wind speed ----------

wind::WindLog windLog;
wind::GustNews gustNews;
wind::Stretch sentGust;  // the one in the report on its way

void rotorTurned() { windLog.turn(millis()); }

// ---------- Rain ----------

rain::BucketInput bucket;
rain::RainLog rainLog;
sharedpin::BucketReader bucketReader;
bool bucketKnown = false;
bool tellingStart = false;  // the report on its way tells that a shower has begun

int32_t switchLevel() { return analogRead(PIN_SWITCHES) * 1000L / 4096; }
void waitForDip() { delay(3); }

void lookAtBucket() {
  analogReference(AR_VDD4);  // the level counts as a share of the supply
  analogSampleTime(20);      // the pin hangs on large resistors
  const sharedpin::Bucket b = bucketReader.look(switchLevel, waitForDip);
  analogReference(AR_INTERNAL_3_0);  // as sensor_node.h needs it for the battery
  analogSampleTime(3);
  const uint32_t now = millis();
  bucket.update(now);
  rainLog.update(now);
  if (b == sharedpin::Bucket::kUnknown) return;
  const bool closed = b == sharedpin::Bucket::kClosed;
  if (!bucketKnown) bucket.begin(closed);
  else if (bucket.look(closed, now)) rainLog.tip(now);
  bucketKnown = true;
}

// The total, kept when the power goes
struct SavedCount {
  uint32_t tips;
  uint32_t inverse;  // ~tips, to find damage
};
constexpr const char* COUNT_FILE = "/count";
constexpr uint32_t SAVE_EVERY_MS = 6UL * 3600 * 1000;  // not more often, to spare the flash

uint32_t tipsBefore = 0;  // from before the last power-up
uint32_t savedTips = 0;
bool filesLoaded = false;

void saveCount() {
  const uint32_t tips = tipsBefore + rainLog.tips();
  if (tips == savedTips) return;
  const SavedCount saved = {tips, ~tips};
  if (writeFile(COUNT_FILE, &saved, sizeof(saved))) savedTips = tips;
}

// ---------- Wind direction ----------

struct SavedCircle {
  vane::Circle::Learned learned;
  uint32_t check;
};
constexpr const char* CIRCLE_FILE = "/vane";
constexpr uint32_t VANE_EVERY_MS = 10000;
// Often at first, so that somebody who has just switched it on can turn the vane round by hand
constexpr uint32_t VANE_AT_FIRST_MS = 10UL * 60 * 1000;
// Below this many turns of the rotor in ten minutes it is calm, and the vane points anywhere.
constexpr uint32_t LEAST_TURNS = 30;
constexpr int32_t STEADY_MG = 250;  // two readings in a row this close count as one steady one

Compass compass(wires);
Health compassHealth;
vane::Circle circle;
vane::MeanDirection direction;
bool circleSaved = false;
uint32_t vaneAt = 0, weakFields = 0;

uint32_t checkOf(const vane::Circle::Learned& l) {
  uint32_t check = 2166136261u ^ l.filled;
  for (int i = 0; i < vane::Circle::kSides; i++) check = (check ^ (uint32_t(uint16_t(l.x[i])) << 16 | uint16_t(l.y[i]))) * 16777619u;
  return check;
}

void saveCircle() {
  if (!circle.ready()) return;
  SavedCircle saved;
  memset(&saved, 0, sizeof(saved));
  saved.learned = circle.learned();
  saved.check = checkOf(saved.learned);
  circleSaved = writeFile(CIRCLE_FILE, &saved, sizeof(saved));
}

void loadFiles() {
  SavedCount count;
  if (readFile(COUNT_FILE, &count, sizeof(count)) && count.inverse == ~count.tips) tipsBefore = count.tips;
  savedTips = tipsBefore;
  SavedCircle saved;
  if (readFile(CIRCLE_FILE, &saved, sizeof(saved)) && saved.check == checkOf(saved.learned)) {
    circle.restore(saved.learned);
    circleSaved = circle.ready();
  }
  filesLoaded = true;
}

void lookAtVane() {
  vaneAt = millis();
  vane::Field a, b;
  if (!compassHealth.note(compass.read(a) && compass.read(b))) return;
  if (labs(a.x - b.x) > STEADY_MG || labs(a.y - b.y) > STEADY_MG) return;  // it swings: next time
  const bool wasReady = circle.ready();
  const bool onCircle = circle.add(b);
  if (!circle.ready()) {
    // Without the magnet there is only the earth's field, and the circle never gets ready.
    if (hypotf(b.x, b.y) < vane::Circle::kLeastRadius) weakFields++;
    else weakFields = 0;
    circleSaved = false;
    return;
  }
  weakFields = 0;
  if (!wasReady || !circleSaved) {
    LOG("Vane: circle known, middle %ld %ld, radius %ld milligauss, chip %s\n", lroundf(circle.x()), lroundf(circle.y()), lroundf(circle.radius()), compass.name());
    saveCircle();
  }
  if (!onCircle) return;
  direction.add(circle.heading(b));
  LOG("Vane: %ld degrees\n", static_cast<long>(vane::compassDegrees(circle.heading(b), VANE_COUNTS_BACKWARDS, setting(sensorlink::kOffset))));
}

// ---------- Air ----------

AirSensor airSensor(wires);
PressureSensor pressureSensor(wires);
Health airHealth, pressureHealth;

// ---------- What every sensor product has to give ----------

void prepareSensor() {
  pinMode(PIN_SWITCHES, INPUT);
  delay(50);  // the capacitors on the pin have to charge first
  wires.begin();
  windLog.begin(millis());
  rainLog.begin(millis());
  attachInterrupt(PIN_SWITCHES, rotorTurned, FALLING);
}

void measure(sensorlink::Report& report, float chipC) {
  if (!filesLoaded) loadFiles();
  lookAtBucket();
  lookAtVane();

  climate::Reading air = {0, 0};
  const bool airGood = airHealth.note(airSensor.read(air));
  if (airGood) {
    // The receiver takes the first value as the main one.
    report.values.add(sensorlink::kTemperature, air.temperature);
    report.values.add(sensorlink::kHumidity, air.humidity);
  }

  const int32_t perTip = setting(sensorlink::kRainUmPerTip);
  report.values.add(sensorlink::kRain24h, rain::tenths(rainLog.tipsInDay(), perTip));
  report.values.add(sensorlink::kRainRate, rain::tenths(rainLog.tipsInTenMinutes() * 6, perTip));  // for an hour
  tellingStart = rainLog.started();

  // No turn may come in between while these are read.
  noInterrupts();
  const uint32_t now = millis();
  windLog.update(now);
  const wind::Stretch mean = windLog.mean(now);
  sentGust = windLog.gust();
  const bool rotorStuck = windLog.stuck();
  // From here on a new gust is collected. If this report gets lost, reported() puts this one back.
  windLog.forgetGust();
  interrupts();
  gustNews.update(now);
  const int32_t perTurn = setting(sensorlink::kWindMmPerTurn);
  const int32_t meanKmh10 = mean.kmh10(perTurn), gustKmh10 = sentGust.kmh10(perTurn);
  report.values.add(sensorlink::kWindSpeed, meanKmh10);
  report.values.add(sensorlink::kWindGust, gustKmh10 > meanKmh10 ? gustKmh10 : meanKmh10);
  if (direction.clear() && mean.turns >= LEAST_TURNS) {
    report.values.add(sensorlink::kWindDirection, vane::compassDegrees(direction.heading(), VANE_COUNTS_BACKWARDS, setting(sensorlink::kOffset)));
  }
  direction.forget();

  const float pascals = pressureSensor.read();
  if (pressureHealth.note(pascals > 0)) {
    report.values.add(sensorlink::kAirPressure, pressure::atSeaLevel(pascals, airGood ? air.temperature / 10.0f : chipC, setting(sensorlink::kHeightM)));
  }
  report.values.add(sensorlink::kRain, rain::tenths(tipsBefore + rainLog.tips(), perTip));

  const bool vaneFault = compassHealth.faulty() || weakFields >= 30;
  LOG("Faults: rotor %d, bucket's circuit %d, vane %d, air %d, pressure %d\n", rotorStuck, bucketReader.faulty(), vaneFault, airHealth.faulty(), pressureHealth.faulty());
  report.values.add(sensorlink::kSensorFault, rotorStuck || bucketReader.faulty() || vaneFault || airHealth.faulty() || pressureHealth.faulty());

  static uint32_t savedAt = 0;
  if (report.batteryMv < BATTERY_SAVE_MV || millis() - savedAt >= SAVE_EVERY_MS) {
    savedAt = millis();
    saveCount();
    saveCircle();
  }
}

// Asked every second while the sensor sleeps. The first tip of a shower and a strong gust are told at
// once, not at the next report.
bool reportNow() {
  lookAtBucket();
  if (millis() - vaneAt >= (millis() < VANE_AT_FIRST_MS ? 1000 : VANE_EVERY_MS)) lookAtVane();
  noInterrupts();
  const wind::Stretch gust = windLog.gust();
  interrupts();
  return rainLog.started() || gustNews.isNews(gust.kmh10(setting(sensorlink::kWindMmPerTurn)), millis());
}

void reported(bool delivered) {
  if (delivered) {
    if (tellingStart) rainLog.forgetStart();
    gustNews.told(sentGust.kmh10(setting(sensorlink::kWindMmPerTurn)), millis());
  } else {
    noInterrupts();
    windLog.keepGust(sentGust);
    interrupts();
  }
  tellingStart = false;
  sentGust = wind::Stretch();
}

void beforeRestart() {
  if (!filesLoaded) return;
  saveCount();
  saveCircle();
}

void setup() { beginNode(); }
void loop() { runNode(); }
