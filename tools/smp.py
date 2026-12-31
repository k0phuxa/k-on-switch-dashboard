# Live recordings of instruments -> romfs/instr/{g,b,d}.smp. Run: python3 tools/smp.py [raw folder]
# Source: Karoryfer Samples (CC0): black-and-green-guitars, black-and-blue-basses, big-rusty-drums, github.com/sfzinstruments
# File: "KSMP", u32 n; n x {u8 what (MIDI note or drum), u8 layer, u8 variant, u8 0, u32 start, u32 length, f32 frequency}; i16 mono 44100
import sys,os,re,glob,subprocess,struct
from concurrent.futures import ThreadPoolExecutor
import numpy as np
RAW=sys.argv[1] if len(sys.argv)>1 else 'build/smp/raw';OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../romfs/instr');SR=44100
N=['c','db','d','eb','e','f','gb','g','ab','a','bb','b']
def load(p):return np.frombuffer(subprocess.run(['/opt/local/bin/ffmpeg','-loglevel','error','-i',p,'-ac','1','-ar',str(SR),'-f','f32le','-'],capture_output=True).stdout,np.float32).astype(np.float64)
def cut(x,sec,fade,pre=.0015):
    a=np.abs(x);on=int(np.argmax(a>a.max()*.04));x=x[max(0,on-int(pre*SR)):][:int(sec*SR)].copy();n=min(len(x),int(fade*SR));x[-n:]*=np.cos(np.linspace(0,np.pi/2,n))**2;k=int(pre*SR*.7);x[:k]*=np.linspace(0,1,k);return x
def pitch(x,f0):   # frequency by autocorrelation near the expected one
    y=x[int(.25*SR):int(1.25*SR)];y=y-y.mean();F=np.fft.rfft(y,2**18);r=np.fft.irfft(np.abs(F)**2)[:4000];m=8;L=SR/f0*m   # eight periods: more exact
    a,b=int(L*.97),int(L*1.03)+2
    if b>=len(r):m=2;L=SR/f0*m;a,b=int(L*.97),int(L*1.03)+2
    i=a+int(np.argmax(r[a:b]));p,q,s=r[i-1],r[i],r[i+1];d=(p-s)/(2*(p-2*q+s)) if p-2*q+s else 0;return SR*m/(i+d)
def note(p):
    m=re.search(r'_([a-g]b?)(\d)_(mf|f)_rr(\d)',p);return N.index(m[1])+12*int(m[2]),0 if m[3]=='mf' else 1,int(m[4])-1
def strings(k,sec):
    def one(p):
        m,v,r=note(p);x=load(p);f0=440*2**((m-69)/12);f=pitch(x,f0);x=cut(x,sec,.8);x-=np.convolve(x,np.ones(2205)/2205,'same') if k=='b' and 0 else 0;return m,v,r,f,x/np.abs(x).max()*.92,1200*np.log2(f/f0)
    return list(ThreadPoolExecutor(6).map(one,sorted(glob.glob(f'{RAW}/{k}/*.wav'))))
# drum: folder, microphone weights, length, decay
D=[('kick_24__kick',{'kick':1,'oh':.35},.75,.3),('snare_14__center',{'top':.8,'btm':.35,'oh':.9},.7,.35),('tom_14__center',{'cl':1,'oh':.6},1.1,.5),('tom_15__center',{'cl':1,'oh':.6},1.2,.5),('tom_18__center',{'cl':1,'oh':.6},1.4,.6),('hihat_14__tc',{'cl':.6,'oh':1},.35,.15),('hihat_14__open',{'cl':.6,'oh':1},1.8,.9),('crash_17__cr',{'cl':.5,'oh':1},3.4,1.8),('ride_22__rd',{'cl':.7,'oh':1},2.8,1.5),('snare_14__sidestick',{'top':1,'oh':.6},.3,.15)]
def drums():
    R=[]
    for d,(k,w,sec,fade) in enumerate(D):
        mics=list(w);fs=sorted(glob.glob(f'{RAW}/d/{k}__{mics[0]}__*'));vl=sorted({int(re.search(r'vl(\d+)',f)[1]) for f in fs})
        def one(f):
            v=vl.index(int(re.search(r'vl(\d+)',f)[1]));r=int(re.search(r'rr(\d+)',f)[1])-1;S=[load(f.replace(f'__{mics[0]}__',f'__{c}__'))*w[c] for c in mics];n=max(map(len,S));x=sum(np.pad(s,(0,n-len(s))) for s in S);x=cut(x,sec,fade);return d,v,r,0.,x/np.abs(x).max()*.92,0
        R+=list(ThreadPoolExecutor(6).map(one,fs))
    # Wittner wind-up metronome: freesound.org/s/607216, jonopodmore, CC0; four neighbouring clicks, tick and tock alternate
    x=load(f'{RAW}/m/607216.ogg');e=np.abs(x);on=[];i=int(2*44100)
    while len(on)<4:
        j=i+int(np.argmax(e[i:i+1000]>e.max()*.25))
        if e[j]>e.max()*.25:on.append(j);i=j+int(.4*44100)
        else:i+=1000
    for r,j in enumerate(on):y=x[j-60:j+int(.36*44100)].astype(float).copy();y[:40]*=np.linspace(0,1,40);n=int(.12*44100);y[-n:]*=np.linspace(1,0,n)**2;R.append((10,1,r,0.,y/np.abs(y).max()*.92,0))
    return R
os.makedirs(OUT,exist_ok=True)
for name,R in(('g',strings('g',3.2)),('b',strings('b',3.4)),('d',drums())):
    R.sort(key=lambda r:r[:3]);off=0;h=b'KSMP'+struct.pack('<I',len(R));b=b''
    for m,v,r,f,x,c in R:h+=struct.pack('<BBBBIIf',m,v,r,0,off,len(x),f);off+=len(x);b+=(np.clip(x+np.random.uniform(-.5,.5,len(x))/32768,-1,1)*32767).astype('<i2').tobytes()
    open(f'{OUT}/{name}.smp','wb').write(h+b);print(name,len(R),'entries',round(len(h+b)/1e6,1),'MB; tuning, cents:',' '.join(f'{r[0]}:{r[5]:+.0f}' for r in R if r[1]==1 and r[2]==0) if name!='d' else '')
