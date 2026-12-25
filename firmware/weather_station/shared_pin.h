// One pin for two switches. The radio leaves only three pins free, two of them go to the I2C
// sensors, and the rotor and the rain bucket share the third. No Arduino code here, so that it can
// be tested on a computer.
//
//   3.3 V --- 100 k --- pin --- 470 pF --- GND
//                       pin --- 470 k --- rain switch --- GND
//                       pin --- 1 k --- (4.7 nF with 1 M across it) --- rotor switch --- GND
//
// Each closing of the rotor's switch pulls the pin down for about half a millisecond while the
// 4.7 nF charge, and that wakes the chip. After that the level tells how the bucket lies, also when
// the rotor has stopped with its switch closed:
//   rain switch open   100 %, or 91 % with the rotor's switch closed
//   rain switch closed  82 %, or 76 % with the rotor's switch closed
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace sharedpin {

enum class Bucket : uint8_t { kUnknown, kOpen, kClosed };

// level: thousandths of the supply voltage
inline Bucket bucketAt(int32_t level) {
  if (level < 720 || level > 1010) return Bucket::kUnknown;  // the rotor's dip, or a fault
  return level > 866 ? Bucket::kOpen : Bucket::kClosed;
}

// Believes the bucket only when two looks in a row agree, because a look can fall into the slope
// of a dip.
class BucketReader {
 public:
  // read() gives the level, wait() lets a few milliseconds pass.
  template <typename Read, typename Wait>
  Bucket look(Read read, Wait wait) {
    Bucket before = Bucket::kUnknown;
    for (int i = 0; i < 6; i++) {
      if (i > 0) wait();
      const Bucket now = bucketAt(read());
      if (now != Bucket::kUnknown && now == before) {
        lost_ = 0;
        return now;
      }
      before = now;
    }
    if (lost_ < UINT16_MAX) lost_++;
    return Bucket::kUnknown;
  }
  // Nothing sensible for a minute of looks: a short circuit, water in a plug or a missing part.
  bool faulty() const { return lost_ >= 60; }

 private:
  uint16_t lost_ = 0;
};

}  // namespace sharedpin
