// Game menu: a sheet with the cover, a big button and rows. Items: 0 start, 1 favorite, 2 nothing/back, 3 sort, 4 details, 5 delete, 6 first confirmation, 7 second, 8 close another and start, 9 close
static int mApp=0,mBack=0;static float mFav=0;static const float MX=226,MY=66,MW=828,RX=MX+318,RW=MW-318-40;   // mBack: where B returns, 1 = to the main game menu
static bool mPlain(){for(int i:menuId)if(i!=2)return false;return menuId.size()>1;}   // details: only rows and a button below
static bool mAsk(){return !mPlain()&&!menuId.empty()&&menuId[0]==2;}
static void mTit(const string&n,string&a,string&b){a=n;b="";if(textW(F_HAND,42,n)<=RW-56)return;size_t best=0;for(size_t i=0;i<n.size();i++)if(n[i]==' '&&textW(F_HAND,42,n.substr(0,i))<=RW-56)best=i;if(best){a=n.substr(0,best);b=n.substr(best+1);}}
static float mTop(){string a,b;mTit(mTitle.empty()?apps[mApp].name:mTitle,a,b);return MY+(b.empty()?94:138);}
static void mBox(int i,float&y,float&h){bool p=mPlain(),q=mAsk();y=mTop();if(p){h=i+1==(int)menu.size()?60:44;y+=i*44+(i+1==(int)menu.size()?16:0);}else if(q){h=64;y+=18+i*82;}else{h=i?60:66;y+=i?84+(i-1)*62:0;}}
static float mHigh(){float y,h;mBox((int)menu.size()-1,y,h);return std::max(mPlain()||mAsk()?400.f:452.f,y+h+36-MY);}
static int mHit(float x,float y){for(int i=0;i<(int)menu.size();i++){float a,h;mBox(i,a,h);if(x>=RX-10&&x<RX+RW+10&&y>=a-2&&y<a+h+2)return mPlain()&&i+1<(int)menu.size()?-2:i;}if(std::hypot(x-(MX+MW-14),y-(MY+14))<44)return -1;return x>=MX&&x<MX+MW&&y>=MY&&y<MY+mHigh()?-2:-1;}   // -1 outside or the cross, -2 on the sheet
static void menuFill(){App&a=apps[mApp];mTitle="";mBack=0;bool run=platShell().running==a.id&&platShell().running;menu={run?tr("Continue"):tr("Start")};menuId={0};auto M=[](const char*n,int i){menu.push_back(n);menuId.push_back(i);};if(!a.hb){M(tr("Favorite"),1);M(tr("Sort"),3);}M(tr("Details"),4);if(run)M(tr("Close the game"),9);else if(!a.hb)M(tr("Delete the game"),5);}
static void menuOpen(int app){mApp=app;menuI=0;menuFill();mFav=favs[apps[app].id]?1:0;platSound(S_OPEN);setS(SC_MENU);}
static void menuKeep(){App&a=apps[mApp];uint64_t k=a.id;int o=cur;refill();cur=std::min(o,std::max(0,(int)list.size()-1));for(size_t i=0;i<list.size();i++)if(apps[list[i]].id==k)cur=(int)i;}
static void gameMenu(App&a,int id){auto open=[](const string&t,int s){mTitle=t;menuI=s;mBack=1;};
    if(id==0){setS(SC_ROOM);launch(mApp);return;}
    if(id==1){favs[a.id]=!favs[a.id];favSave();menuKeep();return;}
    if(id==8){platCmd(C_CLOSE);launch(mApp);return;}if(id==9){platCmd(C_CLOSE);setS(SC_ROOM);platSound(S_TAPE);note(a.name+tr(" closed"));describe();return;}
    if(id==3){sortM=(sortM+1)%3;platStoreSet("sort",std::to_string(sortM));menuKeep();return;}
    if(id==4&&!a.hb){setS(SC_ROOM);cardOpen(a.id);return;}   /* full game card, sysui.inc */
    if(id==4){AppInfo f;platAppInfo(a,f);menu.clear();menu.push_back(tr("Takes ")+mb(f.sd+f.nand)+(a.hb?"":f.sd&&f.nand?tr(", card and console"):f.sd?tr(" on the card"):tr(" on the console")));if(f.patch||f.dlc)menu.push_back(tr("of which ")+string(f.patch?tr("update ")+mb(f.patch):"")+(f.patch&&f.dlc?", ":"")+(f.dlc?tr("add-ons ")+mb(f.dlc):""));if(!f.ver.empty())menu.push_back(tr("Version ")+f.ver);if(!f.author.empty())menu.push_back(f.author);if(!a.hb)menu.push_back(hm(a.minutes)+(f.launches?tr(", launches ")+std::to_string(f.launches):""));if(a.last>1000000000){time_t t=(time_t)a.last;char b[32];strftime(b,32,"%d.%m.%Y",localtime(&t));menu.push_back(string(tr("Last played "))+b);}menu.push_back(tr("Got it"));menuId.assign(menu.size(),2);open("",(int)menu.size()-1);return;}
    if(id==5){AppInfo f;platAppInfo(a,f);menu={tr("No, keep it"),tr("Delete, free ")+mb(f.sd+f.nand)};menuId={2,6};open(tr("Delete ")+a.name+"?",0);return;}
    if(id==6){menu={tr("No, changed my mind"),tr("Yes, saves will stay")};menuId={2,7};open(tr("Really, really delete?"),0);return;}
    if(id!=7)return;string e=platAppDelete(a);setS(SC_ROOM);if(!e.empty()){platSound(S_EDGE);note(e);return;}int x=mApp;games.erase(std::remove(games.begin(),games.end(),x),games.end());note(a.name+tr(" deleted"));sy.sdTotal=0;syGen++;sysT=-99;platSound(S_TAPE);refill();describe();}
static void menuInput(uint32_t k){int n=(int)menu.size();if(!n||st()<.16f)return;auto back=[]{platSound(S_BACK);if(mBack){int was=mTitle.empty()?4:5;menuFill();menuI=0;for(size_t i=0;i<menuId.size();i++)if(menuId[i]==was)menuI=(int)i;}else{setS(SC_ROOM);describe();}};
    if(tc.up&&!tc.drag&&tc.t0>scrT&&!k){int h=mHit(tc.x,tc.y);if(h==-2)return;if(h==-1){mBack=0;k=B_B;}else{menuI=h;k=B_A;}}
    if(k&(B_UP|B_DOWN)){if(mPlain())platSound(S_EDGE);else{menuI=(menuI+(k&B_UP?n-1:1))%n;platSound(S_FOCUS);}return;}if(k&(B_B|B_PLUS)){if(k&B_PLUS)mBack=0;return back();}if(!(k&B_A))return;int id=menuId[menuI];if(id==2)return back();platSound(id==1||id==3?S_TOGGLE:S_OK);gameMenu(apps[mApp],id);}
static void drawMenuPaper(){if(mApp>=(int)apps.size())return;App&a=apps[mApp];bool p=mPlain(),q=mAsk();float t=st(),k=back(t/.34f),al=clamp01(t*7),H=mHigh(),oy=(1-k)*70;rect(0,0,1280,720,Col(.10f,.02f,.05f,.48f*clamp01(t*5)));static float hh=0;hh=t<.05f?H:hh+(H-hh)*std::min(1.f,dt*16);float Y=MY+oy;uiPanel(MX,Y,MW,hh,UI_PAPER,al);
    // cover on tape, next to it its dessert from the table
    float cx=MX+168,cy=Y+176,S=226;uiPanel(cx-S/2-11,cy-S/2-11,S+22,S+36,UI_CARD,al);img(a.tex?a.tex:tWhite.id,cx-S/2,cy-S/2,S,S,a.tex?Col(1,1,1,al):Col(.9f,.8f,.75f,al));uiTape(cx,cy-S/2-12,112,-.05f,al);
    if(!a.hb&&mApp>=0){Sw&w=sw[cakeOf(mApp)%10];if(w.t.id){float W=w.own?132:112,h=W*w.t.h/w.t.w;img(tBlob.id,cx+S/2-W*.72f,cy+S/2-2,W*1.06f,38,Col(.2f,.05f,.08f,.35f*al));img(w.t.id,cx+S/2-W*.66f,cy+S/2+20-h,W,h,Col(1,1,1,al));}}else uiSticker("gift",cx+S/2-8,cy+S/2-14,92,.12f,al);
    if(favs[a.id])uiSticker("heart",cx-S/2+4,cy-S/2+14,58,-.2f,al);
    {string m=a.hb?tr("App"):hm(a.minutes);text(F_HAND,cx,Y+346,28,Col(0x5C1F2B,al),m,1);if(a.last>1000000000&&hh>400){time_t l=(time_t)a.last;char b[32];strftime(b,32,"%d.%m.%Y",localtime(&l));text(F_UI,cx,Y+376,19,Col(0x5C1F2B,.65f*al),b,1);}}
    if(!p&&!q&&a.minutes>=3000&&hh>440)uiStamp(cx-84,Y+hh-54,74,-.2f,.85f*al);
    if(q)uiSticker("mio",RX+RW-56,Y+hh-84,116,.08f,al);
    string t1,t2;mTit(mTitle.empty()?a.name:mTitle,t1,t2);text(F_HAND,RX,Y+62,42,Col(0xC02C45,al),fit(F_HAND,42,t1,RW-20));if(!t2.empty())text(F_HAND,RX,Y+106,42,Col(0xC02C45,al),fit(F_HAND,42,t2,RW-20));
    mFav+=((favs[a.id]?1:0)-mFav)*std::min(1.f,dt*14);int n=(int)menu.size();for(int i=0;i<n;i++){float y,h;mBox(i,y,h);y+=oy;bool f=i==menuI;int id=menuId[i];
        if(p){if(i+1<n){uiIcon("note",RX+12,y+22,22,Col(0xF08091,al));text(F_UI,RX+34,y+30,22,Col(0x5C1F2B,al),fit(F_UI,22,menu[i],RW-34));}else uiButton(RX,y,RW,h,menu[i],f,false,al);continue;}
        if(q){uiButton(RX,y,RW,h,menu[i],f,id==2,al);continue;}
        if(!i){uiButton(RX,y,RW,h,menu[i],f,true,al);uiIcon("play",RX+46,y+h/2-1,30,Col(1,1,1,al));continue;}
        uiRow(RX-6,y+2,RW+12,h-4,f,al);const char*ic=id==1?"heart":id==3?"sort":id==4?"info":id==5?"trash":"close";uiIcon(ic,RX+24,y+h/2,32,id==5||id==9?Col(0xC02C45,al):Col(0x5C1F2B,al));if(id==1){uiSwitch(RX+RW-92,y+h/2-20,mFav,false,al);}else if(id==4)uiIcon("right",RX+RW-24,y+h/2,26,Col(0x5C1F2B,.55f*al));
        text(F_UI,RX+54,y+h/2+8,24,Col(0x5C1F2B,al),menu[i]);if(id==3)text(F_UI,RX+RW-12,y+h/2+7,20,Col(0xC02C45,al),SM[sortM],2);}
    uiIconBtn(MX+MW-14,Y+14,28,"close",false,false,al);hint({{"A",p?tr("got it"):tr("select")},{"B",mBack?tr("back"):tr("close")}});}
