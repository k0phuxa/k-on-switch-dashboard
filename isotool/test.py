# Check of maker.py in ordinary Python: python3 test.py ISO OUTDIR [ROMFS]. With ROMFS every made file is compared with the one there.
# Music needs the wasm codec, so it is checked only in the browser. Stickers need libstick (STICKLIB=path, built from parts/stick.cpp).
import sys,os,time,shutil,ctypes
import numpy as np
from PIL import Image
H=os.path.dirname(os.path.abspath(__file__));R=os.path.dirname(H);ISO,O=sys.argv[1:3];ROM=sys.argv[3] if len(sys.argv)>3 else None
PSP=R+'/psp' if os.path.isdir(R+'/psp') else H;S=O+'/src'
if os.path.exists(O):sys.exit('OUTDIR must not exist yet')
os.makedirs(S)
for f in('nnpsp.py','extract.py','uiassets.py','sounds.json','motions.json'):shutil.copy(f'{PSP}/{f}',S)
for f in('st_own.png','st_atlas.json'):shutil.copy(f'{H}/parts/{f}',S)
shutil.copy(R+'/romfs/fonts/BalsamiqSans-Bold.ttf',S);sys.path.insert(0,H);import maker as M
class N:layla=None
lib=os.environ.get('STICKLIB')
if lib:
    L=ctypes.CDLL(lib);L.stick_out.restype=ctypes.POINTER(ctypes.c_uint8);F=ctypes.c_float
    def stick(b,t,g,n,y,p,r,z):
        e=L.stick(b,len(b),t,len(t),g,n.encode(),F(y),F(p),F(r),z);assert not e,(n,e);w,h=L.stick_w(),L.stick_h();return w,h,ctypes.string_at(L.stick_out(),w*h*4)
    N.stick=staticmethod(stick)
M.setup(S,ISO,O+'/out',N)
for n,f in M.STEPS:
    if n=='Stickers' and not lib:continue
    t=time.time();o=sys.stdout;sys.stdout=open(os.devnull,'w')
    try:f()
    finally:sys.stdout=o
    print('%5.1f s  %s'%(time.time()-t,n),flush=True)
if not ROM:sys.exit()
ok=bad=0;made=set()
for d,_,F in os.walk(O+'/out'):
    for f in F:
        p=d+'/'+f;r=os.path.relpath(p,O+'/out');q=ROM+'/'+r;made.add(r)
        if not os.path.exists(q):print('extra',r);continue
        a,b=open(p,'rb').read(),open(q,'rb').read()
        if a==b:ok+=1;continue
        w=''
        if f.endswith(('.png','.jpg')):
            x,y=(np.array(Image.open(z).convert('RGBA')).astype(int) for z in(p,q))
            if x.shape==y.shape:
                e=np.abs(x-y)
                if e.max()==0:ok+=1;continue
                w=f'max {e.max()} mean {e.mean():.3f}'
            else:w=f'{x.shape} {y.shape}'
        elif f.endswith('.wav') and len(a)==len(b):w='max '+str(np.abs(np.frombuffer(a[44:],'<i2').astype(int)-np.frombuffer(b[44:],'<i2')).max())
        bad+=1;print('DIFFERENT',r,len(a),len(b),w)
print('same',ok,'different',bad)
if os.path.exists(H+'/game.txt'):print('in game.txt but not made here:',*sorted(set(open(H+'/game.txt').read().split())-made))
