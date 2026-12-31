// Background music of the menu: what the synthesizer needs. The work itself is in bgmrun.inc (included by music.inc)
static float bgmVol=.5f;static int bgmSrc=0;static const char*BGMS[]={"tunes from the game","own folder","silence"};
static void bgmStart();static void bgmTick();static void bgmLeave();static void bgmSet(int src,float vol);static void bgmSer(Ser&);   // Set saves by itself
