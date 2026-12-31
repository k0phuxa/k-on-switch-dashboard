#!/usr/bin/env python3
"""Builds the release page: dist/k-on-switch-dashboard-VERSION.zip with "Build the menu.html", README.txt and README.ru.txt.

  python3 isotool/build.py [--romfs FOLDER] [--out FOLDER]

It needs Pillow, a finished console build (sh build-switch.sh) and isotool/parts/codec.mjs (see parts/build.sh).
No file of the game may get inside: every name in game.txt is left out, and the result is checked by content too."""
import os,sys,json,struct,zipfile,io,base64,hashlib,argparse,re
H=os.path.dirname(os.path.abspath(__file__));R=os.path.dirname(H)
A=argparse.ArgumentParser();A.add_argument('--romfs',default=R+'/romfs');A.add_argument('--out',default=R+'/dist');A=A.parse_args()
ROM=A.romfs.rstrip('/')+'/';PSP=H if os.path.exists(H+'/nnpsp.py') else R+'/psp';rd=lambda p:open(p,'rb').read();VER=re.search(r'APP_VERSION\s*[:?]?=\s*(\S+)',open(R+'/Makefile').read())[1]
game=set(open(H+'/game.txt').read().split());have=sorted(os.path.relpath(d+'/'+f,ROM) for d,_,F in os.walk(ROM) for f in F if f[0]!='.');allf=sorted(set(have)|game)
# ---- room.pak without the game; the page puts the game entries back in the same order
d=rd(ROM+'room.pak');n,=struct.unpack_from('<I',d,4);E={}
for i in range(n):e=struct.unpack_from('<56s3I2H6BH4s4x',d,32+88*i);E[e[0].split(b'\0')[0].decode()]=e
o=[(int(q[0]),q[1]) for q in(l.split() for l in open(R+'/tools/order.txt')) if len(q)==2];ok={f for f in allf if f.endswith(('.jpg','.png','.ttf','.bin')) and f!='room.bin'}|{'room.v2','glyphs'}
order=[(m,k) for m,k in o if k in ok];seen={k for _,k in order};order+=[(0,k) for k in sorted(ok) if k not in seen]
lost=[k for _,k in order if k not in E and k not in game];assert not lost,('not in room.pak, run build-switch.sh again',lost)
keep=[(k,E[k]) for _,k in order if k not in game];off=32+88*len(keep);hd=b'';bd=b''
for k,e in keep:b=d[e[1]:e[1]+e[2]];hd+=struct.pack('<56s3I2H6BH4s4x',e[0],off+len(bd),*e[2:]);bd+=b
base=struct.pack('<4sII20s',b'KPK1',len(keep),0,b'')+hd+bd
PRIVATE=(b'/Users/',b'192.168.',b'172.20.',b'@gmail')
def clean(f,b):   # nothing personal
    for w in PRIVATE:assert w not in b or f.endswith(('.whl','.zip','python_stdlib.zip')),(f,w)
def strip(b):   # pictures without metadata (Blender writes file paths there), the pixels stay the same
    if b[:2]==b'\xff\xd8':
        o=b[:2];p=2
        while b[p]==0xff and b[p+1]!=0xda:
            n=2+struct.unpack_from('>H',b,p+2)[0]
            if not(b[p+1]==0xfe or 0xe1<=b[p+1]<=0xef and b[p+1]!=0xee):o+=b[p:p+n]
            p+=n
        return o+b[p:]
    if b[:4]==b'\x89PNG':
        o=b[:8];p=8
        while p<len(b):
            n=12+struct.unpack_from('>I',b,p)[0]
            if b[p+4:p+8] not in(b'tEXt',b'zTXt',b'iTXt',b'eXIf',b'tIME'):o+=b[p:p+n]
            p+=n
        return o
    return b
z=io.BytesIO();Z=zipfile.ZipFile(z,'w',zipfile.ZIP_DEFLATED,compresslevel=9);sums={}
def add(a,b):
    if a.endswith(('.jpg','.png')):b=strip(b)
    clean(a,b);Z.writestr(zipfile.ZipInfo(a,(2026,1,1,0,0,0)),b,zipfile.ZIP_DEFLATED);sums[a]=hashlib.sha1(b).hexdigest()
for f in have:
    if f not in game and f!='room.pak':add('romfs/'+f,rd(ROM+f))
add('src/base.pak',base);add('src/need.json',json.dumps(dict(need=sorted(game),all=sorted(set(allf)|{'room.pak'}),order=order)).encode());add('src/BalsamiqSans-Bold.ttf',rd(ROM+'fonts/BalsamiqSans-Bold.ttf'));add('src/maker.py',rd(H+'/maker.py'))
for f in('st_own.png','st_atlas.json'):add('src/'+f,rd(H+'/parts/'+f))
for f in('nnpsp.py','extract.py','uiassets.py','sounds.json','motions.json'):add('src/'+f,rd(PSP+'/'+f))
BIN=R+'/daemon/bin' if os.path.isdir(R+'/daemon/bin') else R+'/daemon';Q='sd/atmosphere/contents/0100000000001000/exefs/'
add(Q+'main',rd(BIN+'/main'));add(Q+'main.npdm',rd(BIN+'/main.npdm'));add('sd/slaunch/bin/sMenu/main',rd(R+'/shell/main'));add('sd/slaunch/bin/sMenu/main.npdm',rd(R+'/shell/main.npdm'))
HB=BIN if os.path.isdir(BIN+'/hbloader') else H+'/parts/hb'
for k in('hbloader','hbloader_app'):
    for f in('main','main.npdm'):add(f'sd/slaunch/bin/{k}/{f}',rd(f'{HB}/{k}/{f}'))
DOC={f:b'\xef\xbb\xbf'+rd(f'{H}/{f}').replace(b'\n',b'\r\n') for f in('README.txt','README.ru.txt')}
for f,b in DOC.items():add('sd/'+f,b)
L=R+'/art/logo';add('logo/bootloader/res/bootscreen.bmp',rd(L+'/bootscreen.bmp'))
for f in sorted(os.listdir(L+'/patches')):
    if f.endswith('.ips'):add('logo/atmosphere/exefs_patches/htt_logo/'+f,rd(f'{L}/patches/{f}'))
Z.close();bad={hashlib.sha1(x).hexdigest():f for f in game if os.path.exists(ROM+f) for x in(rd(ROM+f),strip(rd(ROM+f)))};leak=[(a,bad[h]) for a,h in sums.items() if h in bad];assert not leak,leak
P={'base.zip':z.getvalue(),'worker.js':rd(H+'/web/worker.js'),'run.py':rd(H+'/web/run.py')}
for f in sorted(os.listdir(H+'/parts')):
    if f.endswith(('.mjs','.wasm','.whl','.zip')) or f=='lock.json':P[f]=rd(H+'/parts/'+f)
page=rd(H+'/web/page.html').decode().replace('<!--PARTS-->','\n'.join(f'<script type="application/octet-stream" data-f="{k}">{base64.b64encode(v).decode()}</script>' for k,v in P.items()))
os.makedirs(A.out,exist_ok=True);out=f'{A.out}/k-on-switch-dashboard-{VER}.zip';T=f'k-on-switch-dashboard-{VER}/'
with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as w:
    def add(f,b):
        i=zipfile.ZipInfo(T+f,(2026,12,31,0,0,0));i.external_attr=0o100644<<16;i.compress_type=zipfile.ZIP_DEFLATED;w.writestr(i,b)
    add('Build the menu.html',page)
    for f,b in DOC.items():add(f,b)
    w.write(R+'/LICENSE' if os.path.exists(R+'/LICENSE') else H+'/parts/gpl/LICENSE-sLaunch.txt',T+'LICENSE.txt')
print(f'{out}: {os.path.getsize(out)/1e6:.1f} MB, game files left out: {len(game)}')
