#pragma once
// Hardware-call recorder for the real input/output sources. Never touches a board.
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
static uint32_t testMillis;
inline uint32_t millis() { return testMillis; }
enum { LOW = 0, HIGH = 1, INPUT = 0, OUTPUT = 1 };
struct PinCall { int kind, pin, value; };
static PinCall pinCalls[1024];
static int pinCallCount;
static int readLevel[256];
static void recordPin(int kind, int pin, int value) {
    if (pinCallCount < 1024) pinCalls[pinCallCount] = {kind, pin, value};
    ++pinCallCount;
}
inline void pinMode(int pin, int mode) { recordPin(1, pin, mode); }
inline int digitalRead(int pin) { recordPin(2, pin, readLevel[pin]); return readLevel[pin]; }
inline void digitalWrite(int pin, int value) { recordPin(3, pin, value); }
inline void analogWrite(int pin, int value) { recordPin(4, pin, value); }
