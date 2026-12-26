// Runs the real AeroFold.ino against a simulated machine and checks its behaviour.
// It checks logic, order, limits and collisions. It does NOT model how cloth behaves.
#include <Arduino.h>
#include <cstdint>
bool ledcAttach(int pin,int hz,int bits); bool ledcWrite(int pin,uint32_t duty);
#include "../AeroFold/AeroFold.ino"
#include <deque>
#include <cstring>
#include <vector>

Log Serial; HardwareSerial Serial2; W Wire;
static unsigned long now_ = 0, busyUntil = 0, estopAt = 0;
static double temp = 25; static bool heat = false, startPressed = false, estop = false;
static float gx = 0, gy = 0, gz = 0; static bool gHomed = false;
static std::deque<std::pair<unsigned long,char>> rx; static std::string tx;
static int deg[64], pile = 3, missGrabs = 0, slip = 0; static bool held = false;
static bool grblDead = false, grblAlarm = false, thermOpen = false;
static int moves = 0, bad = 0, binned = 0; static std::string trace; // garment state history
enum G {PILE, BED, F1, F2, F3, F4, HALF}; static G g = PILE; static G heldFrom = PILE;
static int dabs[2]={0,0}; static bool pressed=false;
// Side flap angle for a servo angle: arm 70 mm, axis 30 mm outside and 20 mm below the hinge
// pin, guide 14 mm below the pin line. Worked out here separately from the sketch.
static double flapAngle(int servo){ const double D=M_PI/180, t=asin(6.0/70)+servo*D, px=-30-70*cos(t), py=-20+70*sin(t), r=hypot(px,py);
  return (atan2(py,-px)+asin(14/r))/D; }

static void violation(const std::string &s){ printf("VIOLATION: %s (t=%lu)\n", s.c_str(), now_); bad++; }
unsigned long millis(){ return now_; }
void delay(unsigned long ms){ now_ += ms; temp += ms/1000.0*((heat?3.0:0) - (temp-25)*0.01);
  if (estopAt && now_ > estopAt) { estop = true; } }
int digitalRead(int p){ if(p==PIN_ESTOP) return estop; if(p==PIN_START){ bool s=startPressed; startPressed=false; return s?LOW:HIGH; } return HIGH; }
void digitalWrite(int p,int v){ if(p==PIN_IRON_HEATER) heat = v && !estop; }
void pinMode(int,int){}
float analogReadMilliVolts(int){ if(thermOpen) return 3150; double r=100000*exp(3950*(1/(temp+273.15)-1/298.15)); return 3300*r/(r+4700); }

static float pileTop(float x){ return pile? PICK.floorZ + 20*pile*std::max(0.0f,1-(float)fabs(x-(PICK.x0+PICK.x1)/2)/300) : PICK.floorZ; }
static void reply(const char*s,unsigned long at){ for(;*s;s++) rx.push_back({at,*s}); rx.push_back({at,'\n'}); }
static bool flat(){ return deg[13]==0&&deg[25]==0&&deg[26]==0&&deg[27]==0; }
static void line(const std::string&l){
  if (grblDead) return;
  unsigned long at = std::max(now_,busyUntil);
  if (l=="$H"){ if(deg[32]!=IRON_UP) violation("homing with the iron down"); if(!flat()) violation("homing with panel up");
    gHomed=true; busyUntil=now_+8000; reply("ok",busyUntil); return; }
  if (l.rfind("G92",0)==0){ sscanf(l.c_str(),"G92 X%f Y%f Z%f",&gx,&gy,&gz); reply("ok",at); return; }
  if (l.rfind("G1",0)==0){ if(grblAlarm && moves>20){ reply("ALARM:1",at); return; }
    float x,y,z,f; if(sscanf(l.c_str(),"G1 X%f Y%f Z%f F%f",&x,&y,&z,&f)!=4){ reply("error:1",at); return; }
    if(!gHomed) violation("move before homing"); if(!flat()) violation("move while a panel is up"); if(estop) violation("move during E-stop");
    if(x<X_MIN||x>X_MAX||y<Y_MIN||y>Y_MAX||z<0||z>Z_MAX) violation("outside travel: "+l);
    if((gy-BIN_WALL_Y)*(y-BIN_WALL_Y)<0 && std::min(gz,z)<170-BED_TOP) violation("claw hits the bin wall: "+l);
    // Stowed iron and arm: 34 mm above the claw tips, reaching 45 mm toward the pile
    if(AEROFOLD_MODEL==2) for(int i=0;i<=100;i++){ float t=i/100.0f, py=gy+(y-gy)*t, pz=gz+(z-gz)*t;
      if(py-5<BIN_WALL_Y && py+45>BIN_WALL_Y && pz+34<170-BED_TOP){ violation("iron hits the bin wall: "+l); break; } }
    // A folded packet hangs at most 91 mm below the claw (75 mm when held by the neck end) and must clear the bin wall
    if(held && heldFrom==HALF && (gy-BIN_WALL_Y)*(y-BIN_WALL_Y)<0 && std::min(gz,z)-91<170-BED_TOP) violation("packet hits the bin wall");
    // 360 mm column: spans 67-427 mm above the claw tips; its carriage sits 370-406 mm above the table
    { float tip=z+BED_TOP; if(tip+427<406 || tip+67>370) violation("Z column leaves its carriage"); }
    if(g==F4 && deg[33]==CLAW_CLOSED && !held && z<=6 && gz>z && fabs(x-gx)+fabs(y-gy)<0.1 && y>HINGE_BIN_ROW_Y && y<HINGE_PILE_ROW_Y){
      if(fabs(x-242)<3) dabs[0]++; else if(fabs(x-418)<3) dabs[1]++; else violation("pressing in the wrong place");
      if(!pressed && dabs[0]>=3 && dabs[1]>=3){ pressed=true; trace+='P'; } }
    bool xy = fabs(x-gx)+fabs(y-gy)>0.1;
    if(deg[32]==IRON_DOWN){ if(z<IRON_FACE_BELOW_CLAW-0.1) violation("iron driven into bed"); }
    if(xy && z<20 && deg[33]>40) violation("wiping with an open claw");
    float d=sqrt(pow(x-gx,2)+pow(y-gy,2)+pow(z-gz,2)); busyUntil=at+(unsigned long)(d/f*60000); if(fabs(z-gz)/d*f>F_Z*1.01) violation("Z too fast");
    gx=x;gy=y;gz=z; moves++; reply("ok",now_); return; }
  reply("ok",at);
}
void HardwareSerial::write(int c){ if(c==0x18){ rx.clear(); tx.clear(); busyUntil=now_; gHomed=false; } }
void HardwareSerial::print(const String&s){ tx+=s; }
void HardwareSerial::print(char c){ if(c=='\n'){ line(tx); tx.clear(); } else tx+=c; }
bool HardwareSerial::available(){ return !rx.empty() && rx.front().first<=now_; }
char HardwareSerial::read(){ char c=rx.front().second; rx.pop_front(); return c; }

static bool servoAttached[64];
bool ledcAttach(int pin,int hz,int bits){ if(hz!=50||bits!=16) violation("wrong servo signal"); return servoAttached[pin]=true; }
bool ledcWrite(int pin,uint32_t duty){
  if(!servoAttached[pin]) violation("write to a disconnected servo");
  int d=(int)lround((duty*20000.0/65536-500)*180/2000);   // decode the pulse back to degrees
  int old=deg[pin]; deg[pin]=d;
  if(pin==PIN_SERVO_CLAW && d!=old){
    if(d==CLAW_CLOSED){
      if(g==PILE && pile && gy==PICK.y && gz<pileTop(gx)){ if(missGrabs-->0) return true; held=true; heldFrom=PILE; pile--; }
      else if(g==F4 && gz<10 && fabs(gy-(HINGE_BIN_ROW_Y+15))<2){ if(!pressed) violation("book fold before the side creases were pressed"); held=true; heldFrom=F4; dabs[0]=dabs[1]=0; pressed=false; }
      else if(g==HALF && gz<10 && fabs(gy-NECK_GRIP_Y)<2){ held=!slip; heldFrom=HALF; }
    } else if(held){ held=false;
      if(heldFrom==PILE){ if(gz>10||gy!=PICK.layEndY) violation("garment dropped, not laid"); g=BED; trace+='L'; }
      else if(heldFrom==F4){ if(gy<HINGE_PILE_ROW_Y-25) violation("bad book fold"); g=HALF; trace+='H'; }
      else { if(gy+HALF_PACKET_L>BIN_WALL_Y || fabs(gx-FOLDED_X)>5) violation("packet does not fit in bin"); binned++; g=PILE; trace+="B "; }
    }
  }
  int ps[4]={13,25,26,27};
  for(int i=0;i<4;i++) if(pin==ps[i] && d!=old){
    if(gy>Y_MIN+1||gz<Z_MAX-1) violation("panel hits the gantry");
    for(int q:ps) if(q!=pin&&deg[q]!=0) violation("panels collide");
    bool over = d==172;
    if(i>=2){ double now=flapAngle(d), was=flapAngle(old); over = now>=130 && was<130; if(now>146) violation("flap arm hits the middle panel"); }
    if(over){ if(g!=BED+i) violation("fold out of order"); g=(G)(BED+i+1); trace+=char('1'+i); } }
  if(pin==PIN_SERVO_IRON && d==IRON_DOWN && old!=d){ if(g!=BED) violation("ironing without a garment"); trace+='I'; }
  return true;
}
bool SparkFun_VL53L5CX::isDataReady(){ return now_-last >= 1000UL/hz; }
bool SparkFun_VL53L5CX::getRangingData(VL53L5CX_ResultsData*r){
  float sx=gx+TOF_DX, sy=gy+TOF_DY; float h = fabs(sy-PICK.y)<40? pileTop(sx) : (sy<BIN_WALL_Y? BIN_FLOOR_Z:0);
  for(int i=0;i<64;i++){ r->distance_mm[i]=(int16_t)(gz+TOF_DZ-h); r->target_status[i]=5; }
  if(held) for(int i=0;i<24;i++) r->distance_mm[i]=50;
  for(int i=60;i<64;i++) r->distance_mm[i]=30;   // bare fingers in view
  last=now_; return true; }

static int fails=0;
static void check(bool ok,const char*what){ printf("   %s %s\n", ok?"PASS":"FAIL", what); if(!ok) fails++; }
static void press(){ startPressed=true; loop(); }
int main(int,char**a){
  std::string s=a[1]; printf("--- %s (model %d, layout %d)\n",a[1],AEROFOLD_MODEL,LAYOUT);
  if(s=="overfull") pile=9; if(s=="empty") pile=0; if(s=="miss") missGrabs=2; if(s=="nograb") missGrabs=99;
  if(s=="slip") slip=1; if(s=="dead") grblDead=true; if(s=="alarm") grblAlarm=true; if(s=="thermistor") thermOpen=true;
  if(s=="estop") estopAt=40000;
  setup(); for(int i=0;i<50;i++) loop(); check(moves==0,"nothing moves before Start");
  press();
  std::string one = AEROFOLD_MODEL==2 ? "LI1234PHB " : "L1234PHB ";
  if(s=="normal"||s=="miss"){ check(!faulted&&binned==3&&pile==0,"3 garments folded and binned"); check(trace==one+one+one,"steps in the right order"); printf("   %.0f s per garment\n",now_/3000.0);}
  else if(s=="empty") check(!faulted&&binned==0,"stops cleanly");
  else if(s=="overfull") check(!faulted&&binned==BIN_CAPACITY&&pile==9-BIN_CAPACITY,"stops when the bin is full");
  else { check(faulted,"fault raised"); int m=moves; unsigned long t=now_; for(int i=0;i<500;i++) loop(); check(moves==m&&now_>t,"stays stopped"); }
  if(s=="estop"){ press(); check(faulted,"Start refused while E-stop is pressed"); estopAt=0; estop=false; g=PILE; dabs[0]=dabs[1]=0; pressed=false; held=false; pile=2; binned=0; press(); check(!faulted&&binned==2,"re-homes and finishes after reset"); }
  check(!heat&&deg[32]==IRON_UP,"iron off and stowed"); check(bad==0,"no collisions or limit violations");
  return fails||bad;
}
