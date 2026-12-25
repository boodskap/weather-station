// Counting rules of the rain gauge. It uses no Arduino code, so it can also be tested on a
// computer, and the weather station can use it too. There is no clock: "a day" is always the
// last 24 hours.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace rain {

// Turns the switch beside the tipping bucket into tips. A magnet on one end of the bucket keeps
// the switch closed while that end is down, and it is open while the other end is down. So every
// change is one tip. The contact chatters while it moves, and the bucket needs far longer than
// kSettleMs to fill again, so changes that follow a tip closely are not counted.
class BucketInput {
 public:
  static constexpr uint32_t kSettleMs = 250;

  void begin(bool closed) {
    side_ = closed;
    counted_ = false;
  }
  // Call at every change, and now and then in between. Returns true for one new tip.
  bool look(bool closed, uint32_t now) {
    if (closed == side_) return false;
    if (counted_ && now - tippedAt_ < kSettleMs) return false;
    side_ = closed;
    tippedAt_ = now;
    counted_ = true;
    return true;
  }
  // Has to be called at least once in some weeks, so that an old tip never looks like a new one.
  void update(uint32_t now) {
    if (counted_ && now - tippedAt_ >= kSettleMs) counted_ = false;
  }

 private:
  bool side_ = false, counted_ = false;
  uint32_t tippedAt_ = 0;
};

// Remembers the tips of the last kSteps * kStepMs, in steps.
template <size_t kSteps, uint32_t kStepMs>
class RecentTips {
 public:
  void begin(uint32_t now) {
    *this = RecentTips();
    stepStart_ = now;
  }
  void add(uint32_t now) {
    update(now);
    if (steps_[current_] < UINT16_MAX) steps_[current_]++;
  }
  // Moves on to the present. Has to be called at least once in some weeks.
  void update(uint32_t now) {
    while (now - stepStart_ >= kStepMs) {
      stepStart_ += kStepMs;
      current_ = (current_ + 1) % kSteps;
      steps_[current_] = 0;
    }
  }
  uint32_t count() const {
    uint32_t sum = 0;
    for (const uint16_t n : steps_) sum += n;
    return sum;
  }

 private:
  uint16_t steps_[kSteps] = {};
  size_t current_ = 0;
  uint32_t stepStart_ = 0;
};

class RainLog {
 public:
  static constexpr uint32_t kMinuteMs = 60000;
  // Rain that comes after this long without any is a new shower, and is told at once.
  static constexpr uint32_t kDryMs = 60 * kMinuteMs;

  void begin(uint32_t now) {
    day_.begin(now);
    tenMinutes_.begin(now);
    tips_ = 0;
    dry_ = true;
    started_ = false;
  }
  void tip(uint32_t now) {
    update(now);
    day_.add(now);
    tenMinutes_.add(now);
    tips_++;
    if (dry_) started_ = true;
    dry_ = false;
    lastTip_ = now;
  }
  void update(uint32_t now) {
    day_.update(now);
    tenMinutes_.update(now);
    if (!dry_ && now - lastTip_ >= kDryMs) dry_ = true;
  }

  uint32_t tips() const { return tips_; }  // since power-up
  uint32_t tipsInDay() const { return day_.count(); }
  uint32_t tipsInTenMinutes() const { return tenMinutes_.count(); }

  bool started() const { return started_; }  // a new shower that nobody was told about
  void forgetStart() { started_ = false; }

 private:
  RecentTips<144, 10 * kMinuteMs> day_;
  RecentTips<10, kMinuteMs> tenMinutes_;
  uint32_t tips_ = 0, lastTip_ = 0;
  bool dry_ = true, started_ = false;
};

// Tips to tenths of a millimetre of rain. microns is the rain that one tip stands for.
inline int32_t tenths(uint32_t tips, int32_t microns) {
  const int64_t v = (static_cast<int64_t>(tips) * microns + 50) / 100;
  return v > INT32_MAX ? INT32_MAX : static_cast<int32_t>(v);
}

}  // namespace rain
