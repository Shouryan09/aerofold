// Runs the real FoldingBoard.ino against simulated servos, relay, current sensor and buttons.
// Checks order, speed, collisions and every way of stopping. It does not model cloth,
// and the simulated currents are guesses, so it can't show what the real jam limits should be.
#include <Arduino.h>
#include <cstdint>
#include <cstdio>
bool ledcAttach(int pin,int hz,int bits); bool ledcDetach(int pin); bool ledcWrite(int pin,uint32_t duty);
void enableLoopWDT(); void feedLoopWDT();
#include "../FoldingBoard/FoldingBoard.ino"
Log Serial; HardwareSerial Serial2; SensorBus Wire;
static unsigned long now_=0, estopAt=0, letGoAt=0, lastFeed=0; static bool estop=false, L=false, R=false, relay=false, wdt=false;
static int goLeft=0, deg[40], bad=0, fails=0, powerOns=0; static bool on[40]; static std::string order;
static bool sensorDead=false, bypassed=false, welded=false, backwards=false; static unsigned long deadAt=0, movedAt=0, jamAt=0, spikeAt=0;
static int restMa=20, jamPanel=-1, jamDeg=0; static bool jamReturning=false, wasFolded=false; static double sample=0;   // simulated current
static void oops(const char*w){printf("VIOLATION %s (t=%lu)\n",w,now_);bad++;}
unsigned long millis(){return now_;}
static double amps(){                    // what the servos would draw at this moment
  if(!relay) return welded?20:0;
  if(spikeAt&&now_>=spikeAt&&now_<spikeAt+12) return 3000;
  double ma=restMa; for(int i=0;i<4;i++){ Panel&q=panels[i]; int d=abs(deg[q.pin]-q.flatDeg); 
    bool lifting=wasFolded?d>90:d<90; if(d) ma+=(lifting?1:0.5)*(i<2?700:200)*fabs(cos(d*M_PI/180));
    if(i==jamPanel&&wasFolded==jamReturning){ int lag=jamReturning?jamDeg-d:d-jamDeg; if(lag>0){ if(!jamAt)jamAt=now_; ma+=min(2300,300*lag); } } }
  if(now_-movedAt<30) ma+=120; return ma; }
static unsigned regs(int r){ switch(r){ case 0: return Wire.config; case 1: return (uint16_t)(int16_t)lround((bypassed?0:backwards?-sample:sample)/1.25);
  case 2: return (relay||welded)?4800:0; case 0xFE: return 0x5449; } return 0; }
void SensorBus::beginTransmission(int a){ n=0; addr=a; }
void SensorBus::write(uint8_t b){ if(n<3) buf[n++]=b; }
int SensorBus::endTransmission(){ if(addr!=0x40||sensorDead||(deadAt&&now_>=deadAt)) return 2; reg=buf[0]; if(n==3&&reg==0) config=buf[1]<<8|buf[2]; return 0; }
int SensorBus::requestFrom(int a,int c){ if(a!=0x40||c!=2||sensorDead||(deadAt&&now_>=deadAt)) return 0; unsigned v=regs(reg); out[0]=v>>8; out[1]=v&255; n=0; return 2; }
int SensorBus::read(){ return out[n++]; }
void delay(unsigned long ms){now_+=ms; { static double sum=0; static int c=0; for(unsigned long i=0;i<ms;i++){ sum+=amps(); if(++c==12){ sample=sum/12; sum=0; c=0; } } } if(estopAt&&now_>=estopAt)estop=true; if(letGoAt&&now_>=letGoAt){ if(goLeft)L=false; else R=false; }
  if(relay&&(estop||!L||!R)){ static unsigned long since=0; static unsigned long last=0; if(now_-last>5)since=now_; last=now_; if(now_-since>40)oops("servos powered after a stop"); } }
int digitalRead(int p){ if(p==PIN_ESTOP)return estop; if(p==PIN_START_LEFT)return !L; if(p==PIN_START_RIGHT)return !R; return HIGH; }
void digitalWrite(int p,int v){ if(p!=PIN_SERVO_POWER)return; if(v&&!relay){powerOns++; for(Panel&q:panels) if(!on[q.pin]||deg[q.pin]!=q.flatDeg)oops("power on without a flat signal");} relay=v; }
void pinMode(int,int){}
void enableLoopWDT(){wdt=true;} void feedLoopWDT(){ if(!wdt)oops("watchdog not on"); lastFeed=now_; }
bool ledcAttach(int pin,int hz,int bits){ if(hz!=50||bits!=16)oops("servo signal"); return on[pin]=true; }
bool ledcDetach(int pin){on[pin]=false; return true;}
bool ledcWrite(int pin,uint32_t duty){ if(!on[pin])oops("write to a disconnected servo");
  int d=(int)lround((duty*20000.0/65536-500)*180/2000);
  if(relay){ if(abs(d-deg[pin])>1)oops("jump"); if(d!=deg[pin]) movedAt=now_; if(d!=deg[pin]) for(Panel&q:panels) if(q.pin!=pin&&deg[q.pin]!=q.flatDeg)oops("two panels up"); }
  for(int i=0;i<4;i++) if(panels[i].pin==pin&&d==panels[i].foldedDeg&&deg[pin]!=d) order+=char('1'+i);
  for(Panel&q:panels) if(q.pin==pin){ if(deg[pin]==q.foldedDeg&&d!=deg[pin])wasFolded=true; if(deg[pin]==q.flatDeg&&d!=deg[pin])wasFolded=false; }
  deg[pin]=d; return true; }
static void check(bool ok,const char*w){printf("%s %s\n",ok?"PASS":"FAIL",w); fails+=!ok;}
static void run(int n){for(int i=0;i<n;i++)loop();}
static void release(){L=R=false; letGoAt=0; run(60);}
static void tap(){L=R=true; run(1); release();}
static void hold(){L=R=true; run(1);}
static bool flat(){for(Panel&p:panels) if(deg[p.pin]!=p.flatDeg) return false; return true;}
static void layFlat(){for(Panel&p:panels) deg[p.pin]=p.flatDeg; order=""; wasFolded=false;}
int main(){
  layFlat(); setup(); run(300); check(!relay&&powerOns==0&&stopped,"after power-up, nothing has power");
  tap(); check(!stopped&&powerOns==0,"the first press only resets");
  L=true; run(700); R=true; run(50); check(powerOns==0,"one button held early does not start a fold"); release();
  L=true; run(2000); check(powerOns==0,"one button alone does nothing"); release();
  { L=R=true; unsigned long t=now_; int n=powerOns; letGoAt=now_+20; goLeft=1; loop(); check(powerOns==n&&now_-t<60,"a 20 ms blip on the buttons is ignored"); release(); }
  if(stopped)tap(); order="";
  unsigned long t=now_; hold(); printf("     one shirt: %.1f s\n",(now_-t)/1000.0);
  check(order=="1234"&&flat(),"folds collar, hem, left, right and ends flat"); check(!relay,"servo power is off after the fold");
  int n=powerOns; run(5000); check(powerOns==n,"still holding does not start another fold"); release();
  order=""; hold(); check(order=="1234","second shirt works"); release();
  int ok=0; for(int k=0;k<33;k++){ layFlat(); goLeft=k%2; L=R=true; letGoAt=now_+500*(k+1); unsigned long at=letGoAt; loop(); ok+=stopped&&!relay&&now_-at<60; release(); n=powerOns; tap(); ok+=!stopped&&powerOns==n; }
  check(ok==66,"letting go at any moment cuts power within 60 ms, then needs a reset");
  layFlat(); L=R=true; estopAt=now_+3000; loop(); check(stopped&&!relay,"E-stop halts mid-fold and cuts power"); release();
  n=powerOns; tap(); check(stopped&&powerOns==n,"Start is ignored while the E-stop is pressed");
  estopAt=0; estop=false; run(300); check(powerOns==n,"nothing moves when the E-stop is released");
  layFlat(); tap(); check(!stopped&&powerOns==n,"first press after release only resets");
  hold(); check(order=="1234"&&flat(),"folds normally again"); release();
  int was=panels[0].foldedDeg; panels[0].foldedDeg=panels[0].flatDeg?0:180; settingsOk=settingsAreSafe(); n=powerOns; hold(); release();
  check(!settingsOk&&powerOns==n,"refuses to run with more than 172 degrees of travel"); panels[0].foldedDeg=was;
  settingsOk=settingsAreSafe(); was=panels[2].raiseMa; panels[2].raiseMa=2500; check(!settingsAreSafe(),"refuses a jam limit too high to work"); panels[2].raiseMa=was;

  // Jams: block each panel at many angles, on the way over and on the way back
  layFlat(); release(); int tried=0,caught=0; unsigned long worst=0;
  for(int back=0;back<2;back++) for(int i=0;i<4;i++) for(int d=3;d<=168;d+=5){
    if(stopped)tap(); layFlat(); jamPanel=i; jamDeg=d; jamReturning=back; jamAt=0; L=R=true; loop(); tried++;
    unsigned long took=now_-jamAt; if(stopped&&!relay&&jamAt){ caught++; worst=max(worst,took); } jamPanel=-1; release(); }
  printf("     simulated jams: %d, slowest cut %lu ms after contact\n",tried,worst);
  check(caught==tried&&worst<=150,"a jam at any angle, either way, cuts power within 150 ms");
  n=powerOns; layFlat(); L=R=true; run(3000); check(stopped==false&&powerOns==n,"after a jam, holding Start only resets"); release();
  layFlat(); hold(); check(order=="1234"&&!stopped,"folds normally after a jam"); release();
  ok=0; for(int k=0;k<60;k++){ layFlat(); spikeAt=now_+1400+k*250; hold(); ok+=!stopped&&order=="1234"; release(); if(stopped)tap(); } spikeAt=0;
  check(ok==60,"a single 12 ms spike doesn't stop a fold");
  layFlat(); restMa=800; L=R=true; loop(); check(stopped&&!relay&&flat(),"stops before moving if a servo strains while flat"); restMa=20; release();

  // Sensor and relay faults
  tap(); n=powerOns; layFlat(); sensorDead=true; hold(); check(stopped&&powerOns==n,"no sensor, no servo power"); sensorDead=false; release();
  tap(); layFlat(); deadAt=now_+4000; unsigned long at=deadAt; L=R=true; loop(); check(stopped&&!relay&&now_-at<60,"sensor lost mid-fold cuts power within 60 ms"); deadAt=0; release();
  tap(); layFlat(); bypassed=true; hold(); check(stopped&&!relay&&order=="","stops the first panel by vertical if the sensor is wired around"); bypassed=false; release();
  tap(); layFlat(); n=powerOns; welded=true; hold(); check(stopped&&powerOns==n,"a relay stuck on is noticed before the next fold"); welded=false; release();
  tap(); layFlat(); backwards=true; jamPanel=1; jamDeg=60; jamReturning=false; hold(); check(stopped&&!relay&&order=="1","still catches a jam if the sensor is wired backwards"); backwards=false; jamPanel=-1; release();
  tap(); layFlat(); hold(); check(order=="1234"&&!stopped&&!relay,"folds normally once the faults are fixed"); release();
  check(bad==0,"no collisions, jumps or power after a stop"); return bad||fails; }
