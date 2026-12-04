#pragma once

#ifdef ARDUINO
#include <Arduino.h>
#else
// Заглушка для компиляции без Arduino
typedef unsigned char byte;
typedef int bool;
#define true 1
#define false 0
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define LED_BUILTIN 2

void delay(unsigned long ms);
void delayMicroseconds(unsigned long us);
unsigned long millis();
unsigned long microseconds();
void pinMode(int pin, int mode);
void digitalWrite(int pin, int value);
int digitalRead(int pin);
int analogRead(int pin);
void analogWrite(int pin, int value);
#endif