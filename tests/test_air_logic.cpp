// Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include "../firmware/air_monitor/air_logic.h"

using namespace air;
static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

static bool answer(const uint16_t (&w)[9], Sample& s, int damage = -1) {
  uint8_t d[kAnswerSize];
  for (int i = 0; i < 9; i++) {
    d[3 * i] = uint8_t(w[i] >> 8);
    d[3 * i + 1] = uint8_t(w[i]);
    d[3 * i + 2] = crc8(d + 3 * i, 2);
  }
  if (damage >= 0) d[damage] ^= 4;
  return decode(d, s);
}

static Sample air_(int32_t pm, int32_t co2) {
  Sample s;
  s.pm25 = pm;
  s.pm10 = pm + 10;
  s.co2 = co2;
  s.temperature = 250;
  s.humidity = 500;
  s.voc = 100;
  s.nox = 1;
  return s;
}

int main() {
  const uint8_t beef[2] = {0xBE, 0xEF};  // example from the chip's data sheet
  CHECK(crc8(beef, 2) == 0x92);

  Sample s;
  //               PM1  2.5  PM4  PM10 RH    T     VOC   NOx CO2
  CHECK(answer({80, 123, 140, 156, 4525, 4930, 1004, 10, 812}, s));
  CHECK(s.pm25 == 123 && s.pm10 == 156 && s.humidity == 453 && s.temperature == 247 && s.voc == 100 && s.nox == 1 && s.co2 == 812);
  CHECK(answer({0, 0, 0, 0, 0, uint16_t(-1010), 0, 0, 40000}, s) && s.temperature == -51 && s.co2 == 40000 && s.pm25 == 0);
  CHECK(answer({0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0xFFFF}, s));
  CHECK(s.pm25 == kUnknown && s.pm10 == kUnknown && s.humidity == kUnknown && s.temperature == kUnknown && s.voc == kUnknown && s.nox == kUnknown && s.co2 == kUnknown);
  CHECK(answer({1, 1, 1, 1, 1, 1, 1, 1, 0}, s) && s.co2 == kUnknown);
  for (int i = 0; i < int(kAnswerSize); i++) CHECK(!answer({80, 123, 140, 156, 4525, 4930, 1004, 10, 812}, s, i));

  // Air at 25 degrees and 50 % is at about 66.5 % when it is really 20.4 degrees
  s = air_(1, 800);
  correct(s, -46);
  CHECK(s.temperature == 204 && s.humidity > 655 && s.humidity < 670);
  s = Sample();
  correct(s, -46);
  CHECK(s.temperature == kUnknown && s.humidity == kUnknown);
  s = air_(1, 800);
  correct(s, 1000000);
  CHECK(s.temperature == 450);

  // A low limit needs a smaller margin
  StuffyRoom r;
  r.read(1001, 1000); CHECK(r.stuffy());
  r.read(850, 1000); CHECK(r.stuffy());
  r.read(799, 1000); CHECK(!r.stuffy());
  r.read(1000, 1000); CHECK(!r.stuffy());
  r.read(510, 500); CHECK(r.stuffy());
  r.read(449, 500); CHECK(!r.stuffy());

  // Nothing for the first minute, then the mean, also when the clock starts again after seven weeks
  Air a;
  uint32_t now = 0xFFFFFFFF - 200000;
  a.started(now);
  const auto run = [&](uint32_t seconds, const Sample& sample) {
    for (uint32_t i = 0; i < seconds; i += 5) {
      now += 5000;
      a.take(sample, now, 1000);
      a.look(now);
    }
  };
  run(55, air_(999, 3000));
  CHECK(!a.settled() && a.take().pm25 == kUnknown && !a.stuffy());
  run(300, air_(100, 700));
  s = a.take();
  CHECK(s.pm25 == 100 && s.pm10 == 110 && s.co2 == 700 && s.temperature == 250 && s.humidity == 500 && s.voc == kUnknown && s.nox == kUnknown);
  run(60, air_(100, 700));
  run(60, air_(300, 700));
  CHECK(a.take().pm25 == 200);
  run(10, air_(500, 700));
  CHECK(a.take().pm25 == 500);
  run(50, air_(100, 700));  // the early report did not start a new mean
  s = a.take();
  CHECK(s.pm25 > 150 && s.pm25 < 180);
  run(3600, air_(100, 700));
  s = a.take();
  CHECK(s.voc == 100 && s.nox == kUnknown);
  run(5 * 3600, air_(100, 700));
  CHECK(a.take().nox == 1);

  // Somebody breathes on it for ten seconds: no warning. A full minute of bad air: a warning
  run(10, air_(100, 3000));
  run(120, air_(100, 700));
  CHECK(!a.stuffy());
  run(130, air_(100, 1100));
  CHECK(a.stuffy() && a.take().co2 == 1100);
  a.changeLimit(1500);
  CHECK(!a.stuffy());

  // One bad minute drops the numbers of that part. Two are a fault
  a.takeStatus(kParticles);
  s = a.take();
  CHECK(!a.fault() && s.pm25 == kUnknown && s.co2 == 1100);
  a.takeStatus(0);
  run(60, air_(100, 700));
  CHECK(a.take().pm25 == 100);
  a.takeStatus(kCo2Part);
  a.takeStatus(kCo2Part | 1UL << 31);
  run(120, air_(100, 700));
  s = a.take();
  CHECK(a.fault() && s.co2 == kUnknown && s.pm25 == 100 && !a.co2Known());
  a.takeStatus(1UL << 12);  // a bit of another model
  CHECK(!a.fault());
  a.takeStatus(kGasPart | kClimatePart);
  s = a.take();
  CHECK(s.voc == kUnknown && s.nox == kUnknown && s.temperature == kUnknown && s.humidity == kUnknown);
  a.takeStatus(0);
  a.takeStatus(kFanSpeed);
  CHECK(a.take().pm25 == kUnknown);
  a.takeStatus(0);

  // Silence is a fault, and old numbers are not sent. A start of the sensor alone does not end it
  run(120, air_(100, 700));
  now += 61000;
  a.look(now);
  CHECK(a.fault() && a.take().temperature == kUnknown);
  a.startedAgain(now);
  a.look(now);
  CHECK(a.fault());
  run(5, air_(100, 700));
  CHECK(!a.fault() && a.take().pm25 == kUnknown);
  // Stopped for a low battery: no numbers, and no fault
  a.stopped();
  now += 3600000;
  a.look(now);
  CHECK(!a.fault() && !a.settled());

  std::printf(failures ? "%d checks failed\n" : "Air logic: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
