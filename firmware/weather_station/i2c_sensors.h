// The three sensor boards on two wires: air (SHT3x or SHT4x), pressure (BMP280 or BME280) and the
// compass chip under the vane (QMC5883L, QMC5883P or HMC5883L, whatever the shop put on the board).
// Each finds out by itself which chip it has. The radio uses the XIAO's usual I2C pins, so this
// speaks I2C on two others, slowly and in plain code. The boards' own pull-up resistors are needed.
#pragma once
#include <Arduino.h>

#include <initializer_list>

#include "climate_logic.h"
#include "pressure_math.h"
#include "vane_math.h"

class TwoWires {
 public:
  TwoWires(uint8_t clock, uint8_t data) : clock_(clock), data_(data) {}

  // A chip that lost count in the middle of a byte may hold the data wire down. Nine beats of the
  // clock let it finish.
  void begin() {
    release(data_);
    release(clock_);
    for (int i = 0; i < 9; i++) {
      low(clock_);
      release(clock_);
    }
    start();
    stop();
  }
  bool send(uint8_t address, const uint8_t* bytes, size_t size) {
    start();
    bool good = write(address << 1);
    for (size_t i = 0; good && i < size; i++) good = write(bytes[i]);
    stop();
    return good;
  }
  bool receive(uint8_t address, uint8_t* bytes, size_t size) {
    start();
    const bool good = write(address << 1 | 1);
    for (size_t i = 0; good && i < size; i++) bytes[i] = readByte(i + 1 < size);
    stop();
    return good;
  }
  bool set(uint8_t address, uint8_t reg, uint8_t value) {
    const uint8_t both[2] = {reg, value};
    return send(address, both, 2);
  }
  bool get(uint8_t address, uint8_t reg, uint8_t* bytes, size_t size) { return send(address, &reg, 1) && receive(address, bytes, size); }

 private:
  void low(uint8_t pin) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
    delayMicroseconds(5);
  }
  void release(uint8_t pin) {
    pinMode(pin, INPUT);
    delayMicroseconds(5);
  }
  void start() {
    release(data_);
    release(clock_);
    low(data_);
    low(clock_);
  }
  void stop() {
    low(data_);
    release(clock_);
    release(data_);
  }
  bool readBit() {
    release(data_);
    release(clock_);
    const bool bit = digitalRead(data_) == HIGH;
    low(clock_);
    return bit;
  }
  void writeBit(bool bit) {
    if (bit) release(data_);
    else low(data_);
    release(clock_);
    low(clock_);
  }
  // Returns whether a chip acknowledged it.
  bool write(uint8_t byte) {
    for (int i = 7; i >= 0; i--) writeBit(byte >> i & 1);
    return !readBit();
  }
  uint8_t readByte(bool more) {
    uint8_t byte = 0;
    for (int i = 0; i < 8; i++) byte = byte << 1 | readBit();
    writeBit(!more);
    return byte;
  }

  uint8_t clock_, data_;
};

class AirSensor {
 public:
  explicit AirSensor(TwoWires& wires) : wires_(&wires) {}

  bool read(climate::Reading& out) {
    for (int attempt = 0; attempt < 3; attempt++) {
      if (attempt > 0) wires_->begin();
      // The SHT4x is tried first, because it would take the SHT3x's command for "heat yourself".
      // Once a kind has answered, the other one is not tried any more.
      for (const uint8_t address : {0x44, 0x45}) {
        if (chip_ != climate::Chip::kSht3x && readAs(climate::Chip::kSht4x, address, out)) return true;
        if (chip_ != climate::Chip::kSht4x && readAs(climate::Chip::kSht3x, address, out)) return true;
      }
    }
    return false;
  }

 private:
  bool readAs(climate::Chip chip, uint8_t address, climate::Reading& out) {
    const bool four = chip == climate::Chip::kSht4x;
    const uint8_t command[2] = {uint8_t(four ? 0xFD : 0x24), 0x00};  // highest precision
    if (!wires_->send(address, command, four ? 1 : 2)) return false;
    delay(four ? 10 : 17);
    uint8_t answer[6];
    if (!wires_->receive(address, answer, 6) || !climate::decode(chip, answer, out)) return false;
    chip_ = chip;
    return true;
  }

  TwoWires* wires_;
  climate::Chip chip_ = climate::Chip::kNone;
};

class PressureSensor {
 public:
  explicit PressureSensor(TwoWires& wires) : wires_(&wires) {}

  // Pascals, or 0 if there is no good answer
  float read() {
    for (const uint8_t address : {0x76, 0x77}) {
      uint8_t id = 0, raw[24];
      if (!wires_->get(address, 0xD0, &id, 1) || (id != 0x58 && id != 0x60)) continue;
      if (!wires_->get(address, 0x88, raw, sizeof(raw))) continue;
      const pressure::Calibration c = pressure::calibration(raw);
      // One measurement, temperature once and pressure four times over, and then asleep again
      if (!wires_->set(address, 0xF5, 0x00) || !wires_->set(address, 0xF4, 0x2D)) continue;
      delay(20);
      uint8_t status = 0, d[6];
      if (!wires_->get(address, 0xF3, &status, 1) || (status & 0x08) || !wires_->get(address, 0xF7, d, 6)) continue;
      const int32_t p = int32_t(d[0]) << 12 | int32_t(d[1]) << 4 | d[2] >> 4;
      const int32_t t = int32_t(d[3]) << 12 | int32_t(d[4]) << 4 | d[5] >> 4;
      const float result = pressure::pascals(c, t, p);
      if (result > 0) return result;
    }
    return 0;
  }

 private:
  TwoWires* wires_;
};

class Compass {
 public:
  explicit Compass(TwoWires& wires) : wires_(&wires) {}

  // One reading, in milligauss. Afterwards the chip sleeps again.
  bool read(vane::Field& out) {
    if (chip_ == kNone) find();
    const bool good = chip_ != kNone && readChip(out);
    if (!good) chip_ = kNone;  // look for it again next time
    return good;
  }
  const char* name() const { return chip_ == kQmcL ? "QMC5883L" : chip_ == kQmcP ? "QMC5883P" : chip_ == kHmc ? "HMC5883L" : "none"; }

 private:
  enum Chip : uint8_t { kNone, kQmcL, kQmcP, kHmc };
  static constexpr uint8_t kAddressL = 0x0D, kAddressP = 0x2C, kAddressH = 0x1E;

  void find() {
    uint8_t id[3];
    if (wires_->get(kAddressP, 0x00, id, 1) && id[0] == 0x80) chip_ = kQmcP;
    else if (wires_->get(kAddressH, 0x0A, id, 3) && id[0] == 'H' && id[1] == '4' && id[2] == '3') chip_ = kHmc;
    else if (wires_->get(kAddressL, 0x06, id, 1)) chip_ = kQmcL;
  }

  bool readChip(vane::Field& out) {
    uint8_t d[6], status = 0;
    if (chip_ == kQmcL) {
      // Set and reset period as the data sheet asks, 8 gauss, 200 times a second
      bool good = wires_->set(kAddressL, 0x0B, 0x01) && wires_->set(kAddressL, 0x09, 0x1D);
      delay(12);
      good = good && wires_->get(kAddressL, 0x06, &status, 1) && (status & 0x01) && !(status & 0x02) && wires_->get(kAddressL, 0x00, d, 6);
      wires_->set(kAddressL, 0x09, 0x00);
      if (good) out = field(d[1] << 8 | d[0], d[3] << 8 | d[2], 3000);
      return good;
    }
    if (chip_ == kQmcP) {
      bool good = wires_->set(kAddressP, 0x0B, 0x08) && wires_->set(kAddressP, 0x0A, 0x0D);
      delay(12);
      good = good && wires_->get(kAddressP, 0x09, &status, 1) && (status & 0x01) && !(status & 0x02) && wires_->get(kAddressP, 0x01, d, 6);
      wires_->set(kAddressP, 0x0A, 0x00);
      if (good) out = field(d[1] << 8 | d[0], d[3] << 8 | d[2], 3750);
      return good;
    }
    // HMC5883L: 8.1 gauss, one measurement. It sends x, z, y.
    if (!wires_->set(kAddressH, 0x01, 0xE0) || !wires_->set(kAddressH, 0x02, 0x01)) return false;
    delay(12);
    if (!wires_->get(kAddressH, 0x03, d, 6)) return false;
    const int16_t x = d[0] << 8 | d[1], y = d[4] << 8 | d[5];
    if (x == -4096 || y == -4096) return false;  // too strong a field
    out = field(x, y, 230);
    return true;
  }
  static vane::Field field(int x, int y, int32_t perGauss) {
    vane::Field f;
    f.x = int32_t(static_cast<int16_t>(x)) * 1000 / perGauss;
    f.y = int32_t(static_cast<int16_t>(y)) * 1000 / perGauss;
    return f;
  }

  TwoWires* wires_;
  Chip chip_ = kNone;
};
