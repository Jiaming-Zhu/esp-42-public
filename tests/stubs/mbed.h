#pragma once
#include <cstdint>

// Host-only I/O stubs. They verify commands and compilation, not electronics.
enum PinName { USBTX, USBRX, PA_11, PA_12, D6, D3, A2, A4, D5, A3,
    PC_9, PC_6, D4, D11, D13, D12, D7, D10, PA_15, PC_8, NC, PB_14,
    PB_13, A0, PB_1, PC_5, PC_4, PC_0, PC_2, PC_3 };
struct DigitalOut {
    int value;
    explicit DigitalOut(PinName = NC) : value(0) {}
    DigitalOut& operator=(int v) { value = v; return *this; }
};
struct PwmOut {
    float duty;
    explicit PwmOut(PinName = NC) : duty(0) {}
    void period_us(int) {}
    void write(float v) { duty = v; }
};
struct AnalogIn {
    explicit AnalogIn(PinName) {}
    float read() { return 0; }
};
struct Serial {
    Serial(PinName, PinName) {}
    void baud(int) {}
    bool readable() { return false; }
    char getc() { return 0; }
    template<class... Args> void printf(const char*, Args...) {}
};
struct InterruptIn {
    explicit InterruptIn(PinName) {}
    void rise(void (*)()) {}
};
struct Timer {
    void start() {}
    int read_us() { return 30000; }
};
inline void wait_us(unsigned) {}
inline void __disable_irq() {}
inline void __enable_irq() {}
