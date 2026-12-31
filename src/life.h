#pragma once
#include "girls.h"
// Life of the club: who came, what they do, how they react
void lifeInit();void lifeUpdate(double now,float dt,V3 eye,V3 dir,bool night,bool quiet);
void lifeShadows();void lifeStands(Col light);void lifeDraw(const M4&vp,V3 eye,Col light,V3 sun);void lifeProps(const M4&vp,V3 right,V3 up,Col light);void lifeBubbles(const M4&vp);
bool lifeTap(const M4&vp,float x,float y);bool lifeGreet(V3 eye,V3 dir);     // touch / minus button
float lifeDoor();extern bool lifeNoDoor;bool lifeHolds(int instrument,M4&at);                      // 0 guitar, 1 bass
struct Giant{float k=0,shake=0;V3 hole;float r=0;bool patched=false;V3 cp,ct;float cf=60,cam=0;};extern Giant giant;
struct Ser;void lifeSer(Ser&);   // the whole scene with the girls: pose, path, line
void lifeDebug(const char*);std::string lifeSave();void lifeRestore(const char*);int lifeCount();
void lifeBand(bool on,const char*back="-");void lifeCheer(bool ok);   // concert: everyone to the instruments, then as before
// by hand: hold a finger on a girl and drag her; pat by stroking; room events; carry a thing
bool lifeGrab(const M4&vp,float x,float y);void lifeDrag(const M4&vp,float x,float y);void lifeDrop();
bool lifeStroke(const M4&vp,float x,float y,float dx,float dy);void lifeEvent(const char*name,int v);
bool lifeCarry(int thing,V3 from,V3 to,float yaw);   // call a free girl to move a thing; false = nobody
