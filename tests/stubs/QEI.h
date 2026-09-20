#pragma once
#include "mbed.h"
struct QEI {
    enum Encoding { X4_ENCODING };
    QEI(PinName, PinName, PinName, int, Encoding) {}
    int getPulses() { return 0; }
};
