// What the air monitor works out: numbers from the chip, means, what is left out while the sensor
// warms up, faults, and when to say "open a window". It uses no Arduino code, so it can also be
// tested on a computer.
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>

namespace air {

constexpr int32_t kUnknown = INT32_MIN;

// The checksum that Sensirion's chips put after every two bytes.
inline uint8_t crc8(const uint8_t* data, size_t size) {
  uint8_t crc = 0xFF;
  while (size--) {
    crc ^= *data++;
    for (int i = 0; i < 8; i++) crc = crc & 0x80 ? (crc << 1) ^ 0x31 : crc << 1;
  }
  return crc;
}

struct Sample {
  int32_t pm25 = kUnknown, pm10 = kUnknown;                // tenths of a microgram per cubic metre
  int32_t co2 = kUnknown;                                  // ppm
  int32_t temperature = kUnknown, humidity = kUnknown;     // tenths of a degree, tenths of a percent
  int32_t voc = kUnknown, nox = kUnknown;                  // Sensirion's index, 1 to 500
};

constexpr size_t kAnswerSize = 27;

inline int32_t divided(int32_t value, int32_t by) { return (value < 0 ? value - by / 2 : value + by / 2) / by; }

// Turns the 27 bytes of a SEN66's answer into a sample. Returns false if the answer is damaged. The
// chip marks a value that it doesn't know yet, and that one stays kUnknown.
inline bool decode(const uint8_t d[kAnswerSize], Sample& out) {
  int32_t word[9];
  for (int i = 0; i < 9; i++) {
    const uint8_t* p = d + 3 * i;
    if (crc8(p, 2) != p[2]) return false;
    word[i] = p[0] << 8 | p[1];
  }
  const auto positive = [&](int i) { return word[i] == 0xFFFF ? kUnknown : word[i]; };
  const auto withSign = [&](int i, int32_t by) {
    return word[i] == 0x7FFF ? kUnknown : divided(word[i] > 0x7FFF ? word[i] - 0x10000 : word[i], by);
  };
  // In this order: PM1, PM2.5, PM4, PM10, humidity, temperature, VOC, NOx, CO2
  out.pm25 = positive(1);
  out.pm10 = positive(3);
  out.humidity = withSign(4, 10);
  out.temperature = withSign(5, 20);
  out.voc = withSign(6, 10);
  out.nox = withSign(7, 10);
  out.co2 = positive(8);
  if (out.co2 == 0) out.co2 = kUnknown;  // there is no air without any
  return true;
}

// The same air at another temperature has another relative humidity. After a correction of the
// temperature by offset tenths of a degree, this corrects the humidity to match.
inline void correct(Sample& s, int32_t offset) {
  if (s.temperature == kUnknown || offset == 0) return;
  if (offset > 200) offset = 200;
  if (offset < -200) offset = -200;
  const float before = s.temperature / 10.0f, after = (s.temperature + offset) / 10.0f;
  s.temperature += offset;
  if (s.humidity == kUnknown) return;
  // Magnus formula for the most water that air can hold
  const float change = 17.62f * before / (243.12f + before) - 17.62f * after / (243.12f + after);
  const int32_t humidity = static_cast<int32_t>(lroundf(s.humidity * expf(change)));
  s.humidity = humidity > 1000 ? 1000 : humidity;
}

class Mean {
 public:
  void add(int32_t value) {
    if (value == kUnknown) return;
    sum_ += value;
    count_++;
  }
  int32_t value() const { return count_ ? static_cast<int32_t>((sum_ + count_ / 2) / count_) : kUnknown; }
  uint32_t count() const { return count_; }
  void clear() { sum_ = count_ = 0; }

 private:
  int64_t sum_ = 0;
  uint32_t count_ = 0;
};

// Yes above the limit, and no again only when the air is clearly better, so that it does not
// flutter around the limit.
class StuffyRoom {
 public:
  void read(int32_t co2, int32_t limit) {
    int32_t margin = (limit - 400) / 2;  // a low limit needs a smaller margin, or it never ends
    if (margin > 200) margin = 200;
    if (margin < 0) margin = 0;
    if (co2 > limit) stuffy_ = true;
    else if (co2 < limit - margin) stuffy_ = false;
  }
  bool stuffy() const { return stuffy_; }

 private:
  bool stuffy_ = false;
};

// Bits of the chip's status, from its datasheet
constexpr uint32_t kFanSpeed = 1UL << 21, kParticles = 1UL << 11, kCo2Part = 1UL << 9, kGasPart = 1UL << 7, kClimatePart = 1UL << 6, kFan = 1UL << 4;
constexpr uint32_t kAnyFault = kFanSpeed | kParticles | kCo2Part | kGasPart | kClimatePart | kFan;

// Keeps what the report says. The caller gives it a sample every few seconds and the chip's status
// once a minute.
class Air {
 public:
  static constexpr uint32_t SETTLE_MS = 60000;            // the fan and the CO2 part need half a minute
  static constexpr uint32_t VOC_LEARNS_MS = 3600000;      // from the datasheet: less than an hour
  static constexpr uint32_t NOX_LEARNS_MS = 6 * 3600000;  // and less than six
  static constexpr uint32_t SILENT_MS = 60000;            // no good answer for this long is a fault
  static constexpr uint32_t MINUTE_MS = 60000;

  // The sensor began to measure, or is about to
  void started(uint32_t now) {
    startedAgain(now);
    goodAt_ = now;
    running_ = true;
    silent_ = false;
  }
  // It was started again because it did not answer. That stays a fault until it does
  void startedAgain(uint32_t now) {
    forget();
    startedAt_ = now;
    settled_ = vocLearned_ = noxLearned_ = false;
  }
  // It was stopped on purpose, to spare the battery. That is no fault
  void stopped() {
    forget();
    running_ = silent_ = false;
    badMinutes_ = 0;
    status_ = 0;
  }

  void take(const Sample& sample, uint32_t now, int32_t co2Limit) {
    goodAt_ = now;
    silent_ = false;
    const uint32_t age = now - startedAt_;
    if (age >= VOC_LEARNS_MS) vocLearned_ = true;  // kept, because the age starts again after seven weeks
    if (age >= NOX_LEARNS_MS) noxLearned_ = true;
    if (!settled_) {
      if (age < SETTLE_MS) return;
      settled_ = true;
      minuteAt_ = now;
    }
    latest_ = sample;
    if (!(status_ & (kParticles | kFan | kFanSpeed))) {
      if (dustTold_) {
        pm25_.clear();
        pm10_.clear();
        dustTold_ = false;
      }
      pm25_.add(sample.pm25);
      pm10_.add(sample.pm10);
    }
    if (status_ & (kCo2Part | kFan)) return;
    minute_.add(sample.co2);
    // CO2 goes by the mean of a minute, so that somebody who breathes on the sensor gives no warning
    if (now - minuteAt_ < MINUTE_MS) return;
    minuteAt_ = now;
    co2_ = minute_.value();
    minute_.clear();
    if (co2_ != kUnknown) room_.read(co2_, co2Limit);
  }

  // The chip's error bits stay set until they are read. So a set bit means "since the last look".
  void takeStatus(uint32_t status) {
    status_ = status & kAnyFault;
    if (status_ == 0) badMinutes_ = 0;
    else if (badMinutes_ < UINT16_MAX) badMinutes_++;
    if (status_ & (kParticles | kFan | kFanSpeed)) {
      pm25_.clear();
      pm10_.clear();
    }
    if (status_ & (kCo2Part | kFan)) {
      minute_.clear();
      co2_ = kUnknown;
    }
  }

  void look(uint32_t now) {
    if (!running_ || silent_ || now - goodAt_ < SILENT_MS) return;
    silent_ = true;
    forget();  // old numbers must not be sent as new ones
  }

  // Two bad minutes in a row, so that one bad moment is no fault
  bool fault() const { return silent_ || badMinutes_ >= 2; }
  uint16_t badMinutes() const { return badMinutes_; }
  bool settled() const { return settled_ && !silent_ && running_; }
  bool co2Known() const { return co2_ != kUnknown; }
  bool stuffy() const { return room_.stuffy(); }
  void changeLimit(int32_t limit) {
    if (co2Known()) room_.read(co2_, limit);
  }

  // What to report. The dust is the mean since the last report, the CO2 of the last whole minute.
  Sample take() {
    Sample s;
    if (!settled()) return s;
    s.pm25 = pm25_.value();
    s.pm10 = pm10_.value();
    // After a report that came early, a mean of a few seconds would say little: go on with it
    if (pm25_.count() >= 12) dustTold_ = true;
    s.co2 = co2_;
    if (!(status_ & kClimatePart)) {
      s.temperature = latest_.temperature;
      s.humidity = latest_.humidity;
    }
    if (!(status_ & kGasPart)) {
      if (vocLearned_) s.voc = latest_.voc;
      if (noxLearned_) s.nox = latest_.nox;
    }
    return s;
  }

 private:
  void forget() {
    latest_ = Sample();
    pm25_.clear();
    pm10_.clear();
    minute_.clear();
    co2_ = kUnknown;
    dustTold_ = false;
  }

  Sample latest_;
  Mean pm25_, pm10_, minute_;
  StuffyRoom room_;
  int32_t co2_ = kUnknown;
  uint32_t startedAt_ = 0, goodAt_ = 0, minuteAt_ = 0, status_ = 0;
  uint16_t badMinutes_ = 0;
  bool running_ = false, silent_ = false, settled_ = false, vocLearned_ = false, noxLearned_ = false;
  bool dustTold_ = false;  // the next sample begins a new mean
};

}  // namespace air
