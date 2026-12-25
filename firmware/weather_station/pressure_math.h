// Turns the raw numbers of a BMP280 or BME280 into air pressure. The formulas and the example that
// the test uses are from Bosch's data sheet. No Arduino code here, so that it can be tested on a computer.
#pragma once
#include <math.h>
#include <stdint.h>

namespace pressure {

struct Calibration {
  uint16_t t1, p1;
  int16_t t2, t3, p2, p3, p4, p5, p6, p7, p8, p9;
};

inline Calibration calibration(const uint8_t raw[24]) {
  uint16_t v[12];
  for (int i = 0; i < 12; i++) v[i] = static_cast<uint16_t>(raw[2 * i] | raw[2 * i + 1] << 8);
  Calibration c;
  c.t1 = v[0]; c.t2 = v[1]; c.t3 = v[2];
  c.p1 = v[3]; c.p2 = v[4]; c.p3 = v[5]; c.p4 = v[6]; c.p5 = v[7]; c.p6 = v[8]; c.p7 = v[9]; c.p8 = v[10]; c.p9 = v[11];
  return c;
}

// Pascals, or 0 if the numbers make no sense
inline float pascals(const Calibration& c, int32_t rawTemperature, int32_t rawPressure) {
  const double a = (rawTemperature / 16384.0 - c.t1 / 1024.0) * c.t2;
  const double b = rawTemperature / 131072.0 - c.t1 / 8192.0;
  const double fine = a + b * b * c.t3;
  double v1 = fine / 2 - 64000;
  double v2 = v1 * v1 * c.p6 / 32768 + v1 * c.p5 * 2;
  v2 = v2 / 4 + c.p4 * 65536.0;
  v1 = (c.p3 * v1 * v1 / 524288 + c.p2 * v1) / 524288;
  v1 = (1 + v1 / 32768) * c.p1;
  if (v1 <= 0) return 0;
  double p = (1048576.0 - rawPressure - v2 / 4096) * 6250 / v1;
  p += (c.p9 * p * p / 2147483648.0 + p * c.p8 / 32768 + c.p7) / 16;
  return p > 30000 && p < 110000 ? static_cast<float>(p) : 0;
}

// Tenths of a hectopascal, as if measured at the sea, which is how weather services give it
inline int32_t atSeaLevel(float pascals, float celsius, int32_t heightM) {
  if (heightM > 0) {
    const float lapse = 0.0065f * heightM;
    pascals *= powf(1 - lapse / (celsius + 273.15f + lapse), -5.257f);
  }
  return lroundf(pascals / 10);
}

}  // namespace pressure
