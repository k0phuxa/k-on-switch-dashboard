#pragma once
#include "gfx.h"
// Shared buttons, tabs, switches and frames. One style for the whole room. Screen 1280x720, a = opacity
// A press (a finger or A on the selected one) and the lift of the selected one animate themselves, key = coordinates of the element. Small text from 19, touch targets from 56.
struct Input;struct Ser;
enum UiSkin{UI_PAPER,UI_PINK,UI_DARK,UI_CARD};
void uiPanel(float x,float y,float w,float h,UiSkin s=UI_PAPER,float a=1);
void uiHeader(float x,float y,float w,const std::string&title,const std::string&right="",float a=1);
void uiButton(float x,float y,float w,float h,const std::string&label,bool focus,bool on=false,float a=1);
void uiIconBtn(float cx,float cy,float r,const char*icon,bool focus,bool on=false,float a=1);   // icon: play pause prev next back10 fwd10 shuffle repeat heart list folder grid sort speed sub timer trash copy info close plus minus star home web
// also: heart_o star_o check lock edit note up down left right dpad wifi wifi_off power moon sun gamepad camera volume chat bag
void uiTabs(float x,float y,float w,const std::vector<std::string>&names,int cur,float a=1);     // height 46; number of the tab under a point: uiTabAt
int uiTabAt(float x,float y,float w,const std::vector<std::string>&names,float px,float py);
void uiSwitch(float x,float y,float k,bool focus,float a=1);                                     // 84x40, k 0..1 animated by the caller
void uiSlider(float x,float y,float w,float v,bool focus,float a=1,float buf=-1);                // line at center y, slider
void uiRow(float x,float y,float w,float h,bool focus,float a=1);                                // background of a list row
void uiScroll(float x,float y,float h,float pos,float frac,float a=1);                           // pos 0..1, frac = visible part
void uiSticker(const char*name,float cx,float cy,float size,float rot=0,float a=1);              // picture romfs/ui/st_<name>.png
void uiStick3(const M4&m,const char*name,float cx,float cy,float size,float rot=0,Col c=Col());  // the same sticker in the world
float uiKey(float x,float y,const char*key,float a=1);                                           // icon of a console button, returns the width; y = top, height 26
// ---- extras ----
// Stickers: yui mio ritsu mugi azusa sawako nodoka ui | turtle cake tart choco taiyaki cookies strawberry mug tea milk ice | guitar mustang bass drums keyboard mic amp radio castanets tuner phones cassette
//           note note_blue clef pick lyrics | heart star star_pink medal crown ribbon flower sparkle new gift camera key purse catears monster snowman rabbit. size = width
enum UiMag{MAG_RED,MAG_STEEL,MAG_MINT,MAG_YELLOW};
bool uiReady();                                                                                  // the atlas is in video memory (loads itself in the background on first use)
void uiTick(const Input&,double now,float dt);void uiSer(Ser&);                                  // once per frame before input; goes into the scene snapshot
float uiHintK();                                                                                 // 0..1: are the button hints visible (they fade after 6 s without presses)
void uiIcon(const char*icon,float cx,float cy,float size,Col c=Col(0x5C1F2B),float rot=0);       // one icon in any color
float uiKeyCap(float x,float y,float h,const char*key,float a=1);float uiKeyW(float h,const char*key);   // the same as uiKey at any height; "L R" = two buttons
void uiFocus(float x,float y,float w,float h,float a=1);                                         // stitched frame around the selected card or photo
void uiTag(float x,float y,float w,float h,UiSkin s=UI_PAPER,float a=1);                         // sewn-on tag (PAPER, PINK, DARK), h 36..56
float uiTagText(float x,float y,float h,const std::string&,UiSkin s=UI_PINK,float a=1);          // tag as wide as the word, returns the width
void uiStrip(float x,float y,float w,float h,bool pink=false,float a=1);                         // cloth strip with rounded ends
void uiTorn(float x,float y,float w,float h,float a=1);                                          // torn notebook page, h 40..70
void uiLabel(float x,float y,float w,float h,float tailX,float a=1);                             // label with a tail below; tailX<0 = no tail
void uiTape(float cx,float cy,float w,float rot=0,float a=1);void uiMagnet(float cx,float cy,float r,UiMag m=MAG_RED,float a=1);void uiStamp(float cx,float cy,float size,float rot=0,float a=1);   // tape, magnet, "well done" stamp
void uiBadge(float cx,float cy,const std::string&,float a=1);                                    // red circle with a number
void uiToast(const std::string&,float age,float a=1);                                            // pop-up message, age = seconds since it appeared, lives 3.4
void uiCup(float x,float y,float h,float level,float a=1);                                       // battery cup
void uiCheck(float x,float y,float w,float h,float a=1);                                         // pink checkered cloth
void uiCassette(float cx,float cy,float w,const std::string&label,float turn,float a=1);         // cassette, turn = reel rotation
void uiHintBar(const std::pair<const char*,const char*>*,int n,float a=1);                        // hints at the bottom in one strip
void uiClip(float x,float y,float w,float h);void uiClip();                                      // draw only inside; without numbers = reset
// a question with two answers above everything. Open once; every frame Key in input (0 no, 1 yes, -1 still thinking), Draw in drawing. The safe answer "no" is selected first
void uiDialogOpen(const std::string&title,const std::string&body,const std::string&yes,const std::string&no,const char*sticker="yui",bool danger=false);bool uiDialogOn();int uiDialogKey(uint32_t down);void uiDialogDraw();
// a list scrolled by finger: Touch once per frame, returns the number of the tapped row or -1; y of row i = y - off + i*rh
struct UiList{float off=0,vel=0,want=0;int sel=-1;bool grab=false;};
int uiList(UiList&,float x,float y,float w,float h,float rh,int n,int sel,float dt);             // sel = selected with buttons: the list scrolls to it
