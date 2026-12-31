#pragma once
#include "gfx.h"
#include <atomic>
#include <mutex>
// Player: album videos, files from the card, music. Opening and unpacking run in their own threads, medOpen returns at once.
struct MTrack{std::string name;};
struct MInfo{bool open=false,video=false,playing=false,ended=false,failed=false,hw=false,loading=false,wait=false;double pos=0,dur=0;int w=0,h=0,rot=0;std::string title,artist,album,err;float level[2]={0,0};
    float speed=1,buf=0;int aud=0,sub=-1;std::vector<MTrack> auds,subs;std::string line;};   // wait: nothing to show yet; buf: how far it has been read, 0..1; sub -1 = off; line: current subtitle
bool medOpen(const std::string&path,int albumIndex=-1);void medClose();void medFree();   // medFree: wait for the threads and release the hardware decoder, before exit
void medUpdate();const MInfo&medInfo();
void medPause(bool);void medSeek(double sec);void medDraw(const M4&m,float x0,float y0,float x1,float y1,float a);void medVolume(float);
void medSpeed(float);void medAudio(int);void medSub(int);
GLuint medPreview(double sec,float*aspect);   // preview frame near this second, 0 if not ready; frames are prepared by a separate thread
void voicePlay(const std::string&path,float pitch=1);   // spoken line: one at a time
bool sfxLoad(int i,const std::string&path,float pitch=1);bool sfxPlay(int i);extern bool sfxOn;
void synSet(uint64_t keys);void synTone(int);   // synthesizer: which of the 37 keys are held; sound 0..3
GLuint medCover();      // track cover, 0 if none
// Menu background: a separate light player with its own volume. At zero volume it stands still and reads nothing
void ambOpen(const std::string&path,double at,bool loop);void ambGain(float v,float sec);double ambPos();int ambLoops();bool ambEnded();bool ambFailed();bool ambQuiet();void ambClose();
// Files: all of this waits for the card, call only from background threads
struct MFile{std::string path;uint64_t size=0;int64_t mt=0;};
void mfWalk(const std::string&dir,const char*exts,int depth,std::vector<MFile>&out);void mfStat(MFile&);std::string mfReal(const std::string&);   // mfReal: on the Mac sdmc:/ is in demo/
struct MTags{std::string title,artist,album;int no=0;double dur=0;std::vector<uint16_t> cov;int cw=0,ch=0;};bool mfTags(const std::string&path,int cover,MTags&);   // cover: side of the cover, 0 = not needed
bool mfFrame(const std::string&path,int album,int W,int H,std::vector<uint8_t>&rgba,int&w,int&h,double*dur);   // a picture or a video frame fitted into W by H
void to565(const uint8_t*rgba,int w,int h,std::vector<uint16_t>&o);GLuint tex565(const uint16_t*,int w,int h,GLuint old=0);
extern std::mutex platAlbM;   // the platform has one album list: reread, open, delete and copy one after another
