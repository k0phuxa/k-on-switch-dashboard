#pragma once
#include "plat.h"
// One finger resolved into gestures. Updated once per frame before input. Screen coordinates 1280x720.
struct Touch{bool on=false,down=false,up=false;      // finger on the screen / just put down / just lifted
    bool tap=false,dbl=false,hold=false,drag=false;   // tap (on release) / second tap in a row / held in place longer than .32 s (one frame) / already moving
    bool held=false;                                  // the hold has fired and the finger is still down
    float x=0,y=0,x0=0,y0=0,dx=0,dy=0,vx=0,vy=0;double t0=0;int n=0;};   // where, where it began, movement per frame, speed (px/s), how many fingers
extern Touch tc;void touchUpdate(const Input&,double now,float dt);
inline bool inBox(float x,float y,float w,float h){return tc.x>=x&&tc.x<x+w&&tc.y>=y&&tc.y<y+h;}
