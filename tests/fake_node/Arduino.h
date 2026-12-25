// Just enough of Arduino to run the sketch on a computer. Time passes only in delay(). D6 and D7
// lead to pretend I2C chips that follow the signals bit by bit, and D0 to a pretend circuit of the
// rotor's and the bucket's switch.
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum { LOW, HIGH, INPUT, OUTPUT, FALLING, D0 = 0, D6 = 6, D7 = 7 };
enum eAnalogReference { AR_INTERNAL_3_0, AR_VDD4 };
extern uint32_t fakeMs;
inline uint32_t millis() { return fakeMs; }
void delay(uint32_t ms);
inline void delayMicroseconds(uint32_t) {}
void pinMode(uint8_t pin, uint8_t mode);
void digitalWrite(uint8_t pin, uint8_t level);
int digitalRead(uint8_t pin);
uint32_t analogRead(uint8_t pin);
void analogReference(eAnalogReference);
inline void analogSampleTime(uint8_t) {}
inline void noInterrupts() {}
inline void interrupts() {}
void attachInterrupt(uint8_t pin, void (*)(), int mode);
