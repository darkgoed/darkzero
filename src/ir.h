#pragma once

#include <Arduino.h>

namespace Ir {
void init();
void sendNec(uint8_t address, uint8_t command);
}
