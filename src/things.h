#pragma once
#include "gfx.h"
// Things of the club: what there is, where it stands, what can be done with it
struct Ser;
void thingsInit();void thingsUpdate(double now,float dt,V3 eye,V3 dir,float tod);
void thingsDraw(const M4&vp,V3 eye,Col light);                 // 3D ones, together with the girls (propDraw)
void thingsProps(const M4&vp,V3 right,V3 up,Col light);        // flat ones and particles, after the room
void things2D(const M4&vp);                                    // labels and frames on top
bool thingsTap(const M4&vp,float x,float y);                   // short touch: the thing reacted
bool thingsGrab(const M4&vp,float x,float y);void thingsDrag(const M4&vp,float x,float y);void thingsDrop();   // held, dragged, released
bool thingsKey(uint32_t&down);                                // buttons while arranging or the box is open; true = handled
bool thingsBusy();void thingsOpen();                           // arranging is on the screen; open it
void thingsEvent(const char*name,int v);void thingsSer(Ser&);
int thingsObst(const V3**out);                                 // x,y and the radius in z: the girls walk around
// moving by the girls: a thing is lifted, held, put down
bool thingLift(int id);void thingAt(int id,const M4&);void thingPut(int id,V3 p,float yaw);
