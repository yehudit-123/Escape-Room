#include "Arduino.h"
#include <cstdio>
#include <cassert>
void setup(); void loop();
extern int pots[3]; extern uint32_t keys; extern uint8_t wires; extern bool wireEvent, led, imuPresent; extern int16_t accel[3];
static int fails = 0;
static void run(uint32_t ms){ for(uint32_t i=0;i<ms;i++){ fake_ms++; loop(); } }
static void send(const char *s){ for(const char *p=s;*p;p++) Serial.in.push_back(*p); }
static std::string take(){ std::string o = Serial.out; Serial.out.clear(); return o; }
static void expect(const char *name, const std::string &out, const char *must, bool present=true){
  bool ok = (out.find(must) != std::string::npos) == present;
  printf("%s %-48s %s'%s'\n", ok?"PASS":"FAIL", name, present?"":"no ", must);
  if(!ok){ fails++; printf("   got: [%s]\n", out.c_str()); }
}
int main(){
  setup(); std::string o = take();
  expect("boot: READY", o, "READY\n"); expect("boot: pots", o, "P,100,200,300"); expect("boot: wires", o, "W,1,1,1"); expect("boot: state", o, "STATE,IDLE");
  run(50); expect("idle: led blinks on", std::string(led?"on":"off"), "on");
  // T -> PLAYING
  send("T,900\n"); run(5); o = take(); expect("T moves to PLAYING", o, "STATE,PLAYING");
  // heartbeat keeps playing
  for(int i=0;i<3;i++){ run(1000); send("T,899\n"); } run(5); o = take(); expect("heartbeat keeps PLAYING", o, "STATE,IDLE", false);
  // timeout
  run(2600); o = take(); expect("no T for 2.5s -> IDLE", o, "STATE,IDLE");
  send("T,800\n"); run(5); take();
  // keypad: key '5' = row1 col1 -> bit 5
  keys = 1u<<5; run(40); o = take(); expect("key 5 -> K,5", o, "K,5");
  keys = 0; run(40); take();
  // colored button blue = row4 col2 -> bit 18
  keys = 1u<<18; run(40); o = take(); expect("blue button -> B,2", o, "B,2");
  keys = 0; run(40); take();
  // bounce: key held only 10ms -> ignored
  keys = 1u<<0; run(10); keys = 0; run(40); o = take(); expect("10ms glitch ignored", o, "K,1", false);
  // pots
  pots[0] = 102; run(50); o = take(); expect("pot change of 2 ignored", o, "P,", false);
  pots[0] = 600; run(50); o = take(); expect("pot change -> P", o, "P,600,200,300");
  // wire pulled with interrupt
  send("D,1\n"); run(2); take();
  wires = 0b110; wireEvent = true; run(35); o = take(); expect("wire 0 pulled -> W,0,1,1", o, "W,0,1,1"); expect("latency reported", o, "LAT,W,");
  // shake
  accel[2] = 16384*2; run(25); o = take(); expect("shake while PLAYING -> M,1", o, "M,1");
  run(500); o = take(); expect("cooldown: no second M within 2s", o, "M,1", false);
  accel[2] = 16384;
  // UART validation
  send("X\n"); run(2); o = take(); expect("unknown command -> ERR,CMD", o, "ERR,CMD");
  send("T,99999\n"); run(2); o = take(); expect("T too big -> ERR,ARG", o, "ERR,ARG");
  send("L,5\n"); run(2); o = take(); expect("L,5 -> ERR,ARG", o, "ERR,ARG");
  send("T,-3\n"); run(2); o = take(); expect("negative -> ERR,ARG", o, "ERR,ARG");
  send("AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA\n"); run(2); o = take(); expect("too long -> ERR,LEN", o, "ERR,LEN");
  send("?\n"); run(2); o = take(); expect("? -> STATE", o, "STATE,PLAYING");
  send("S\n"); run(2); o = take(); expect("S -> P and W", o, "W,0,1,1");
  // win
  send("L,1\n"); run(2); o = take(); expect("L,1 -> WIN", o, "STATE,WIN"); expect("lamp on", std::string(led?"on":"off"), "on");
  accel[2] = 16384*2; run(30); o = take(); expect("no shake report in WIN", o, "M,1", false); accel[2]=16384;
  send("L,0\n"); run(2); o = take(); expect("L,0 -> IDLE", o, "STATE,IDLE");
  // fault injection
  send("T,500\n"); run(5); take();
  send("F,1\n"); run(100); o = take(); expect("F,1 -> ERR,IMU", o, "ERR,IMU"); expect("-> FAULT", o, "STATE,FAULT");
  keys = 1u<<5; run(40); o = take(); expect("inputs still work in FAULT", o, "K,5"); keys = 0; run(40); take();
  send("F,0\n"); run(1100); o = take(); expect("recovery -> OK,IMU", o, "OK,IMU"); expect("-> IDLE", o, "STATE,IDLE");
  // real disconnect at boot path via imuPresent
  imuPresent = false; run(100); o = take(); expect("sensor unplugged -> FAULT", o, "STATE,FAULT");
  imuPresent = true; run(1100); o = take(); expect("sensor back -> IDLE", o, "STATE,IDLE");
  printf("\n%d failures\n", fails);
  return fails;
}
