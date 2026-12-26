// Air monitor: Seeed XIAO nRF52840 + Wio-SX1262 + a Sensirion SEN66 air sensor. It measures fine
// dust, carbon dioxide (CO2), smells and exhaust gas as an index, temperature and humidity, and says
// when to open a window. It does not notice carbon monoxide, cooking gas or a fire. Sleeping, radio,
// LoRaWAN and settings are in sensor_node.h, which every sensor product shares.
#include "air_logic.h"
#include "sen66.h"
#include "sensor_node.h"

constexpr uint8_t PIN_CLOCK = D6;  // SCL
constexpr uint8_t PIN_DATA = D7;   // SDA

constexpr uint8_t MOST_FAILED = 4;
constexpr uint8_t LOW_SECONDS = 5;

Sen66 sensor(PIN_CLOCK, PIN_DATA);
air::Air room;

// What was last seen. It stands above the first function, because the Arduino IDE declares them all there.
struct News {
  bool stuffy, fault, mainsOn, settled;
};
News told = {}, measured = {};
bool everTold = false;

bool running = false;         // the sensor was told to measure
bool chargerOn = false;
int32_t heightUsed = 0;
uint8_t failed = 0;           // tries in a row without a result
uint32_t chargerAt = 0, sampledAt = 0, statusAt = 0, startedAt = 0, resetAt = 0;

bool chargerGives5V() { return NRF_POWER->USBREGSTATUS & POWER_USBREGSTATUS_VBUSDETECT_Msk; }

void startSensor() {
  heightUsed = setting(sensorlink::kHeightM);
  sensor.start(heightUsed);  // if it doesn't answer, the missing results show it
  running = true;
  const uint32_t now = millis();
  startedAt = sampledAt = statusAt = now;
}

// Looks after the charger, the battery and the sensor. Called every second.
void lookAfterAir() {
  const uint32_t now = millis();
  // A power cut counts when it lasts for three seconds
  if (chargerGives5V()) chargerAt = now, chargerOn = true;
  else if (now - chargerAt >= 3000) chargerOn = false;

  // Once it stopped for a low battery, it waits for the charger: without a load the voltage of the
  // battery rises again, and the sensor would start and stop all the time.
  static bool waitForCharger = false;
  static uint8_t lowSeconds = 0;  // one low second is only a moment of high current
  if (chargerOn || readBatteryMv() >= BATTERY_SENSOR_MV) lowSeconds = 0;
  else if (lowSeconds < LOW_SECONDS) lowSeconds++;
  if (chargerOn) waitForCharger = false;
  else if (lowSeconds >= LOW_SECONDS) waitForCharger = true;
  if (waitForCharger) {
    if (running) sensor.stop();
    running = false;
    room.stopped();
    return;
  }

  if (!running || setting(sensorlink::kHeightM) != heightUsed) {
    startSensor();
    room.started(millis());
    return;
  }

  if (now - sampledAt >= SAMPLE_EVERY_MS) {
    sampledAt = now;
    air::Sample sample;
    if (sensor.read(sample)) {
      failed = 0;
      room.take(sample, now, setting(sensorlink::kCo2HighPpm));
    } else if (failed < UINT8_MAX) {
      failed++;
    }
  }
  if (now - statusAt >= 60000) {
    statusAt = now;
    uint32_t status;
    if (sensor.readStatus(status)) room.takeStatus(status);
  }
  // The time alone is not enough: a radio round can take a minute, and then one bad answer is no fault
  if (failed >= MOST_FAILED) room.look(now);

  // No results: it lost its power for a moment, or the wire is off. Try again twice a minute.
  if (failed >= MOST_FAILED && now - startedAt >= 30000) {
    sensor.reset();
    startSensor();
    room.startedAgain(millis());
  } else if (room.badMinutes() >= 10 && now - resetAt >= 3600000) {
    // A part of it reports an error for ten minutes. A fresh start may help, but not every minute.
    resetAt = now;
    sensor.reset();
    startSensor();
    room.started(millis());
  }
}

// ---------- What sensor_node.h asks for ----------

News latest() { return {room.stuffy(), room.fault(), chargerOn, room.co2Known()}; }

void prepareSensor() {
  digitalWrite(PIN_CHARGING_CURRENT, LOW);  // charge with 100 mA and not 50
  pinMode(PIN_CHARGING_CURRENT, OUTPUT);
  sensor.begin();
}

// Asked every second while the radio sleeps.
bool reportNow() {
  lookAfterAir();
  if (!everTold) return false;
  const News now = latest();
  // The first good numbers after a start are told at once too, but it is no news when they stop
  return now.stuffy != told.stuffy || now.fault != told.fault || now.mainsOn != told.mainsOn || (now.settled && !told.settled);
}

void add(sensorlink::Report& report, uint8_t code, int32_t value) {
  if (value != air::kUnknown) report.values.add(code, value);  // left out rather than guessed
}

void measure(sensorlink::Report& report, float) {
  lookAfterAir();
  room.changeLimit(setting(sensorlink::kCo2HighPpm));  // a limit that was changed just now counts at once
  measured = latest();
  air::Sample s = room.take();
  air::correct(s, setting(sensorlink::kOffset));
  // The receiver takes the first value as the main one.
  add(report, sensorlink::kPm25, s.pm25);
  add(report, sensorlink::kPm10, s.pm10);
  add(report, sensorlink::kCo2, s.co2);
  add(report, sensorlink::kVocIndex, s.voc);
  add(report, sensorlink::kNoxIndex, s.nox);
  add(report, sensorlink::kTemperature, s.temperature);
  add(report, sensorlink::kHumidity, s.humidity);
  if (measured.settled) report.values.add(sensorlink::kStuffy, measured.stuffy);
  report.values.add(sensorlink::kMainsOn, measured.mainsOn);
  report.values.add(sensorlink::kSensorFault, measured.fault);
}

void reported(bool delivered) {
  if (!delivered) return;
  told = measured;
  everTold = true;
}

void setup() {
  chargerOn = chargerGives5V();
  beginNode();
}

void loop() { runNode(); }
