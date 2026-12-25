// Counting rules of the wind meter. It uses no Arduino code, so it can also be tested on a
// computer, and the weather station can use it too. Times are in milliseconds and may wrap.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace wind {

// Speed in tenths of a km/h, for this many turns in this time. One millimetre in a millisecond
// is 1 m/s, which is 3.6 km/h.
inline int32_t tenthsKmh(uint32_t turns, uint32_t ms, int32_t mmPerTurn) {
  if (ms == 0 || mmPerTurn <= 0) return 0;
  const uint64_t top = static_cast<uint64_t>(turns) * static_cast<uint32_t>(mmPerTurn) * 36;
  const uint64_t tenths = (top + ms / 2) / ms;
  return tenths > INT32_MAX ? INT32_MAX : static_cast<int32_t>(tenths);
}

// Turns within a time, as the fastest gust is remembered: the setting for one turn can then
// change without spoiling it.
struct Stretch {
  uint32_t turns = 0, ms = 0;
  bool fasterThan(const Stretch& other) const {
    if (ms == 0) return false;
    if (other.ms == 0) return turns > 0;
    return static_cast<uint64_t>(turns) * other.ms > static_cast<uint64_t>(other.turns) * ms;
  }
  int32_t kmh10(int32_t mmPerTurn) const { return tenthsKmh(turns, ms, mmPerTurn); }
};

// Counts the turns of the rotor, and works out the mean wind of the last ten minutes and the
// strongest gust. A gust is the mean over 3 seconds, as weather services take it.
//
// Call turn() at each closing of the switch, and update() before reading and at least once in
// some weeks. Neither may interrupt the other.
class WindLog {
 public:
  static constexpr uint32_t kGustMs = 3000;
  static constexpr uint32_t kMinuteMs = 60000;
  static constexpr size_t kMinutes = 10;
  // The switch chatters for less than this. A real turn takes longer: at this pace the wind
  // would be far beyond what the rotor stands.
  static constexpr uint32_t kSettleMs = 8;
  // Outdoors on a pole, three days without one turn mean a stuck or lost rotor, a lost magnet
  // or a broken wire, rather than calm.
  static constexpr uint32_t kStuckMinutes = 3 * 24 * 60;
  // Wind dies down over some minutes. A rotor that turned fast, stands two minutes later and
  // stays so for half an hour has more likely come off or jammed.
  static constexpr uint32_t kFastTurns = 300;  // in one minute: about 23 km/h
  static constexpr uint32_t kStopMinutes = 30;

  void begin(uint32_t now) {
    *this = WindLog();
    minuteStart_ = now;
  }

  // Returns true if it counts as a new turn.
  bool turn(uint32_t now) {
    if (known_ > 0 && now - times_[newest_] < kSettleMs) return false;
    update(now);
    minutes_[minute_]++;
    turns_++;
    minutesStill_ = 0;
    suddenStop_ = false;
    newest_ = (newest_ + 1) % kTimes;
    times_[newest_] = now;
    if (known_ < kTimes) known_++;

    // Looks back to the first turn that is at least 3 seconds old, or as far as turns are known.
    while (back_ + 1 < known_ && now - times_[at(back_)] < kGustMs) back_++;
    while (back_ > 1 && now - times_[at(back_ - 1)] >= kGustMs) back_--;
    if (back_ >= known_) back_ = known_ - 1;
    Stretch s;
    s.turns = back_;
    s.ms = now - times_[at(back_)];
    // A few turns after a calm are no gust before 3 seconds have passed. In a wind so strong
    // that the memory holds less than 3 seconds, take what it holds.
    if (s.ms < kGustMs && known_ < kTimes) return true;
    if (s.fasterThan(gust_)) gust_ = s;
    return true;
  }

  // Moves on to the present.
  void update(uint32_t now) {
    while (now - minuteStart_ >= kMinuteMs) {
      minuteStart_ += kMinuteMs;
      // The minute that ends now is the first without a turn, and the one before the last was fast.
      if (minutesStill_ == 1 && minutes_[minute_] == 0 && minutes_[(minute_ + kMinutes - 1) % (kMinutes + 1)] >= kFastTurns) suddenStop_ = true;
      minute_ = (minute_ + 1) % (kMinutes + 1);
      minutes_[minute_] = 0;
      if (full_ < kMinutes) full_++;
      if (minutesStill_ < UINT32_MAX) minutesStill_++;
      // Old times must not look new again when millis() wraps.
      if (minutesStill_ >= 2) known_ = back_ = 0;
    }
  }

  // The last ten whole minutes and the present one, or what there is since power-up.
  Stretch mean(uint32_t now) const {
    Stretch s;
    for (const uint32_t n : minutes_) s.turns += n;
    s.ms = full_ * kMinuteMs + (now - minuteStart_);
    return s;
  }
  // The strongest since forgetGust()
  Stretch gust() const { return gust_; }
  void forgetGust() { gust_ = Stretch(); }
  // Puts back one whose report got lost, unless a stronger one has come since
  void keepGust(const Stretch& s) {
    if (s.fasterThan(gust_)) gust_ = s;
  }

  uint32_t turns() const { return turns_; }  // since power-up
  bool stuck() const { return minutesStill_ >= kStuckMinutes || (suddenStop_ && minutesStill_ >= kStopMinutes); }

 private:
  // Enough for 3 seconds at 85 turns a second
  static constexpr size_t kTimes = 256;
  size_t at(size_t back) const { return (newest_ + kTimes - back) % kTimes; }

  uint32_t times_[kTimes] = {};
  size_t newest_ = 0, known_ = 0;
  size_t back_ = 0;  // how many turns back the gust's stretch begins
  uint32_t minutes_[kMinutes + 1] = {};
  size_t minute_ = 0;
  uint32_t full_ = 0;  // whole minutes in the list
  uint32_t minuteStart_ = 0, minutesStill_ = 0, turns_ = 0;
  bool suddenStop_ = false;
  Stretch gust_;
};

// Decides whether a gust is worth telling at once, and not at the next report.
class GustNews {
 public:
  static constexpr int32_t kStrongKmh10 = 500;  // 50 km/h
  static constexpr uint32_t kForgetMs = 3600000;

  // Strong, and a fifth stronger than what was told within the last hour
  bool isNews(int32_t kmh10, uint32_t now) const {
    if (kmh10 < kStrongKmh10) return false;
    if (told_ == 0 || now - toldAt_ >= kForgetMs) return true;
    return kmh10 * 5LL >= told_ * 6LL;
  }
  void told(int32_t kmh10, uint32_t now) {
    if (kmh10 < kStrongKmh10 || (told_ > kmh10 && now - toldAt_ < kForgetMs)) return;
    told_ = kmh10;
    toldAt_ = now;
  }
  // Has to be called at least once in some weeks.
  void update(uint32_t now) {
    if (told_ != 0 && now - toldAt_ >= kForgetMs) told_ = 0;
  }

 private:
  int32_t told_ = 0;
  uint32_t toldAt_ = 0;
};

}  // namespace wind
