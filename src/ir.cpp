#include "ir.h"

#include "config.h"

namespace {
void mark(uint16_t durationUs) {
  ledcWrite(IR_PWM_CHANNEL, 128);
  delayMicroseconds(durationUs);
}

void space(uint16_t durationUs) {
  ledcWrite(IR_PWM_CHANNEL, 0);
  delayMicroseconds(durationUs);
}

void sendNecByte(uint8_t value) {
  for (uint8_t i = 0; i < 8; i++) {
    mark(562);
    space((value & 0x01) ? 1687 : 562);
    value >>= 1;
  }
}
} // namespace

namespace Ir {
void init() {
  pinMode(IR_LED_PIN, OUTPUT);
  digitalWrite(IR_LED_PIN, LOW);
  ledcSetup(IR_PWM_CHANNEL, IR_CARRIER_HZ, 8);
  ledcAttachPin(IR_LED_PIN, IR_PWM_CHANNEL);
  ledcWrite(IR_PWM_CHANNEL, 0);
}

void sendNec(uint8_t address, uint8_t command) {
  noInterrupts();
  mark(9000);
  space(4500);
  sendNecByte(address);
  sendNecByte(~address);
  sendNecByte(command);
  sendNecByte(~command);
  mark(562);
  space(0);
  interrupts();
}
} // namespace Ir
