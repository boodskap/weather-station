// Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include "../firmware/weather_station/wind_math.h"

using namespace wind;
static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)
constexpr uint32_t kMinute = 60000, kHour = 60 * kMinute;
constexpr int32_t kPerTurn = 1300;

static bool near(int32_t a, int32_t b, int32_t by) { return std::abs(a - b) <= by; }

// Turns the rotor evenly from a time for a while, at so many milliseconds a turn.
static uint32_t blow(WindLog& log, uint32_t from, uint32_t ms, uint32_t perTurnMs) {
  for (uint32_t t = 0; t < ms; t += perTurnMs) log.turn(from + t);
  return from + ms;
}

static void testSpeed() {
  CHECK(tenthsKmh(10, 1300, 1300) == 360);  // 10 m/s
  CHECK(tenthsKmh(0, 1000, 1300) == 0 && tenthsKmh(5, 0, 1300) == 0 && tenthsKmh(5, 100, 0) == 0);
  CHECK(tenthsKmh(4000000000u, 1, 20000) == INT32_MAX);
}

static void testSteady() {
  for (const uint32_t start : {0u, 0xFFFFFFFFu - 5 * kMinute}) {  // the second one wraps
    WindLog log;
    log.begin(start);
    const uint32_t now = blow(log, start, 25 * kMinute, 130);  // 1.3 m in 0.13 s is 36 km/h
    log.update(now);
    CHECK(near(log.mean(now).kmh10(kPerTurn), 360, 1));
    CHECK(near(log.gust().kmh10(kPerTurn), 360, 1));
    CHECK(log.mean(now).ms == 10 * kMinute);
  }
}

static void testSinceStart() {
  WindLog log;
  log.begin(1000);
  CHECK(log.mean(1000).kmh10(kPerTurn) == 0);
  const uint32_t now = blow(log, 1000, 30000, 130);
  CHECK(near(log.mean(now).kmh10(kPerTurn), 360, 3));  // over the 30 seconds that there are
}

static void testCalmComesDown() {
  WindLog log;
  log.begin(0);
  uint32_t now = blow(log, 0, 20 * kMinute, 130);
  now += 5 * kMinute;
  log.update(now);
  const int32_t half = log.mean(now).kmh10(kPerTurn);
  CHECK(half > 160 && half < 200);
  now += 7 * kMinute;
  log.update(now);
  CHECK(log.mean(now).kmh10(kPerTurn) == 0);
}

static void testGust() {
  WindLog log;
  log.begin(0);
  uint32_t now = blow(log, 0, 2 * kMinute, 260);  // 18 km/h
  now = blow(log, now, 5000, 65);                 // 72 km/h for 5 seconds
  now = blow(log, now, 2 * kMinute, 260);
  CHECK(near(log.gust().kmh10(kPerTurn), 720, 8));
  log.forgetGust();
  now = blow(log, now, kMinute, 260);
  CHECK(near(log.gust().kmh10(kPerTurn), 180, 10));
  // One second of it is averaged over three
  log.forgetGust();
  now = blow(log, now, 1000, 65);
  now = blow(log, now, kMinute, 260);
  CHECK(near(log.gust().kmh10(kPerTurn), 360, 20));
}

static void testAfterCalm() {
  // The first turns after a calm give no wild figure.
  WindLog log;
  log.begin(0);
  log.turn(90000);
  log.turn(90020);
  CHECK(log.gust().turns == 0);
  log.begin(0);
  log.turn(1000);
  log.turn(41000);
  log.turn(41020);  // 2 turns in 40 seconds, not 1 in 20 ms
  CHECK(log.gust().kmh10(kPerTurn) <= 3);
}

static void testVeryFast() {
  // 100 turns a second: the memory holds less than 3 seconds, and the figure is still right.
  WindLog log;
  log.begin(0);
  blow(log, 0, 10000, 10);
  CHECK(near(log.gust().kmh10(kPerTurn), 4680, 10));
}

static void testChatter() {
  WindLog log;
  log.begin(0);
  for (uint32_t t = 100; t < 60100; t += 100) {
    CHECK(log.turn(t));
    CHECK(!log.turn(t) && !log.turn(t + 1) && !log.turn(t + 3));
  }
  CHECK(log.turns() == 600);
}

// Compares with the plain way to do it, on random winds.
static void testAgainstPlain() {
  std::srand(7);
  for (int round = 0; round < 200; round++) {
    const uint32_t start = round % 2 ? 0xFFFFFFFFu - 20000 : 5;
    WindLog log;
    log.begin(start);
    uint32_t times[400];
    uint32_t now = start;
    Stretch best;
    for (int n = 0; n < 400; n++) {
      now += 20 + std::rand() % (1 + (std::rand() % 4 == 0 ? 3000 : 200));
      times[n] = now;
      log.turn(now);
      for (int from = n - 1; from >= 0; from--) {
        if (now - times[from] < WindLog::kGustMs) continue;
        Stretch s;
        s.turns = n - from;
        s.ms = now - times[from];
        if (s.fasterThan(best)) best = s;
        break;
      }
    }
    CHECK(best.turns == log.gust().turns && best.ms == log.gust().ms);
  }
}

static void testLostReport() {
  WindLog log;
  log.begin(0);
  Stretch strong, weak;
  strong.turns = 40, strong.ms = 3000;
  weak.turns = 10, weak.ms = 3000;
  log.keepGust(strong);
  log.keepGust(weak);
  CHECK(log.gust().turns == 40);
}

static void testStuck() {
  WindLog log;
  log.begin(0);
  uint32_t now = 0;
  for (int hour = 0; hour < 71; hour++) log.update(now += kHour);
  CHECK(!log.stuck());
  log.update(now += kHour);
  CHECK(log.stuck());
  // For longer than millis() counts
  for (int hour = 0; hour < 24 * 60; hour++) log.update(now += kHour);
  CHECK(log.stuck());
  CHECK(log.turn(now += 10));
  CHECK(!log.stuck() && log.gust().turns == 0);
}

static void testSuddenStop() {
  for (const uint32_t offset : {0u, 20000u, 59999u}) {  // wherever in a minute it stops
    WindLog log;
    log.begin(0);
    uint32_t now = blow(log, 0, 10 * kMinute + offset, 130);  // 36 km/h, and then nothing
    log.update(now += 28 * kMinute);
    CHECK(!log.stuck());
    log.update(now += 4 * kMinute);
    CHECK(log.stuck());
    log.turn(now);  // it turns after all
    CHECK(!log.stuck());
    log.update(now += 2 * kHour);
    CHECK(!log.stuck());
  }
  // The same wind dying down over minutes is no fault, and neither is a light wind that stops.
  WindLog log;
  log.begin(0);
  uint32_t now = blow(log, 0, 10 * kMinute, 130);
  now = blow(log, now, 3 * kMinute, 500);
  log.update(now += 5 * kHour);
  CHECK(!log.stuck());
  log.begin(0);
  now = blow(log, 0, 10 * kMinute, 300);
  log.update(now += 5 * kHour);
  CHECK(!log.stuck());
}

static void testNews() {
  GustNews news;
  CHECK(!news.isNews(499, 0) && news.isNews(500, 0));
  news.told(500, 1000);
  CHECK(!news.isNews(550, 2000) && news.isNews(600, 2000));
  news.told(600, 2000);
  news.told(520, 3000);  // a weaker one later doesn't lower the bar
  CHECK(!news.isNews(650, 4000) && news.isNews(720, 4000));
  CHECK(news.isNews(510, 2000 + kHour));
  news.update(2000 + kHour);
  CHECK(news.isNews(510, 1500));  // also after a wrap
}

int main() {
  testSpeed();
  testSteady();
  testSinceStart();
  testCalmComesDown();
  testGust();
  testAfterCalm();
  testVeryFast();
  testChatter();
  testAgainstPlain();
  testLostReport();
  testStuck();
  testSuddenStop();
  testNews();
  if (failures) return std::printf("%d checks failed\n", failures), EXIT_FAILURE;
  std::puts("All wind checks passed");
}
