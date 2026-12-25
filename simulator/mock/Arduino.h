// Minimal stand-in for the Arduino core so the real sketch compiles on a computer.
#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <algorithm>
using std::min; using std::max;
#define HIGH 1
#define LOW 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define SERIAL_8N1 0
#define constrain(v,a,b) ((v)<(a)?(a):((v)>(b)?(b):(v)))
struct String : std::string {
  String(const char*s=""):std::string(s){} String(const std::string&s):std::string(s){}
  String(float v,int d){char b[32];snprintf(b,32,"%.*f",d,v);assign(b);}
  bool startsWith(const char*p)const{return rfind(p,0)==0;}
};
inline String operator+(const String&a,const String&b){return String(std::string(a)+std::string(b));}
inline String operator+(const char*a,const String&b){return String(a+std::string(b));}
inline String operator+(const String&a,const char*b){return String(std::string(a)+b);}
unsigned long millis(); void delay(unsigned long);
int digitalRead(int); void digitalWrite(int,int); void pinMode(int,int);
float analogReadMilliVolts(int);
struct Log { void begin(int){} void print(const char*s){printf("%s",s);} void print(int v){printf("%d",v);}
  void println(const char*s){printf("%s\n",s);} void println(int v){printf("%d\n",v);} void println(const String&s){printf("%s\n",s.c_str());} };
struct HardwareSerial { void begin(int,int,int,int){} void write(int); void print(const String&); void print(char);
  bool available(); char read(); };
extern Log Serial; extern HardwareSerial Serial2;
