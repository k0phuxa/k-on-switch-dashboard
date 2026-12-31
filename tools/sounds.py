# Short sounds of the room: modal synthesis of china, wood and strings. No samples.
import numpy as np,wave,os
R=48000;O=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../romfs/snd/');rg=np.random.default_rng(39)
def T(d):return np.arange(int(R*d))/R
def modal(d,f0,ms,atk=.0008):                       # ms: (ratio, volume, decay)
    t=T(d);y=sum(a*np.sin(2*np.pi*f0*r*t+rg.uniform(0,.6))*np.exp(-t/k) for r,a,k in ms);return y*np.minimum(1,t/atk)
def band(d,lo,hi):
    n=int(R*d);F=np.fft.rfft(rg.normal(size=n));f=np.fft.rfftfreq(n,1/R);F*=np.exp(-(np.maximum(0,lo-f)/(lo*.3))**2-(np.maximum(0,f-hi)/(hi*.3))**2);y=np.fft.irfft(F,n);return y/np.abs(y).max()
def pluck(d,f,br=.5,k=.995):
    n=int(R*d);p=int(R/f);b=np.convolve(rg.uniform(-1,1,p),np.ones(3)/3,'same');y=np.empty(n)
    for i in range(n):
        y[i]=b[i%p];b[i%p]=k*((1-br)*b[i%p]+br*b[(i+1)%p])
    return y/np.abs(y).max()
def mix(d,*p):
    y=np.zeros(int(R*d))
    for at,g,x in p:
        i=int(at*R);n=min(len(x),len(y)-i);y[i:i+n]+=g*x[:n]
    return y
CUP=[(1,1,.05),(2.32,.55,.035),(3.85,.35,.02),(5.6,.18,.012)];WOOD=[(1,1,.022),(2.7,.4,.012),(4.9,.2,.006)]
S={
'focus':(.13,mix(.12,(0,1,modal(.12,2350,CUP)),(0,.08,band(.006,3000,9000)))),
'ok':(.20,mix(.26,(0,1,modal(.2,1568,CUP)),(.055,.9,modal(.2,2093,[(r,a,k*1.5) for r,a,k in CUP])))),
'back':(.18,mix(.2,(0,1,modal(.2,1397,CUP)),(.05,.8,modal(.15,1046,CUP)),(.05,.5,modal(.1,300,WOOD)))),
'zone':(.10,band(.42,350,1500)*np.sin(np.pi*np.linspace(0,1,int(R*.42)))**2*np.linspace(1,.6,int(R*.42))),
'edge':(.17,mix(.14,(0,1,pluck(.14,196,.5,.97)*np.exp(-T(.14)/.025)),(0,.4,modal(.1,180,WOOD)))),
'open':(.16,mix(.24,(0,.7,modal(.1,420,WOOD)),(.05,.8,modal(.19,1760,CUP)))),
'toggle':(.17,mix(.09,(0,.8,modal(.05,1900,WOOD)),(.028,1,modal(.06,1250,WOOD)),(0,.15,band(.004,2000,8000)))),
'knob':(.09,mix(.05,(0,1,modal(.05,2600,WOOD)))),
'game':(.25,mix(1.25,(0,.6,modal(.2,2600,CUP)),*[(.10+i*.045,.55,pluck(1.05,f,.45,.997)*np.exp(-T(1.05)/.38)) for i,f in enumerate((329.6,415.3,493.9,659.3))])),
'step':(.05,mix(.07,(0,1,modal(.07,210,WOOD)),(0,.3,band(.02,400,1600)*np.exp(-T(.02)/.006)))),
'pop':(.16,(lambda t:np.sin(2*np.pi*(500*t+1400*t*t))*np.exp(-t/.035))(T(.12))),
'grow':(.24,(lambda t:np.sin(2*np.pi*np.cumsum(170*2**(t*1.9))/R)*(1+.25*np.sin(2*np.pi*13*t))*np.minimum(1,t/.05)*np.minimum(1,(1.05-t)/.12))(T(1.05))),
'crash':(.32,mix(.95,(0,1,band(.95,60,500)*np.exp(-T(.95)/.16)),*[(rg.uniform(.02,.6),rg.uniform(.1,.35),modal(.12,rg.uniform(250,900),WOOD)) for _ in range(16)])),
'shrink':(.18,(lambda t:np.sin(2*np.pi*np.cumsum(620*2**(-t*3.2))/R)*np.minimum(1,t/.02)*np.minimum(1,(.55-t)/.1))(T(.55))),
'shutter':(.18,mix(.13,(0,1,band(.018,1200,6000)*np.exp(-T(.018)/.005)),(.065,.7,band(.022,900,4500)*np.exp(-T(.022)/.007)))),
'tape':(.20,mix(.2,(0,1,modal(.1,700,WOOD)),(.075,.8,modal(.1,420,WOOD)),(.075,.2,band(.015,1500,5000)))),
}
for n,(pk,y) in S.items():
    y=np.asarray(y,float);k=int(.004*R);y[-k:]*=np.linspace(1,0,k);y=y/np.abs(y).max()*pk
    with wave.open(O+n+'.wav','wb') as w: w.setnchannels(1);w.setsampwidth(2);w.setframerate(R);w.writeframes((y*32767).astype('<i2').tobytes())
    print(f'{n:8s}{len(y)/R*1000:6.0f} ms  peak {20*np.log10(pk):.0f} dB')
