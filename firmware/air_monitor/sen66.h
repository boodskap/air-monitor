// Talks to a Sensirion SEN66 air sensor. It measures all the time and has a new result every second.
// The radio uses the XIAO's usual I2C pins, so this speaks I2C on two others, slowly and in plain
// code. It needs two resistors of 10 k from the wires to the sensor's 3.3 V.
// Commands are from the SEN6x datasheet, version 1.0: https://sensirion.com/products/catalog/SEN66
#pragma once
#include <Arduino.h>

#include "air_logic.h"

class Sen66 {
 public:
  Sen66(uint8_t clock, uint8_t data) : clock_(clock), data_(data) {}

  void begin() {
    pinMode(clock_, INPUT);
    pinMode(data_, INPUT);
  }

  // Starts to measure, also when it already does. This takes 1.5 seconds. heightM: height above the sea.
  bool start(int32_t heightM) {
    stop();
    const uint16_t height = heightM < 0 ? 0 : heightM > 3000 ? 3000 : heightM;  // its range
    if (!set(0x6736, height)) return false;
    const bool good = command(0x0021);
    delay(50);
    return good;
  }
  // The fan stops, and the sensor needs about 3 mA instead of 90.
  void stop() {
    command(0x0104);
    delay(1400);
  }
  // As if its power went off and on. It forgets what it learned about the usual air.
  void reset() {
    command(0xD304);
    delay(1200);
  }

  // The newest result. False if there is none, or if the answer is damaged.
  bool read(air::Sample& out) {
    uint8_t ready[3], answer[air::kAnswerSize];
    return ask(0x0202, ready, sizeof(ready)) && ready[1] == 1 && ask(0x0300, answer, sizeof(answer)) && air::decode(answer, out);
  }
  // The error bits since the last time that this was asked
  bool readStatus(uint32_t& out) {
    uint8_t d[6];
    if (!ask(0xD210, d, sizeof(d))) return false;
    out = static_cast<uint32_t>(d[0]) << 24 | static_cast<uint32_t>(d[1]) << 16 | static_cast<uint32_t>(d[3]) << 8 | d[4];
    return true;
  }

 private:
  // ---------- Messages ----------

  static constexpr uint8_t kAddress = 0x6B;

  bool open(uint16_t code) {
    startBit();
    return write(kAddress << 1) && write(code >> 8) && write(code & 0xFF);
  }
  bool command(uint16_t code) {
    const bool good = open(code);
    stopBit();
    return good;
  }
  bool set(uint16_t code, uint16_t value) {
    const uint8_t bytes[2] = {static_cast<uint8_t>(value >> 8), static_cast<uint8_t>(value)};
    const bool good = open(code) && write(bytes[0]) && write(bytes[1]) && write(air::crc8(bytes, 2));
    stopBit();
    delay(25);
    return good;
  }
  bool ask(uint16_t code, uint8_t* answer, size_t size) {
    if (!command(code)) return false;
    delay(25);  // it needs 20 ms, and does not answer before
    startBit();
    if (!write(kAddress << 1 | 1)) {
      stopBit();
      return false;
    }
    for (size_t i = 0; i < size; i++) answer[i] = readByte(i + 1 < size);
    stopBit();
    for (size_t i = 0; i < size; i += 3) {
      if (air::crc8(answer + i, 2) != answer[i + 2]) return false;
    }
    return true;
  }

  // ---------- I2C: a wire is pulled to 0 V, or let go ----------

  void low(uint8_t pin) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
    delayMicroseconds(5);
  }
  void release(uint8_t pin) {
    pinMode(pin, INPUT);
    delayMicroseconds(5);
  }
  void startBit() {
    release(data_);
    release(clock_);
    low(data_);
    low(clock_);
  }
  void stopBit() {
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
  // Returns whether the chip acknowledged it.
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
