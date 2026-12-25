// Stand-in for the ESP32's I2C bus with one INA260 current sensor on it. Behaviour is in test.cpp.
#pragma once
#include <cstdint>
struct SensorBus {
  int addr=0, n=0, reg=0; unsigned config=0x6127; uint8_t buf[3]={0,0,0}, out[2]={0,0};
  bool begin(int,int,int){return true;} void setTimeOut(int){}
  void beginTransmission(int); void write(uint8_t); int endTransmission(); int requestFrom(int,int); int read();
};
extern SensorBus Wire;
