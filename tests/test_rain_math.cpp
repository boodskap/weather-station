// Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include "../firmware/weather_station/rain_math.h"

using namespace rain;
static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)
constexpr uint32_t kMinute = 60000, kHour = 60 * kMinute;

static void testBucket() {
  BucketInput in;
  in.begin(false);
  CHECK(!in.look(false, 5));
  CHECK(in.look(true, 1000));  // tips and chatters
  CHECK(!in.look(false, 1003) && !in.look(true, 1005) && !in.look(false, 1009) && !in.look(true, 1012));
  CHECK(in.look(false, 3000));  // tips back: one more
  CHECK(!in.look(true, 3002) && !in.look(false, 3004));
  CHECK(in.look(true, 4000));
  // Switched on with the contact closed: that is no tip.
  in.begin(true);
  CHECK(!in.look(true, 10) && in.look(false, 20));
  // Across the wrap of millis()
  in.begin(false);
  CHECK(in.look(true, 0xFFFFFF00u));
  CHECK(!in.look(false, 0xFFFFFFF0u));
  CHECK(in.look(false, 200));
  // A tip that comes just as long after the last one as the counter needs to wrap
  in.begin(false);
  CHECK(in.look(true, 1000));
  in.update(2000);
  CHECK(in.look(false, 1100));
}

static void testDay() {
  for (const uint32_t start : {0u, 0xFFFFFFFFu - 20 * kHour}) {  // the second one wraps within the day
    RainLog log;
    log.begin(start);
    for (uint32_t i = 0; i < 100; i++) log.tip(start + i * 6000);  // 100 tips in 10 minutes
    CHECK(log.tipsInDay() == 100 && log.tips() == 100);
    CHECK(log.tipsInTenMinutes() == 100);
    log.update(start + 25 * kMinute);
    CHECK(log.tipsInTenMinutes() == 0 && log.tipsInDay() == 100);
    log.update(start + 23 * kHour);
    CHECK(log.tipsInDay() == 100);
    log.update(start + 25 * kHour);
    CHECK(log.tipsInDay() == 0 && log.tips() == 100);
  }
}

static void testRate() {
  // Steady rain of 30 mm in an hour is 150 tips of 0.2 mm, one each 24 seconds
  RainLog log;
  log.begin(0);
  uint32_t t = 0;
  for (; t < 2 * kHour; t += 24000) log.tip(t);
  const int32_t rate = tenths(log.tipsInTenMinutes() * 6, 200);
  CHECK(rate >= 264 && rate <= 312);  // the present minute is not over, so it can read a tenth low
  // Stops: nothing left ten minutes later
  log.update(t + 10 * kMinute);
  CHECK(log.tipsInTenMinutes() == 0);
}

static void testStart() {
  RainLog log;
  log.begin(0);
  CHECK(!log.started());
  log.tip(1000);
  CHECK(log.started());
  log.forgetStart();
  log.tip(20 * kMinute);
  log.tip(75 * kMinute);  // 55 minutes later is still the same shower
  CHECK(!log.started());
  log.tip(136 * kMinute);
  CHECK(log.started());
  // Weeks without rain, longer than millis() counts, but looked at now and then
  log.forgetStart();
  uint32_t now = 136 * kMinute;
  for (int hour = 0; hour < 60 * 24; hour++) log.update(now += kHour);
  log.tip(now);
  CHECK(log.started() && log.tipsInDay() == 1);
}

int main() {
  testBucket();
  testDay();
  testRate();
  testStart();
  CHECK(tenths(1, 200) == 2 && tenths(221, 200) == 442 && tenths(3, 187) == 6 && tenths(0, 200) == 0);
  CHECK(tenths(4000000000u, 2000) == INT32_MAX);
  std::printf(failures ? "%d checks failed\n" : "Rain arithmetic: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
