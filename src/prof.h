// Frame profile: where the time went. On the console only sections and counters, on the Mac also scenarios, allocations and GPU queries.
#pragma once
#include <cstdint>
enum ProfS{PS_IN,PS_TICK,PS_LOGIC,PS_LIFE,PS_ROOM,PS_3D,PS_2D,PS_SWAP,PS_N};
struct ProfC{uint32_t draws=0,verts=0,binds=0,glyphs=0,bytes=0,allocs=0,muted=0;};extern ProfC profC;
double profNow();                      // seconds, real time even while recording video
void profMark(ProfS);                  // finish the current section and start this one
void profNote(const char*);            // what was special in the frame: goes to the log if the frame turns out to be the worst
void profFrame(double budgetMs);       // end of the frame; a line in the log every 10 seconds
void profScene(const char*);           // Mac: a new scenario in --run, token =name
extern int profOn;                     // Mac, --set prof=1 times, 2 filled pixels, 3 GPU time
// Background queue: one thread, work in order. Everything that waits for the card or console services goes here.
#include <functional>
void bgRun(std::function<void()>);     // after bgStop it runs in place
void bgDrain();                        // wait for everything in the queue
void bgStop();                         // wait and close the thread
extern bool bgLive;                    // from the first live frame the log and settings are written in the background, before it at once
