#!/usr/bin/env python3
# Builds romfs/room.pak: one file that the room reads sequentially at start.
#   python tools/pack.py          rebuild if the sources have changed
#   python tools/pack.py --check  only check (code 1 if out of date)
# Inside: ASTC pictures with ready mip levels, the room with compressed vertices, glyphs of the first screen, the rest in LZ4.
# demo/room-mac.pak: the same, but pictures are unpacked to RGBA (a Mac GPU does not know ASTC).
import sys,os,threading,re,struct,hashlib,subprocess,tempfile
import numpy as np
from PIL import Image
R=os.path.realpath(os.path.join(os.path.dirname(__file__),'..'));ROM=R+'/romfs/';CACHE=R+'/build/pak/';ENC=os.environ.get('ASTCENC',R+'/tools/bin/astcenc');LZ4=os.environ.get('LZ4','lz4')
os.makedirs(CACHE,exist_ok=True)
VER=b'pak5';RAW,ASTC,RGBA=0,1,2;JOBS=os.environ.get('PAK_JOBS','4')
rd=lambda p:open(p,'rb').read()
sha=lambda *a:hashlib.sha1(b'\0'.join(a)).hexdigest()
def order():   # tools/order.txt: "mask name"; bit z = needed in the first frame of zone z
    o=[]
    for l in open(R+'/tools/order.txt'):
        q=l.split()
        if len(q)==2:o.append((int(q[0]),q[1]))
    return o
def cached(key,fn):
    p=CACHE+key
    if os.path.exists(p):return rd(p)
    b=fn();t=p+'.%d'%threading.get_ident();open(t,'wb').write(b);os.rename(t,p);return b
def lz4(b):
    def go():
        with tempfile.TemporaryDirectory() as d:
            open(d+'/a','wb').write(b);subprocess.check_call([LZ4,'-l','-12','-q','-f',d+'/a',d+'/b']);z=rd(d+'/b')
        o=b'';p=4   # legacy lz4 format: 8 MB blocks without an index
        n,=struct.unpack_from('<I',z,p);assert p+4+n==len(z),'block over 8 MB';return z[p+4:]
    return cached('lz-'+sha(VER,b),go) if len(b)<8<<20 else b
def half(a):   # like glGenerateMipmap: 2x2 average, an odd edge is resampled
    h,w=a.shape[:2];H,W=max(1,h//2),max(1,w//2)
    if h%2==0 and w%2==0:return a.reshape(H,2,W,2,-1).mean((1,3))
    def ax(n,m):   # linear sample at the center of the new pixel
        x=(np.arange(m)+.5)*n/m-.5;i=np.floor(x).astype(int);f=x-i;return np.clip(i,0,n-1),np.clip(i+1,0,n-1),f
    y0,y1,fy=ax(h,H);x0,x1,fx=ax(w,W);fy=fy[:,None,None];fx=fx[None,:,None]
    return (a[y0][:,x0]*(1-fx)+a[y0][:,x1]*fx)*(1-fy)+(a[y1][:,x0]*(1-fx)+a[y1][:,x1]*fx)*fy
def chain(a,mip):
    a=a.astype(np.float32);o=[a]
    while mip and max(o[-1].shape[:2])>1:o.append(np.round(half(o[-1])))
    return [np.clip(x+.5,0,255).astype(np.uint8) for x in o]
def astc(img,b,dec=False):
    s=img.tobytes()+repr((img.shape,b)).encode()
    def go():
        with tempfile.TemporaryDirectory() as d:
            Image.fromarray(img).save(d+'/a.png',compress_level=1);subprocess.check_call([ENC,'-cl',d+'/a.png',d+'/a.astc',b,'-thorough','-silent','-j',JOBS]);subprocess.check_call([ENC,'-dl',d+'/a.astc',d+'/b.png','-silent','-j',JOBS])
            return rd(d+'/a.astc')[16:]+np.array(Image.open(d+'/b.png').convert('RGBA')).tobytes()
    z=cached('as-'+sha(VER,s),go);n=img.shape[0]*img.shape[1]*4;return z[:-n],np.frombuffer(z[-n:],np.uint8).reshape(img.shape)
def psnr(a,b):
    a=a.astype(np.float32);b=b.astype(np.float32);A=a[...,3:]/255;e=np.concatenate([(a[...,:3]-b[...,:3])*A,a[...,3:]-b[...,3:]],2)[...,:4 if a[...,3].min()<255 else 3];m=(e*e).mean();return 99 if m==0 else 10*np.log10(65025/m)
def bleed(a):
    f=a.reshape(-1,4);k=np.nonzero((f[1:,3]==0)&(f[:-1,3]!=0))[0]+1;f[k,:3]=f[k-1,:3];return a
def cube(a,S=128):   # sky panorama to six faces, like cubeFaces in gfx.cpp
    h,w=a.shape[:2];y,x=np.mgrid[0:S,0:S];p=2*(x+.5)/S-1;q=2*(y+.5)/S-1;I=np.ones_like(p);o=[]
    for d in ((I,-q,-p),(-I,-q,p),(p,I,q),(p,-I,-q),(p,-q,I),(-p,-q,-I)):
        n=np.sqrt(sum(c*c for c in d));d=[c/n for c in d];U=.5+np.arctan2(d[0],d[1])/(2*np.pi);W=np.arccos(d[2])/np.pi;fx=U*w-.5;fy=W*h-.5;ix=np.floor(fx).astype(int);iy=np.floor(fy).astype(int);fx=(fx-ix)[...,None];fy=(fy-iy)[...,None]
        P=lambda X,Y:a[np.clip(Y,0,h-1),X%w].astype(np.float64);o.append(((P(ix,iy)*(1-fx)+P(ix+1,iy)*fx)*(1-fy)+(P(ix,iy+1)*(1-fx)+P(ix+1,iy+1)*fx)*fy).astype(np.uint8))
    return o
NOMIP={'vst.jpg','knob.png','tape.jpg'}   # loaded without mip levels, as in main.cpp
def want(n):   # required quality, dB
    if n.startswith('lm_'):return 46
    if n.startswith('env_'):return 42
    if n in NOMIP:return 48   # full-screen panels with lettering
    if '/' in n or n.endswith('.png') or n in('htt.jpg','syn.jpg'):return 42
    return 38
def tex(n):
    im=Image.open(ROM+n);al=im.mode=='RGBA' or 'transparency' in im.info;a=np.array(im.convert('RGBA'))
    if al:a=bleed(a.copy())
    env=n.startswith('env_');mip=not(n.startswith('lm_') or n in NOMIP);src=cube(a) if env else [a];L=[chain(f,mip) for f in src]
    T=want(n);best=None
    for b in('8x8','6x6','5x5','4x4'):
        q=min(psnr(f[0],astc(f[0],b)[1]) for f in L)
        if q>=T:best=b;break
    if not best and q>=T-4 and len(L[0][0].tobytes())>300000:best='4x4'   # big and noisy: no visible difference, and three times larger without compression
    h,w=L[0][0].shape[:2];avg=L[0][-1] if mip else chain(a,True)[-1];avg=bytes(avg.reshape(-1,4)[0]);raw=b''.join(l.tobytes() for f in L for l in f)
    if best:
        E=[astc(l,best) for f in L for l in f];d=b''.join(e[0] for e in E);z=lz4(d);bw,bh=map(int,best.split('x'));z=z if len(z)<len(d)*.93 else d;mac=b''.join(e[1].tobytes() for e in E)
        if len(d)<len(lz4(raw)):return dict(n=n,w=w,h=h,fmt=ASTC,lv=len(L[0]),bw=bw,bh=bh,faces=len(L),avg=avg,z=z,u=len(d),mac=mac,q=q,b=best)
    return dict(n=n,w=w,h=h,fmt=RGBA,lv=len(L[0]),bw=1,bh=1,faces=len(L),avg=avg,z=lz4(raw),u=len(raw),mac=raw,q=99,b='rgba')
def planes(a):   # difference of neighbours, then bytes by significance: LZ4 packs it several times better
    a=np.asarray(a);u=a.view('<u%d'%a.itemsize);d=np.diff(u,prepend=u[:1]*0).view('<i%d'%a.itemsize);k=a.itemsize*8-1;d=((d<<1)^(d>>k)).view('<u%d'%a.itemsize);return d.view(np.uint8).reshape(-1,a.itemsize).T.tobytes()
def room():   # room.bin -> RM02: vertex of 28 bytes (position float3, normal s16x4, texture s16x2/8, light u16x2)
    d=rd(ROM+'room.bin');h=struct.unpack_from('<5I',d);p=20;head=d[p:p+88*h[1]+40*h[2]];p+=len(head);v=np.frombuffer(d,'<f4',h[3]*10,p).reshape(-1,10);p+=h[3]*40;ix=np.frombuffer(d,'<u4',h[4],p)
    assert np.abs(v[:,6:8]).max()<8 and v[:,8:].min()>=0 and v[:,8:].max()<=1
    o=[planes(v[:,i].copy()) for i in range(3)]+[planes(np.round(v[:,3+i]*32767).astype('<i2')) for i in range(3)]+[planes(np.round(v[:,6+i]*4096).clip(-32768,32767).astype('<i2')) for i in range(2)]+[planes(np.round(v[:,8+i]*65535).astype('<u2')) for i in range(2)]+[planes(ix)]
    return struct.pack('<5I',0x32304D52,*h[1:])+head+b''.join(o)
def glyphs():
    bk=CACHE+'bake';s=R+'/tools/bake.cpp'
    if not os.path.exists(bk) or os.path.getmtime(bk)<os.path.getmtime(s):subprocess.check_call(['c++','-std=c++17','-O2','-w','-I'+R+'/src',s,'-o',bk])
    t=''.join(rd(R+'/src/'+f).decode('utf8','ignore') for f in sorted(os.listdir(R+'/src')) if not f.startswith('stb_') and f.endswith(('.cpp','.inc','.h')));t=re.sub(r'//.*','',re.sub(r'/\*.*?\*/','',t,flags=re.S))
    jp=''.join(sorted({c for c in t if ord(c)>0x2000 or 0x80<=ord(c)<0x400}));base=''.join(map(chr,range(32,127)))+''.join(map(chr,range(0x410,0x450)))+'Ёё«»—–…№°×·™®©’“”'
    lat=''.join(map(chr,range(0xC0,0x180)));sets=[base+jp+lat,base+jp+lat,base+jp,base+jp,base+jp]
    key='gl-'+sha(VER,rd(s),'\n'.join(sets).encode(),*[rd(ROM+'fonts/'+f) for f in sorted(os.listdir(ROM+'fonts'))])
    return cached(key,lambda:subprocess.run([bk,ROM+'fonts/']+[''.join(dict.fromkeys(x)) for x in sets],stdout=subprocess.PIPE,check=True).stdout)
def raw(n,b):return dict(n=n,w=0,h=0,fmt=RAW,lv=0,bw=0,bh=0,faces=0,avg=b'\0'*4,z=b if len(lz4(b))>len(b)*.93 else lz4(b),u=len(b),mac=b,q=0,b='')
def stamp():
    h=hashlib.sha1(VER)
    for d,_,f in sorted(os.walk(ROM)):
        for x in sorted(f):
            if x!='room.pak' and not x.endswith('.wav') and x!='preload.txt' and x[0]!='.':h.update((d[len(ROM):]+'/'+x).encode()+hashlib.sha1(rd(d+'/'+x)).digest())
    for x in('tools/pack.py','tools/bake.cpp','tools/order.txt'):h.update(rd(R+'/'+x))
    return h.digest()
def main():
    st=stamp()
    if os.path.exists(ROM+'room.pak') and rd(ROM+'room.pak')[12:32]==st:print('room.pak: up to date');return 0
    if '--check' in sys.argv:print('room.pak is out of date: run tools/pack.py');return 1
    allf=sorted(os.path.relpath(d+'/'+x,ROM) for d,_,f in os.walk(ROM) for x in f if x.endswith(('.jpg','.png','.ttf','.bin')) and x!='room.bin');o=[(m,n) for m,n in order() if n in allf or n in('room.v2','glyphs')];have={n for _,n in o};o+=[(0,n) for n in allf if n not in have]
    def job(q):
        m,n=q;e=tex(n) if n.endswith(('.jpg','.png')) else raw(n,room() if n=='room.v2' else glyphs() if n=='glyphs' else rd(ROM+n));e['m']=m;return e
    E=[job(q) for q in o]   # one at a time: astcenc itself takes up to four cores
    def write(p,mac):
        off=(32+88*len(E)+4095)&~4095;hd=[];body=[]
        for e in E:
            b=e['z'];u=e['u'];f=e['fmt'];bw,bh=e['bw'],e['bh']
            if mac and f==ASTC:b,u,f,bw,bh=e['mac'],len(e['mac']),RGBA,1,1
            hd.append(struct.pack('<56s3I2H6BH4s4x',e['n'].encode(),off,len(b),u,e['w'],e['h'],f,e['lv'],bw,bh,e['faces'],0,e['m'],e['avg']));pad=-len(b)%16;body.append(b+b'\0'*pad);off+=len(b)+pad
        h=struct.pack('<4sII20s',b'KPK1',len(E),off,st)+b''.join(hd);h+=b'\0'*(-len(h)%4096);open(p+'.new','wb').write(h+b''.join(body));os.rename(p+'.new',p);return off
    write(R+'/demo/room-mac.pak',True);t=write(ROM+'room.pak',False)
    if '-v' in sys.argv:
        for e in E:print('%5d %-38s %-5s %5.1f dB %9d %9d'%(e['m'],e['n'],e['b'],e['q'],len(e['z']),e['u']))
    print('room.pak: %d entries, %.1f MB'%(len(E),t/1e6));return 0
sys.exit(main())
