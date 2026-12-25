// Numbers from the air sensor chip, the same as in the balcony sensor. "Worth telling" says whether the air has changed so much
// that it should be told at once. It uses no Arduino code, so it can also be tested on a computer.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace climate {

// The checksum that Sensirion's chips put after every two bytes.
inline uint8_t crc8(const uint8_t* data, size_t size) {
  uint8_t crc = 0xFF;
  while (size--) {
    crc ^= *data++;
    for (int i = 0; i < 8; i++) crc = crc & 0x80 ? (crc << 1) ^ 0x31 : crc << 1;
  }
  return crc;
}

struct Reading {
  int16_t temperature;  // tenths of a degree
  int16_t humidity;     // tenths of a percent
};

enum class Chip : uint8_t { kNone, kSht3x, kSht4x };

// Rounds a / b, for b > 0.
inline int32_t divide(int32_t a, int32_t b) { return (a + (a < 0 ? -b : b) / 2) / b; }

// Turns the six bytes of an answer into a reading. Both families send temperature and humidity in
// the same way, but count humidity differently. Returns false if the answer is damaged.
inline bool decode(Chip chip, const uint8_t d[6], Reading& out) {
  if (chip == Chip::kNone || crc8(d, 2) != d[2] || crc8(d + 3, 2) != d[5]) return false;
  const int32_t t = d[0] << 8 | d[1], h = d[3] << 8 | d[4];
  out.temperature = static_cast<int16_t>(divide(t * 1750, 65535) - 450);
  int32_t humidity = chip == Chip::kSht4x ? divide(h * 1250, 65535) - 60 : divide(h * 1000, 65535);
  if (humidity < 0) humidity = 0;
  if (humidity > 1000) humidity = 1000;
  out.humidity = static_cast<int16_t>(humidity);
  return true;
}

// Whether the air has changed enough since the last report that arrived to tell it early. Heat, rain
// and frost come quickly outdoors, and the receiver can only warn about what it has been told.
constexpr int16_t kTellTemperature = 15;  // tenths of a degree
constexpr int16_t kTellHumidity = 100;    // tenths of a percent

inline bool worthTelling(const Reading& now, const Reading& told) {
  const int t = now.temperature - told.temperature, h = now.humidity - told.humidity;
  return t >= kTellTemperature || t <= -kTellTemperature || h >= kTellHumidity || h <= -kTellHumidity;
}

}  // namespace climate
