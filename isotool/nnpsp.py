# Readers for the PSP game's files: ISO9660, CRI CPK (CRILAYLA), FMDX bundles, Sega NN objects/motions, UVR textures, VAG audio.
# Own code; only numpy is needed. The ISO is opened read-only.
import struct,os
import numpy as np

class Iso:
    def __init__(s,p):
        s.f=open(p,'rb');s.f.seek(16*2048);v=s.f.read(2048);assert v[1:6]==b'CD001';r=v[156:190];s.files={}
        s._walk(*struct.unpack('<I4xI',r[2:14]),'')
    def _walk(s,l,n,p):
        s.f.seek(l*2048);d=s.f.read(n);o=0
        while o<len(d):
            k=d[o]
            if k==0: o=(o//2048+1)*2048;continue
            L,N=struct.unpack('<I4xI',d[o+2:o+14]);nm=d[o+33:o+33+d[o+32]]
            if nm not in(b'\0',b'\1'):
                q=p+'/'+nm.decode('latin1').split(';')[0]
                if d[o+25]&2: s._walk(L,N,q)
                else: s.files[q]=(L*2048,N)
            o+=k
    def read(s,q,off=0,n=None): L,N=s.files[q];s.f.seek(L+off);return s.f.read(min(N-off,n if n else N))

def _utf(d):
    if d[:4]!=b'@UTF':
        o=bytearray(d);m=0x655f
        for i in range(len(o)): o[i]^=m&255;m=(m*0x4115)&0xffffffff
        d=bytes(o)
    assert d[:4]==b'@UTF';b=d[8:];_,ro,so,do,no,nc,rl,nr=struct.unpack('>HHIIIHHI',b[:24])
    S=lambda o:b[so+o:b.index(b'\0',so+o)].decode('utf8','replace')
    F={0:'B',1:'b',2:'H',3:'h',4:'I',5:'i',6:'Q',7:'q',8:'f',9:'d',10:'I',11:'II'}
    def val(t,p):
        f='>'+F[t];v=struct.unpack_from(f,b,p);n=struct.calcsize(f);return (S(v[0]) if t==10 else (do+v[0],v[1]) if t==11 else v[0]),n
    p=24;C=[];R=[]
    for _ in range(nc):
        fl=b[p];nm=S(struct.unpack_from('>I',b,p+1)[0]);p+=5;c=None
        if fl>>4==3: c,n=val(fl&15,p);p+=n
        C.append((nm,fl>>4,fl&15,c))
    for r in range(nr):
        p=ro+r*rl;e={}
        for nm,s,t,c in C:
            if s==5: e[nm],n=val(t,p);p+=n
            else: e[nm]=c
        R.append(e)
    return R

_lib=None
def _fast():
    global _lib
    if _lib is None:
        _lib=False
        try:
            import ctypes,subprocess,tempfile
            o=tempfile.mkdtemp()+'/crilayla.so';subprocess.run(['cc','-O2','-shared','-fPIC','-o',o,os.path.dirname(os.path.abspath(__file__))+'/tools/crilayla.c'],check=True,capture_output=True)
            _lib=ctypes.CDLL(o).layla;_lib.argtypes=[ctypes.c_char_p,ctypes.c_long,ctypes.c_char_p,ctypes.c_long]
        except Exception: pass
    return _lib
def crilayla(d):
    if d[:8]!=b'CRILAYLA': return d
    us,ho=struct.unpack('<II',d[8:16]);f=_fast()
    if f:
        import ctypes;o=ctypes.create_string_buffer(us)
        if f(d[16:16+ho],ho,o,us)==0: return d[16+ho:16+ho+256]+o.raw
    src=d[16:16+ho];out=bytearray(us);w=us-1;ip=len(src)-1;bp=bl=0
    def g(n):
        nonlocal ip,bp,bl
        while bl<n: bp=(bp<<8)|src[ip];ip-=1;bl+=8
        bl-=n;v=bp>>bl;bp&=(1<<bl)-1;return v
    while w>=0:
        if g(1):
            o=g(13)+3;n=3
            for q in (2,3,5,8):
                t=g(q);n+=t
                if t!=(1<<q)-1: break
            else:
                while True:
                    t=g(8);n+=t
                    if t!=255: break
            for _ in range(min(n,w+1)): out[w]=out[w+o];w-=1
        else: out[w]=g(8);w-=1
    return d[16+ho:16+ho+256]+bytes(out)

class Cpk:
    def __init__(s,iso,q):
        s.i=iso;s.q=q;rd=lambda o:iso.read(q,o+16,struct.unpack('<Q',iso.read(q,o+8,8))[0])
        h=_utf(rd(0))[0];s.f={};base=min(h['ContentOffset'],h['TocOffset'])
        for e in _utf(rd(h['TocOffset'])): s.f[((e.get('DirName')or'')+'/'+e['FileName']).lstrip('/')]=(base+e['FileOffset'],e['FileSize'])
    def get(s,n): return crilayla(s.i.read(s.q,*s.f[n]))

def fmdx(d):
    """bundle -> {path without PSP_GAME/USRDIR/: bytes}"""
    assert d[:4]==b'FMDX';r={}
    for k in range(struct.unpack_from('<I',d,8)[0]):
        o=0x54+k*0x90;of,sz=struct.unpack_from('<II',d,o+0x80);r[d[o:o+0x80].split(b'\0')[0].decode('latin1').replace('PSP_GAME/USRDIR/','')]=d[of:of+sz]
    return r

# ---- Sega NN chunks
class NN:
    def __init__(s,d):
        s.d=d;s.b=struct.unpack_from('<I',d,12)[0];s.c={};o=0
        while o+8<=len(d):
            t=d[o:o+4].decode('latin1');n=struct.unpack_from('<I',d,o+4)[0];s.c.setdefault(t,o);o+=8+n
            if t=='NEND':break
    def r(s,f,p): v=struct.unpack_from('<'+f,s.d,s.b+p);return v if len(v)>1 else v[0]
    def st(s,p): p+=s.b;return s.d[p:s.d.index(b'\0',p)].decode('latin1')
    def head(s,t): return s.r('I',s.c[t]+8-s.b)

def node_names(d):
    n=NN(d);h=n.head('NUNN');k,q=n.r('II',h+4);return {n.r('I',q+8*i):n.st(n.r('I',q+8*i+4)) for i in range(k)}

def euler(r):
    """BAMS x,y,z -> 3x3, R = Rz*Ry*Rx (column vectors)"""
    a=np.asarray(r,float)*np.pi/32768;(a0,b0,c0),(a1,b1,c1)=np.cos(a),np.sin(a)
    X=np.array([[1,0,0],[0,a0,-a1],[0,a1,a0]]);Y=np.array([[b0,0,b1],[0,1,0],[-b1,0,b0]]);Z=np.array([[c0,-c1,0],[c1,c0,0],[0,0,1]]);return Z@Y@X

def _c16(f,v):
    v=v.astype(int);x=lambda s,b:(v>>s&(1<<b)-1)*255//((1<<b)-1)
    if f==0: r=x(0,5),x(5,5),x(10,5),x(15,1)
    elif f==2: r=x(0,4),x(4,4),x(8,4),x(12,4)
    else: r=x(0,5),x(5,6),x(11,5),0*v+255
    return np.stack(r,-1).astype(np.uint8)

class Obj:
    """nodes: list(name,parent,t,r(BAMS),scale,L,W); meshes: list(node,material,pos,uv,col,weights[(node,w)..],tris); textures"""
    def __init__(s,d,una=None):
        n=NN(d);nm=node_names(una) if una else {};h=n.r('4f13I',n.head('NUOB'));nmat,pmat,nv,pv,_,_,nn,_,pn,_,ns,ps,_=h[4:];s.nodes=[];m2n={}
        for i in range(nn):
            q=pn+0x90*i;ty,mt,p,_,_=n.r('I4h',q);t=n.r('3f',q+12);r=n.r('3i',q+24);sc=n.r('3f',q+36);L=np.eye(4);L[:3,:3]=euler(r)*np.array(sc);L[:3,3]=t
            s.nodes.append(dict(name=nm.get(i,f'node{i}'),parent=p,t=t,r=r,s=sc,L=L,W=L if p<0 else s.nodes[p]['W']@L,type=ty))
            if mt>=0: m2n[mt]=i
        tl=n.head('NUTL') if 'NUTL' in n.c else None
        s.textures=[n.st(n.r('I',n.r('I',tl+4)+20*i+4)) for i in range(n.r('I',tl))] if tl is not None else []
        sub=[];s.meshes=[]
        for i in range(ns):
            ty,k,q,a,b=n.r('5I',ps+20*i);tm=[n.r('I',b+4*j) for j in range(a)]
            for j in range(k): z=q+0x24*j;sub.append((ty,tm)+n.r('IiIII',z+16))
        s.mats=[]
        for i in range(nmat):
            q=n.r('I',pmat+8*i+4);s.mats.append(dict(tex=n.r('I',q+0xBC),raw=n.d[n.b+q:n.b+q+0xe0]))
        VL=[]
        for i in range(nv):
            q=n.r('I',pv+8*i+4);vt,=struct.unpack_from('<I',n.d,n.b+q+4);stride,nst=n.r('2B',q+13);pst,pd,pp,npal,cnt=n.r('5I',q+16)
            tc,cf,nf,pf,wf,wn=vt&3,vt>>2&7,vt>>5&3,vt>>7&3,vt>>9&3,(vt>>14&7)+1;o=0;sz={1:1,2:2,3:4};V={}
            raw=np.frombuffer(n.d,np.uint8,stride*cnt,n.b+pd).reshape(cnt,stride)
            def comp(k,sz1,sg):
                nonlocal o
                o=(o+sz1-1)//sz1*sz1;ty={(1,0):'u1',(1,1):'i1',(2,0):'<u2',(2,1):'<i2',(4,0):'<f4',(4,1):'<f4'}[sz1,sg];a=raw[:,o:o+k*sz1].copy().view(ty).reshape(cnt,k);o+=k*sz1
                return a.astype(np.float64)/{1:128.,2:32768.,4:1.}[sz1]
            V['w']=comp(wn,sz[wf],0) if wf else None
            V['uv']=comp(2,sz[tc],0) if tc else np.zeros((cnt,2))
            V['c']=None
            if cf==7: o=(o+3)//4*4;V['c']=raw[:,o:o+4].copy();o+=4
            elif cf: o=(o+1)//2*2;V['c']=_c16({4:1,5:0,6:2}[cf],raw[:,o:o+2].copy().view('<u2')[:,0]);o+=2
            V['n']=comp(3,sz[nf],1) if nf else None
            V['p']=comp(3,sz[pf],1);V['pal']=[m2n[n.r('I',pp+4*j)] for j in range(npal)];V['vt']=vt
            tri=[];b=0
            for j in range(nst):
                c=n.r('I',pst+4*j)
                for k in range(b,b+c-2):
                    t=(k,k+1,k+2) if (k-b)%2==0 else (k+1,k,k+2)
                    if len({V['p'][x].tobytes() for x in t})==3: tri.append(t)
                b+=c
            V['tri']=np.array(tri,int).reshape(-1,3);VL.append(V)
        for ty,tm,nd,mx,ma,vl,pl in sub:
            V=VL[vl];M=dict(V,node=nd,mat=ma,type=ty,tex=tm[s.mats[ma]['tex']] if s.mats[ma]['tex']<len(tm) else -1);s.meshes.append(M)

class Motion:
    """tracks[node][kind] = (keys, values); kind 'tx ty tz rx ry rz' ; rotations BAMS"""
    K={0x100:'tx',0x200:'ty',0x400:'tz',0x800:'rx',0x1000:'ry',0x2000:'rz',0x8000:'sx',0x10000:'sy',0x20000:'sz'}
    def __init__(s,d):
        n=NN(d);h=n.head([c for c in n.c if c in('NUMO','NUMM','NUML','NUMC')][0]);_,s.a,s.e,k,q,s.fps=n.r('IffIIf',h);s.tracks={};s.other=[]
        for i in range(k):
            ty,ip,nd,a,b,ka,kb,c,sz,p=n.r('IIiffffIII',q+40*i);kd=s.K.get(ty&0x3ff00)
            if kd is None or sz not in(4,8): s.other.append((hex(ty),hex(ip),nd,c,sz,n.d[n.b+p:n.b+p+c*sz]));continue
            v=np.array(struct.unpack_from('<'+('ff' if sz==8 else 'hh')*c,n.d,n.b+p),float).reshape(-1,2)
            if sz==4: v[:,1]=np.degrees(np.unwrap(np.radians(v[:,1]*180/32768)))*32768/180
            s.tracks.setdefault(nd,{})[kd]=(v[:,0],v[:,1])
    def frames(s): return int(round(s.e-s.a))+1
    def ev(s,nd,kd,f,df): 
        t=s.tracks.get(nd,{}).get(kd);return df if t is None else float(np.interp(f,*t))

def uvr(b):
    o=b.index(b'UVRT');pf,df=b[o+8],b[o+9];w,h=struct.unpack_from('<HH',b,o+12)
    if pf==10:   # DXT1, PSP order: 32 index bits, then two colours with red in the high bits (unlike the palettes)
        k=np.frombuffer(b,'<u4,<u2,<u2',w*h//16,o+16);c0,c1=k['f1'],k['f2'];a,z=(_c16(1,x)[:,[2,1,0,3]].astype(int) for x in(c0,c1));f=(c0>c1)[:,None]
        P=np.stack([a,z,np.where(f,(2*a+z)//3,(a+z)//2),np.where(f,(a+2*z)//3,0)],1).astype(np.uint8);i=k['f0'][:,None]>>(2*np.arange(16,dtype=np.uint32))&3
        return P[np.arange(len(P))[:,None],i].reshape(h//4,w//4,4,4,4).swapaxes(1,2).reshape(h,w,4)
    if df&15 in(0,1,2,3):   # direct colour: 16-bit, or 32-bit when the pixel format is 3
        z=4 if pf==3 else 2;a=np.frombuffer(b,np.uint8,w*h*z,o+16)
        if df&0x80 and w*z>=16: a=a.reshape(h//8,w*z//16,8,16).swapaxes(1,2)
        a=a.reshape(h,w*z);return a.reshape(h,w,4).copy() if z==4 else _c16(pf,a.copy().view('<u2').reshape(h,w))
    bits=4 if df&15 in(6,8) else 8;n=1<<bits;p=o+16
    if pf==3: pal=np.frombuffer(b,np.uint8,4*n,p).reshape(-1,4);p+=4*n
    else: pal=_c16(pf,np.frombuffer(b,'<u2',n,p));p+=2*n
    a=np.frombuffer(b,np.uint8,w*h*bits//8,p);rb=w*bits//8
    if df&0x80 and rb>=16: a=a.reshape(h//8,rb//16,8,16).swapaxes(1,2)
    a=a.reshape(h,rb)
    if bits==4: a=np.stack([a&15,a>>4],-1).reshape(h,w)
    return pal[a]

def vag(d):
    """Sony ADPCM -> (int16 array, rate)"""
    assert d[:4]==b'VAGp';sz,rate=struct.unpack('>II',d[12:20]);F=((0,0),(60,0),(115,-52),(98,-55),(122,-60));a=b=0;out=[]
    for o in range(48,min(len(d),48+sz)-15,16):
        s,p=d[o]&15,d[o]>>4;fl=d[o+1]
        if fl==7: break
        f0,f1=F[p] if p<5 else(0,0)
        for i in range(28):
            n=d[o+2+i//2]>>(4*(i&1))&15;n=(n-16 if n>7 else n)<<12
            v=(n>>s)+(a*f0+b*f1+32>>6);v=max(-32768,min(32767,v));b=a;a=v;out.append(v)
    return np.array(out,np.int16),rate
