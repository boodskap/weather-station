// Checks shared_pin.h, vane_math.h and pressure_math.h. Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../firmware/weather_station/pressure_math.h"
#include "../firmware/weather_station/shared_pin.h"
#include "../firmware/weather_station/vane_math.h"

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)
static bool near(float a, float b, float by) { return fabsf(a - b) <= by; }

static void testPin() {
  using namespace sharedpin;
  // The four levels, with every resistor 2 % off in the worst direction
  for (float r = 98; r <= 102; r += 4) for (float rain = 460; rain <= 480; rain += 20) for (float bleed = 980; bleed <= 1020; bleed += 40) {
    const auto level = [&](bool rainClosed, bool rotorClosed) {
      const float down = (rainClosed ? 1 / rain : 0) + (rotorClosed ? 1 / (bleed + 1) : 0);
      return static_cast<int32_t>(1000 / (1 + r * down));
    };
    CHECK(bucketAt(level(false, false)) == Bucket::kOpen);
    CHECK(bucketAt(level(false, true)) == Bucket::kOpen);
    CHECK(bucketAt(level(true, false)) == Bucket::kClosed);
    CHECK(bucketAt(level(true, true)) == Bucket::kClosed);
  }
  CHECK(bucketAt(0) == Bucket::kUnknown && bucketAt(600) == Bucket::kUnknown);

  BucketReader reader;
  const int32_t dip[] = {200, 800, 950, 1000};  // on the way up a level looks like the other side once
  int i = 0;
  CHECK(reader.look([&] { return dip[i++]; }, [] {}) == Bucket::kOpen);
  for (int n = 0; n < 59; n++) CHECK(reader.look([] { return 0; }, [] {}) == Bucket::kUnknown);
  CHECK(!reader.faulty());
  reader.look([] { return 0; }, [] {});
  CHECK(reader.faulty());
  reader.look([] { return 1000; }, [] {});
  CHECK(!reader.faulty());
}

// The field at the chip when the vane points to this many degrees (clockwise)
static vane::Field at(float degrees, float cx, float cy, float r) {
  vane::Field f;
  f.x = lroundf(cx + r * cosf(-degrees / 57.29578f));
  f.y = lroundf(cy + r * sinf(-degrees / 57.29578f));
  return f;
}
static bool sameAngle(float a, float b, float by) { return fabsf(remainderf(a - b, 360)) <= by; }

static void testVane() {
  using namespace vane;
  // Learns the middle although it is far from zero, and only once the vane has gone all the way round
  Circle c;
  for (int d = 0; d <= 200; d += 5) c.add(at(d, 700, -400, 4500));
  CHECK(!c.ready());
  for (int d = 200; d < 360; d += 5) c.add(at(d, 700, -400, 4500));
  CHECK(c.ready() && near(c.x(), 700, 60) && near(c.y(), -400, 60) && near(c.radius(), 4500, 60));
  for (int d = 0; d < 360; d += 7) CHECK(sameAngle(c.heading(at(d, 700, -400, 4500)), d, 1.5f));
  // Any arc of 200 degrees is not enough, wherever it lies
  for (int from = 0; from < 360; from += 15) {
    Circle part;
    for (int d = 0; d <= 200; d += 5) part.add(at(from + d, 700, -400, 4500));
    CHECK(!part.ready());
  }
  // Coarse steps and noise: still within the 5 degrees that the vane can promise
  srand(1);
  Circle noisy;
  for (int i = 0; i < 400; i++) {
    Field f = at(rand() % 360, -600, 300, 4000);
    f.x += rand() % 101 - 50;
    f.y += rand() % 101 - 50;
    noisy.add(f);
  }
  CHECK(noisy.ready());
  for (int d = 0; d < 360; d += 7) CHECK(sameAngle(noisy.heading(at(d, -600, 300, 4000)), d, 3));
  // Saved and loaded
  Circle again;
  again.restore(noisy.learned());
  CHECK(again.ready() && again.x() == noisy.x());
  // One wild reading changes nothing, but a moved magnet is learned anew
  Field wild;
  wild.x = 20000;
  c.add(wild);
  CHECK(c.ready() && near(c.x(), 700, 60));
  for (int i = 0; i < 80; i++) c.add(at(i * 9, 3500, 2000, 1500));
  for (int i = 0; i < 80; i++) c.add(at(i * 9, 3500, 2000, 1500));
  CHECK(c.ready() && near(c.x(), 3500, 60) && near(c.radius(), 1500, 60));
  // No magnet: the earth's field alone never counts as a vane
  Circle earth;
  for (int d = 0; d < 720; d += 5) earth.add(at(d, 50, 50, 380));
  CHECK(!earth.ready());

  MeanDirection m;
  CHECK(!m.clear());
  m.add(350); m.add(10);
  CHECK(m.clear() && sameAngle(m.heading(), 0, 0.1f));
  m.add(90); m.add(270); m.add(180); m.add(180);
  CHECK(!m.clear());
  CHECK(compassDegrees(359.7f, false, 0) == 0);
  CHECK(compassDegrees(90, true, 0) == 270);
  CHECK(compassDegrees(10, false, -30) == 340);
  CHECK(compassDegrees(10, false, 725) == 15);
}

static void testPressure() {
  using namespace pressure;
  // The example in Bosch's data sheet of the BMP280
  Calibration c;
  c.t1 = 27504; c.t2 = 26435; c.t3 = -1000;
  c.p1 = 36477; c.p2 = -10685; c.p3 = 3024; c.p4 = 2855; c.p5 = 140; c.p6 = -7; c.p7 = 15500; c.p8 = -14600; c.p9 = 6000;
  CHECK(near(pascals(c, 519888, 415148), 100653, 1));
  uint8_t raw[24];
  const int v[12] = {27504, 26435, -1000, 36477, -10685, 3024, 2855, 140, -7, 15500, -14600, 6000};
  for (int i = 0; i < 12; i++) { raw[2 * i] = v[i] & 0xFF; raw[2 * i + 1] = v[i] >> 8 & 0xFF; }
  CHECK(near(pascals(calibration(raw), 519888, 415148), 100653, 1));
  CHECK(pascals(Calibration(), 0, 0) == 0);
  CHECK(atSeaLevel(100653, 25, 0) == 10065);
  // Standard atmosphere: 898.7 hPa at 1000 m and 8.5 degrees is 1013.25 at the sea
  CHECK(abs(atSeaLevel(89875, 8.5f, 1000) - 10132) <= 5);
}

int main() {
  testPin();
  testVane();
  testPressure();
  std::printf(failures ? "%d checks failed\n" : "Pin, vane and pressure: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
