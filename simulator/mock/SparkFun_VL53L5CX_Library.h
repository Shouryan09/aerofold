#pragma once
#include <cstdint>
struct VL53L5CX_ResultsData{int16_t distance_mm[64]; uint8_t target_status[64];};
// Like the real sensor: 1 reading a second unless told otherwise, at most 15 in 8x8 mode.
struct SparkFun_VL53L5CX{ int hz=1; unsigned long last=0;
  bool begin(){return true;} bool setResolution(int z){return z==16||z==64;}
  bool setRangingFrequency(int f){ if(f<1||f>15) return false; hz=f; return true; }
  bool startRanging(){return true;} bool isDataReady(); bool getRangingData(VL53L5CX_ResultsData*);};
