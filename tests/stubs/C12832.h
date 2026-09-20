#pragma once
#include "mbed.h"
struct C12832 {
    C12832(PinName, PinName, PinName, PinName, PinName) {}
    void cls() {}
    void locate(int, int) {}
    template<class... Args> void printf(const char*, Args...) {}
};
