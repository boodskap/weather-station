// Works out where the wind comes from, from a magnet that turns with the vane above a compass chip.
// No Arduino code here, so that it can be tested on a computer.
//
// While the vane turns, the chip's two readings go round a circle. The centre of the circle is not
// zero: the earth, the steel pipe and the chip itself add a field that stays put. So the program
// first learns the circle, by itself, from the wind turning the vane, or from somebody who turns it
// round once by hand.
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>

namespace vane {

struct Field {
  int32_t x = 0, y = 0;  // milligauss, level with the ground
};

class Circle {
 public:
  static constexpr int kSides = 8;
  static constexpr float kLeastRadius = 800;  // milligauss; far more than the earth's 400
  static constexpr int kStrangeLimit = 120;

  // The outermost point seen on each of eight sides. This is all that has to be kept.
  struct Learned {
    int16_t x[kSides], y[kSides];
    uint8_t filled;  // one bit for each side
  };

  // Takes one steady reading. Returns whether its heading can be trusted.
  bool add(const Field& f) {
    if (ready_) {
      // The magnet was moved or the board changed: when a good part of the readings lies off
      // the circle, start again.
      const float off = fabsf(hypotf(f.x - x_, f.y - y_) - r_);
      if (off > 0.25f * r_) {
        strange_ += 4;
        if (strange_ >= kStrangeLimit) *this = Circle();
        return false;
      }
      if (strange_ > 0) strange_--;
    }
    bool grew = false;
    for (int i = 0; i < kSides; i++) {
      const float a = i * kStep;
      const float reach = f.x * cosf(a) + f.y * sinf(a);
      const bool known = learned_.filled >> i & 1;
      if (known && reach <= learned_.x[i] * cosf(a) + learned_.y[i] * sinf(a)) continue;
      learned_.x[i] = static_cast<int16_t>(f.x);
      learned_.y[i] = static_cast<int16_t>(f.y);
      learned_.filled |= 1 << i;
      grew = true;
    }
    if (grew) fit();
    return ready_;
  }

  bool ready() const { return ready_; }
  float x() const { return x_; }
  float y() const { return y_; }
  float radius() const { return r_; }

  // Degrees clockwise from the chip's x axis, 0 to 360, seen from above with the chip's face up
  float heading(const Field& f) const {
    const float d = -atan2f(f.y - y_, f.x - x_) * kDegrees;
    return d < 0 ? d + 360 : d;
  }

  const Learned& learned() const { return learned_; }
  void restore(const Learned& l) {
    *this = Circle();
    learned_ = l;
    fit();
  }

 private:
  static constexpr float kStep = 0.785398163f;  // an eighth of a turn
  static constexpr float kDegrees = 57.2957795f;

  // The circle that lies closest to the eight points. It counts only once the points lie all the
  // way round: a vane that has swung over half a circle can't tell where the centre is.
  void fit() {
    ready_ = false;
    if (learned_.filled != 0xFF) return;
    float mx = 0, my = 0;
    for (int i = 0; i < kSides; i++) {
      mx += learned_.x[i] / float(kSides);
      my += learned_.y[i] / float(kSides);
    }
    float xx = 0, xy = 0, yy = 0, xz = 0, yz = 0, zz = 0;
    for (int i = 0; i < kSides; i++) {
      const float u = (learned_.x[i] - mx) / 1000, v = (learned_.y[i] - my) / 1000, z = u * u + v * v;
      xx += u * u; xy += u * v; yy += v * v;
      xz += u * z; yz += v * z; zz += z;
    }
    const float d = 2 * (xx * yy - xy * xy);
    if (d < 1e-6f) return;
    const float cx = (xz * yy - yz * xy) / d, cy = (yz * xx - xz * xy) / d;
    x_ = cx * 1000 + mx;
    y_ = cy * 1000 + my;
    r_ = sqrtf(cx * cx + cy * cy + zz / kSides) * 1000;
    if (!(r_ >= kLeastRadius) || r_ > 30000) return;
    for (int i = 0; i < kSides; i++) {
      // Each side's outermost point has to lie on that side, seen from the centre.
      const float dx = learned_.x[i] - x_, dy = learned_.y[i] - y_;
      if ((dx * cosf(i * kStep) + dy * sinf(i * kStep)) < 0.85f * r_) return;
    }
    ready_ = true;
  }

  Learned learned_ = {};
  float x_ = 0, y_ = 0, r_ = 0;
  bool ready_ = false;
  int strange_ = 0;
};

// The mean direction. Degrees can't simply be added up: 350 and 10 make 0, not 180.
class MeanDirection {
 public:
  void add(float degrees) {
    east_ += sinf(degrees / 57.2957795f);
    north_ += cosf(degrees / 57.2957795f);
    count_++;
  }
  uint32_t count() const { return count_; }
  // Whether the directions agree enough for a mean to have a meaning.
  bool clear() const { return count_ > 0 && hypotf(east_, north_) >= 0.2f * count_; }
  float heading() const {
    const float d = atan2f(east_, north_) * 57.2957795f;
    return d < 0 ? d + 360 : d;
  }
  void forget() { *this = MeanDirection(); }

 private:
  float east_ = 0, north_ = 0;
  uint32_t count_ = 0;
};

// Whole degrees from 0 to 359, with the setting for north added
inline int32_t compassDegrees(float degrees, bool backwards, int32_t offset) {
  const int32_t d = lroundf(backwards ? 360 - degrees : degrees) + offset % 360;
  return (d % 360 + 360) % 360;
}

}  // namespace vane
