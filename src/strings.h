#pragma once
#include <cstdint>
// Live instruments: plucked strings (guitar 0..5, bass 6..9) and percussion. Real recordings, see tools/smp.py
enum Drum{D_KICK,D_SNARE,D_TOM1,D_TOM2,D_FLOOR,D_HAT,D_OPEN,D_CRASH,D_RIDE,D_STICK,D_METRO,D_NUM};
void strPluck(int string,float freq,float vel,bool muted=false);void strDamp(int string=-1);   // -1: all
void strDrive(float k);                 // 0 clean sound, 1 overdrive
void drumHit(Drum,float vel,int wait=0);   // wait: after how many samples at 48 kHz
float strLevel(int string);             // string vibration for drawing, 0..1
void instrMix(int16_t*o,int n);         // 48 kHz stereo, from the audio thread
void instrLoad(char kind);bool instrReady(char kind);void instrStop();   // g guitar, b bass, d drums: read by a separate thread at the first visit
