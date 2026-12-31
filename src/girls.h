#pragma once
#include "gfx.h"
#include "chibi.h"
enum{YUI,MIO,RITSU,MUGI,AZUSA,SAWA,NODOKA,UI,GIRLS};extern const char*const GN[GIRLS];
enum CB{B_ROOT,B_HIPS,B_CHEST,B_RARM,B_RFORE,B_RHAND,B_HEAD,B_LARM,B_LFORE,B_LHAND,B_RUP,B_RLEG,B_RFOOT,B_LUP,B_LLEG,B_LFOOT,B_GAKKI};
static const float CH=1.16f;                                  // height of the figures in the room
struct Pose{V3 pos;float yaw=0,scale=1,lift=0,hy=0,hp=0,sip=0,rx=0,ry=0,leg=0;chibi::Player pl;chibi::Face face;};   // hy/hp head turn in degrees; rx/ry tilt when hanging, leg swings the legs (phase)
extern chibi::File chibiF;
bool girlsLoad();void girlDraw(const M4&vp,V3 eye,int who,const Pose&,Col light,V3 sun,float op=1);
void propDraw(const M4&vp,const char*name,const M4&at,Col light,float op=1);   // an object from the game
const chibi::Model*propModel(const char*);bool propReady(const char*);void propFree(const char*);   // size; is it ready (no: loading in the background); unload
bool propWarm();M4 girlRoot(const Pose&);V3 girlBone(const Pose&,int bone,V3 off={});M4 girlBoneM(const Pose&,int bone);
chibi::Face girlFace(int who,chibi::Eyes,chibi::Mouth,chibi::Brows=chibi::BROWS_NORMAL);
