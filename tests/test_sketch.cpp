// Runs the sketch itself against a pretend SEN66 on the I2C wires. Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "air_monitor.ino"

static int failures_ = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures_++; } } while (0)

uint32_t fakeMs = 0;
uint16_t fakeBatteryMv = 4000;
FakePower fakePower = {1};
static int32_t limit = 1000, height = 920, offset = 0;
int32_t setting(uint8_t code) {
  return code == sensorlink::kCo2HighPpm ? limit : code == sensorlink::kHeightM ? height : code == sensorlink::kOffset ? offset : 300;
}

// ---------- The pretend chip ----------

// It follows the datasheet: what it obeys only while it rests, how long each command keeps it busy,
// and that it does not answer in that time.
struct FakeChip {
  bool fitted = true, damaged = false;
  int pm = 123, co2 = 600;
  uint32_t errors = 0;        // sticky, and set again at once while the part is broken

  bool measuring = false;
  int altitude = 0, starts = 0, resets = 0, reads = 0;
  uint32_t since = 0;

  void powerCycle() {
    measuring = false;
    altitude = 0;
    busyUntil = fakeMs + 100;
    state = kIdle;
    pullData = acknowledging = false;
    reply.clear();
  }

  bool hostClock = true, hostData = true, pullData = false;
  bool data() const { return hostData && !pullData; }
  void wires(bool clock, bool dataWire) {
    const bool oldClock = hostClock, oldData = hostData;
    hostClock = clock;
    hostData = dataWire;
    if (!fitted) {
      pullData = false;
      state = kIdle;
      return;
    }
    if (oldClock && clock && oldData && !dataWire) {  // start
      state = kAddress;
      bits = 0;
      acknowledging = pullData = false;
      return;
    }
    if (oldClock && clock && !oldData && dataWire) {  // stop
      if (state == kWrite) obey();
      state = kIdle;
      return;
    }
    if (!oldClock && clock) rise();
    if (oldClock && !clock) fall();
  }

 private:
  enum { kIdle, kAddress, kWrite, kRead } state = kIdle;
  int bits = 0;
  size_t sent = 0;
  uint8_t shift = 0;
  std::vector<uint8_t> in, reply;
  bool acknowledging = false;
  uint32_t busyUntil = 0;

  void word(int w) {
    const uint8_t b[2] = {uint8_t(w >> 8), uint8_t(w)};
    reply.push_back(b[0]);
    reply.push_back(b[1]);
    reply.push_back(air::crc8(b, 2) ^ (damaged ? 1 : 0));
  }
  bool known(uint16_t c) const {
    switch (c) {
      case 0x0021: case 0x6736: return !measuring;
      case 0x0104: case 0x0202: case 0x0300: case 0xD210: case 0xD304: return true;
    }
    return false;
  }
  void obey() {
    if (in.size() < 2) return;
    const uint16_t c = in[0] << 8 | in[1];
    if (!known(c)) return;
    reply.clear();
    const uint32_t age = fakeMs - since;
    uint32_t busy = 20;
    if (c == 0x6736) {
      CHECK(in.size() == 5 && air::crc8(&in[2], 2) == in[4]);
      altitude = in[2] << 8 | in[3];
    } else if (c == 0x0021) {
      measuring = true;
      since = fakeMs;
      starts++;
      busy = 50;
    } else if (c == 0x0104) {
      measuring = false;
      busy = 1400;
    } else if (c == 0xD304) {
      resets++;
      measuring = false;
      altitude = 0;
      busy = 1200;
    } else if (c == 0x0202) {
      word(measuring && age > 1100 ? 1 : 0);
    } else if (c == 0x0300) {
      if (!measuring) return;
      reads++;
      const bool young = age < 11000;
      word(80); word(pm); word(140); word(pm + 30); word(4520); word(4940); word(1000);
      word(young ? 0x7FFF : 10);
      word(young ? 0xFFFF : co2);
    } else if (c == 0xD210) {
      word(errors >> 16); word(errors & 0xFFFF);
    }
    busyUntil = fakeMs + busy;
  }
  void rise() {
    if (state == kIdle || acknowledging) {
      if (state == kRead && acknowledging && hostData) state = kIdle;  // the host has had enough
      return;
    }
    if (state != kRead) shift = shift << 1 | hostData;
    bits++;
  }
  void fall() {
    if (state == kIdle) {
      pullData = false;
      return;
    }
    if (acknowledging) {
      acknowledging = pullData = false;
      bits = 0;
      if (state == kAddress) {
        state = shift & 1 ? kRead : kWrite;
        in.clear();
        sent = 0;
      } else if (state == kRead) {
        sent++;
      }
      if (state == kRead) offer();
      return;
    }
    if (bits < 8) {
      if (state == kRead) offer();
      return;
    }
    acknowledging = true;
    pullData = false;
    if (state == kAddress) {
      if (shift >> 1 != 0x6B || fakeMs < busyUntil || (shift & 1 && reply.empty())) return refuse();
      pullData = true;
    } else if (state == kWrite) {
      in.push_back(shift);
      if (in.size() == 2 && !known(in[0] << 8 | in[1])) return refuse();
      pullData = true;
    }
  }
  void refuse() {
    state = kIdle;
    acknowledging = pullData = false;
  }
  void offer() { pullData = sent < reply.size() && !(reply[sent] >> (7 - bits) & 1); }
};
static FakeChip chip;

static uint8_t mode[32] = {}, level[32] = {};
static void apply() {
  // Nobody may push a wire up: the resistors do that.
  CHECK(!(mode[D6] == OUTPUT && level[D6] == HIGH) && !(mode[D7] == OUTPUT && level[D7] == HIGH));
  chip.wires(mode[D6] != OUTPUT, mode[D7] != OUTPUT);
}
void pinMode(uint8_t pin, uint8_t m) { mode[pin] = m; apply(); }
void digitalWrite(uint8_t pin, uint8_t l) { level[pin] = l; apply(); }
int digitalRead(uint8_t pin) { return pin == D7 && chip.data() ? HIGH : LOW; }

// ---------- The sensor's life ----------

static int earlyReports = 0;
static bool receiverThere = true;
static sensorlink::Report round() {
  sensorlink::Report r;
  measure(r, 25);
  reported(receiverThere);
  return r;
}
// Sleeps as sensor_node.h does. The report of an early wake is sent at once.
static void sleepSeconds(uint32_t seconds) {
  const uint32_t start = millis();
  while (millis() - start < seconds * 1000) {
    if (reportNow()) {
      earlyReports++;
      round();
    }
    delay(SLEEP_STEP_MS);
  }
}
static int32_t value(const sensorlink::Report& r, uint8_t code) { return r.values.get(code, -9999); }

using namespace sensorlink;

int main() {
  chip.powerCycle();
  delay(200);
  setup();
  Report r = round();
  // Nothing is known yet, and that is what it says
  CHECK(r.values.count == 2 && value(r, kMainsOn) == 1 && value(r, kSensorFault) == 0);
  CHECK(chip.measuring && chip.altitude == 920 && level[PIN_CHARGING_CURRENT] == LOW && mode[PIN_CHARGING_CURRENT] == OUTPUT);
  sleepSeconds(150);
  CHECK(earlyReports == 1);  // the first numbers
  r = round();
  CHECK(r.values.list[0].code == kPm25 && r.values.list[0].value == 123 && value(r, kPm10) == 153 && value(r, kCo2) == 600);
  CHECK(value(r, kTemperature) == 247 && value(r, kHumidity) == 452 && value(r, kStuffy) == 0);
  CHECK(!r.values.find(kVocIndex) && !r.values.find(kNoxIndex));
  sleepSeconds(3600);
  r = round();
  CHECK(value(r, kVocIndex) == 100 && !r.values.find(kNoxIndex));
  sleepSeconds(5 * 3600);
  r = round();
  CHECK(value(r, kNoxIndex) == 1 && r.values.count == 10);
  const uint8_t order[] = {kPm25, kPm10, kCo2, kVocIndex, kNoxIndex, kTemperature, kHumidity, kStuffy, kMainsOn, kSensorFault};
  for (int i = 0; i < 10; i++) CHECK(r.values.list[i].code == order[i]);
  CHECK(earlyReports == 1 && chip.starts == 1 && chip.resets == 0);

  // The room gets stuffy: told within two minutes, again and again until it is heard
  earlyReports = 0;
  receiverThere = false;
  chip.co2 = 1400;
  sleepSeconds(150);
  CHECK(earlyReports > 1);
  receiverThere = true;
  sleepSeconds(10);
  earlyReports = 0;
  r = round();
  CHECK(value(r, kStuffy) == 1 && value(r, kCo2) == 1400);
  chip.co2 = 900;  // a little better is not enough
  sleepSeconds(600);
  CHECK(earlyReports == 0 && value(round(), kStuffy) == 1);
  chip.co2 = 500;
  sleepSeconds(150);
  CHECK(earlyReports == 1 && value(round(), kStuffy) == 0);
  limit = 450;  // a new limit counts at once
  CHECK(value(round(), kStuffy) == 1);
  limit = 1000;
  round();

  // A wire comes off: a fault within two minutes, no old numbers, and no storm of reports
  earlyReports = 0;
  chip.fitted = false;
  sleepSeconds(3600);
  CHECK(earlyReports == 1);
  r = round();
  CHECK(r.values.count == 2 && value(r, kSensorFault) == 1);
  chip.fitted = true;
  chip.powerCycle();
  sleepSeconds(300);
  CHECK(earlyReports == 3);  // the fault is over, and later the first numbers
  r = round();
  CHECK(value(r, kSensorFault) == 0 && value(r, kCo2) == 500 && chip.altitude == 920 && !r.values.find(kVocIndex));

  // Its power dips and it rests again: started afresh within a minute, without a fault
  earlyReports = 0;
  chip.powerCycle();
  sleepSeconds(60);
  CHECK(chip.measuring && chip.altitude == 920 && earlyReports == 0);
  sleepSeconds(150);
  CHECK(value(round(), kSensorFault) == 0 && value(round(), kPm25) == 123);

  // Damaged answers are a fault too
  chip.damaged = true;
  sleepSeconds(120);
  CHECK(value(round(), kSensorFault) == 1);
  chip.damaged = false;
  sleepSeconds(300);
  CHECK(value(round(), kSensorFault) == 0);

  // The radio keeps the program for two minutes, and the next answer is damaged: no fault
  earlyReports = 0;
  delay(120000);
  chip.damaged = true;
  sleepSeconds(5);
  chip.damaged = false;
  sleepSeconds(60);
  CHECK(earlyReports == 0);

  // The laser part fails: its numbers stay away, the others go on. It is reset once an hour
  chip.errors = 1UL << 11;
  const int resetsBefore = chip.resets;
  sleepSeconds(180);
  r = round();
  CHECK(value(r, kSensorFault) == 1 && !r.values.find(kPm25) && !r.values.find(kPm10) && value(r, kCo2) == 500);
  sleepSeconds(3 * 3600);
  CHECK(chip.resets - resetsBefore >= 3 && chip.resets - resetsBefore <= 4);
  chip.errors = 0;
  sleepSeconds(300);
  r = round();
  CHECK(value(r, kSensorFault) == 0 && value(r, kPm25) == 123);

  // A power cut is told after three seconds, a short one is not
  earlyReports = 0;
  fakePower.USBREGSTATUS = 0;
  sleepSeconds(2);
  fakePower.USBREGSTATUS = 1;
  sleepSeconds(20);
  CHECK(earlyReports == 0);
  fakePower.USBREGSTATUS = 0;
  sleepSeconds(6);
  CHECK(earlyReports == 1 && value(round(), kMainsOn) == 0 && value(round(), kPm25) == 123);

  // One low moment is nothing. Then the battery is low: the sensor stops, and waits for the charger
  fakeBatteryMv = 3600;
  sleepSeconds(2);
  fakeBatteryMv = 3700;
  sleepSeconds(60);
  CHECK(chip.measuring);
  fakeBatteryMv = 3640;
  sleepSeconds(10);
  CHECK(!chip.measuring);
  fakeBatteryMv = 3720;  // it recovers without the load
  earlyReports = 0;
  const int startsBefore = chip.starts;
  sleepSeconds(3600);
  CHECK(!chip.measuring && chip.starts == startsBefore && earlyReports == 0);
  r = round();
  CHECK(r.values.count == 2 && value(r, kMainsOn) == 0 && value(r, kSensorFault) == 0);
  fakePower.USBREGSTATUS = 1;
  sleepSeconds(200);
  CHECK(chip.measuring && value(round(), kPm25) == 123 && value(round(), kMainsOn) == 1);

  // Another height above the sea: the sensor has to rest to take it
  height = 5000;
  sleepSeconds(5);
  CHECK(chip.measuring && chip.altitude == 3000);
  height = 0;
  sleepSeconds(200);
  offset = -20;
  r = round();
  CHECK(chip.altitude == 0 && value(r, kTemperature) == 227 && value(r, kHumidity) > 500);

  // The program restarts while the sensor measures
  Sen66 again(PIN_CLOCK, PIN_DATA);
  again.begin();
  CHECK(again.start(100) && chip.altitude == 100 && chip.measuring);
  delay(2000);
  air::Sample sample;
  CHECK(again.read(sample) && sample.pm25 == 123 && sample.co2 == air::kUnknown);

  std::printf(failures_ ? "%d checks failed\n" : "Sketch: all checks passed\n", failures_);
  return failures_ ? EXIT_FAILURE : EXIT_SUCCESS;
}
