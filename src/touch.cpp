#include "touch.h"
#include <cmath>
Touch tc;
void touchUpdate(const Input&in,double now,float dt){static double lt=-9;static float lx=0,ly=0;Touch&t=tc;t.down=t.up=t.tap=t.dbl=t.hold=false;t.dx=t.dy=0;t.n=in.tn;
    if(in.tn>0){float x=in.t[0].x,y=in.t[0].y;if(!t.on){t=Touch();t.on=t.down=true;t.n=in.tn;t.x=t.x0=x;t.y=t.y0=y;t.t0=now;}
        else{t.dx=x-t.x;t.dy=y-t.y;t.x=x;t.y=y;float k=dt>0?std::min(1.f,dt*18):0;if(dt>0){t.vx+=(t.dx/dt-t.vx)*k;t.vy+=(t.dy/dt-t.vy)*k;}if(!t.held&&!t.drag&&std::hypot(x-t.x0,y-t.y0)>14)t.drag=true;if(!t.held&&!t.drag&&now-t.t0>.32)t.hold=t.held=true;}}
    else if(t.on){t.on=false;t.up=true;if(!t.drag&&!t.held){t.tap=true;t.dbl=now-lt<.38&&std::hypot(t.x-lx,t.y-ly)<60;lt=t.dbl?-9:now;lx=t.x;ly=t.y;}}
    else{t.drag=t.held=false;t.vx=t.vy=0;}}
