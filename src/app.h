#pragma once
#include <Arduino.h>

// Live state shared between the control loop and the web server.
struct Live {
  volatile int bpm = 0;
  volatile bool signal = false;
  volatile int zone = 0;
  volatile int outOn[6] = {-1, -1, -1, -1, -1, -1};  // on/off outputs: 1 on, 0 off, -1 n/a
  volatile bool simEnabled = false;
  volatile int simBpm = 120;
  volatile int testZone = -2;     // -2 none, -1 no-signal palette, 0..5 zone
  volatile int testPlug = -1;     // -1 none, 0 off, 1 on (forces on/off outputs)
  volatile uint32_t testUntil = 0;
  // Demo sweep (see demo.h). The web server sets demoCmd; the control loop acts on it.
  volatile int demoCmd = 0;        // 0 none, 1 start, 2 stop
  volatile int demoHoldSec = 8;    // requested hold per waypoint
  volatile bool demoOn = false;
  volatile int demoStep = 0;
  volatile int demoSteps = 0;
  volatile uint32_t demoElapsedMs = 0;
  volatile uint32_t demoTotalMs = 0;
};
extern Live g_live;

void applyConfig();  // push g_cfg into the trackers, BLE filter and Hue client
