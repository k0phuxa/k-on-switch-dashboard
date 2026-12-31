# Makes the room files that are not in the repository from an ISO of "K-ON! Houkago Live!!": models, pictures, voices, songs, charts.
# Runs in the browser (Pyodide) and in ordinary Python (isotool/test.py).
# native: layla(bytes,size)->bytes, song(at3,at3)->ogg, bgm(at3,db)->ogg, stick(bin,textures,girl,name,yaw,pitch,roll,size)->(w,h,rgba)
import sys,os,struct,wave,json,hashlib,re,shutil
import numpy as np
from PIL import Image,ImageDraw,ImageFont,ImageFilter
class Bad(Exception):pass
B='PSP_GAME/USRDIR/bind/';K=8/3
def setup(src,iso,out,native):
    global X,NN,STD,SND,OUT,FONT,HERE_,NAT
    NAT=native
    HERE_=src;OUT=out;FONT=src+'/BalsamiqSans-Bold.ttf';os.makedirs(out+'/chibi',exist_ok=True)
    if src not in sys.path:sys.path.insert(0,src)
    import nnpsp as NN
    def lay(d):
        if d[:8]!=b'CRILAYLA':return d
        us,ho=struct.unpack('<II',d[8:16]);return d[16+ho:16+ho+256]+native.layla(d[16:16+ho],us)
    if native.layla:NN.crilayla=lay
    try:I=NN.Iso(iso)
    except Exception:raise Bad('This is not an ISO disc image. If you have a .cso or .zip file, unpack it to .iso first.')
    need=['/PSP_GAME/USRDIR/std.cpk','/PSP_GAME/USRDIR/snd.cpk']
    if any(n not in I.files for n in need):raise Bad('This ISO is a different game. K-ON! Houkago Live!! for PSP is needed.')
    sys.argv=['extract','--iso',iso,'--out',out+'/chibi'];import extract as X
    STD=NN.Cpk(I,need[0]);SND=NN.Cpk(I,need[1]);X._cpk.update(std=STD,snd=SND)
def models():X.models()
def props():
    X.props();t=OUT+'/more';os.makedirs(t,exist_ok=True);a,b=X.OUT,X.PROPS;X.OUT=t;X.PROPS=more();X.props();X.OUT,X.PROPS=a,b
    P=OUT+'/chibi/props.bin';merge([P,t+'/props.bin'],P)
    for f in os.listdir(t):
        if f.endswith('.png'):shutil.copy(t+'/'+f,OUT+'/chibi/'+f)
    shutil.rmtree(t)
_a={}
def bundle(n):
    if n not in _a:_a[n]=NN.fmdx(STD.get(B+n+'.bin'))
    return _a[n]
def atlas(b,n):
    k=[k for k in bundle(b) if k.endswith('.uvr') and os.path.basename(k)[:-4].replace('_kiridashi','').replace('_kiridash','')==n]
    if not k:raise Bad(f'The image has no picture {n}. It looks like another version of the game.')
    return NN.uvr(bundle(b)[k[0]]).copy()
def save(p,a):
    p=OUT+'/'+p;os.makedirs(os.path.dirname(p),exist_ok=True);(a if isinstance(a,Image.Image) else Image.fromarray(a)).save(p,optimize=True)
def clean(a):a=a.copy();a[a[...,3]==0]=0;return a
def up(im,k=K):
    a=np.array(im.convert('RGBA')).astype(np.float32);p=a.copy();p[...,:3]*=a[...,3:]/255;w,h=round(im.width*k),round(im.height*k)
    c=[np.array(Image.fromarray(p[...,i]).resize((w,h),Image.LANCZOS)) for i in range(4)];al=np.clip(c[3],0,255);o=np.stack([np.where(al>.5,np.clip(x*255/np.maximum(al,.5),0,255),0) for x in c[:3]]+[al],-1);return Image.fromarray(o.round().astype(np.uint8))
def pick(n):   # one piece of the game's interface
    import uiassets as U
    at,s=U.P[n]
    for q in ('teatime','menu','play_m00','static','mrg_pv_stand')+tuple(U.BUNDLES):
        if B+q+'.bin' in STD.f and any(k.endswith('.uvr') and re.sub(r'_kiridash[i]?','',os.path.basename(k)[:-4])==at for k in bundle(q)):return U.piece(atlas(q,at),s)[0]
    raise Bad('The image has no atlas '+at+'. It looks like another version of the game.')
def pictures():
    for n in ['badge_new']+['tile_'+g for g in 'yui mio ritsu tsumugi azusa sawako ui nodoka'.split()]:
        save(f'psp/{n}.png',pick(n))
    e=bundle('tokei_yu')
    for k in e:
        if 'emotion_icon' in k and k.endswith('.uvr'):
            n=os.path.basename(k).split('_')[-2]
            if n in('01','07','08','12'):save(f'psp/emo_{n}.png',NN.uvr(e[k]))
def booth():   # stickers of the photo booth
    for n in 'badge_all_kon clef crown heart_dots note_blue note_red note_yellow sparkle_pink star_best tile_shortcake tile_teaset tile_turtle'.split():save(f'booth/{n}.png',pick(n))
def posters():   # four pictures on the walls, 512x288
    for i,(b,k,box) in enumerate((('cp_eff_chara_all_l_01','cp_eff_chara_all_l_01',(0,0,344,194)),('adv','atr_title',(0,0,395,222)),('cp_eff_chara_mug_l_01','cp_eff_chara_mug_l_01',(0,0,344,194)),('cp_eff_chara_azu_07','cp_eff_chara_azu_07',(0,0,455,256))),1):
        a=NN.uvr(bundle(b)[f'sprite/{k}.uvr']);Image.fromarray(a).convert('RGB').crop(box).resize((512,288),Image.LANCZOS).save(f'{OUT}/kon{i}.jpg',quality=90)
def kchb(p):
    b=open(p,'rb').read();h=struct.unpack_from('<4s12I',b,0);assert h[0]==b'KCHB'
    _,_,_,nT,oT,_,_,_,_,nM,oM,vs,_=h;tex=[b[oT+i*48:oT+i*48+48] for i in range(nT)];mo=[]
    for i in range(nM):
        m=b[oM+i*88:oM+i*88+88];v,nv,x,nx,s,ns=struct.unpack_from('<6I',m,32);mo.append((m,b[v:v+nv*vs],b[x:x+nx*2],b[s:s+ns*40],nv,nx,ns))
    return tex,mo,vs
def merge(ps,out):
    T=[];M=[]
    for p in ps:
        t,m,vs=kchb(p)
        for a,v,x,s,nv,nx,ns in m:
            s=bytearray(s)
            for k in range(ns):
                i,=struct.unpack_from('<i',s,k*40+24)
                if i>=0:struct.pack_into('<i',s,k*40+24,i+len(T))
            M.append((a,v,x,bytes(s),nv,nx,ns))
        T+=t
    a,v,x,s,nv,nx,ns=next(m for m in M if m[0].startswith(b'candle\0'))   # the blown-out candle: the same without the flame triangles; its own texture entry so that it unloads separately
    I=struct.unpack('<%dH'%nx,x);z=lambda i:struct.unpack_from('<f',v,i*36+8)[0];K=[q for k in range(0,nx,3) for q in I[k:k+3] if max(z(j) for j in I[k:k+3])<.17]
    assert ns==1 and 0<len(K)<nx;s=bytearray(s);t,=struct.unpack_from('<i',s,24);struct.pack_into('<IIi',s,16,0,len(K),len(T));T.append(T[t]);M.append((b'candle_off'.ljust(32,b'\0')+a[32:],v,struct.pack('<%dH'%len(K),*K),bytes(s),nv,len(K),ns))
    o=bytearray(64)
    def put(b):
        while len(o)%16:o.append(0)
        p=len(o);o.extend(b);return p
    pt=put(b''.join(T));L=[(put(v),nv,put(x),nx,put(s),ns,a) for a,v,x,s,nv,nx,ns in M]
    pm=put(b''.join(a[:32]+struct.pack('<6I',*q)+a[56:] for *q,a in L))
    while len(o)%16:o.append(0)
    struct.pack_into('<4s12I',o,0,b'KCHB',1,len(o),len(T),pt,0,0,0,0,len(M),pm,vs,0);open(out,'wb').write(o);return len(M)
def more():
    _i,_k=X._i,X._k;return [('paper_umbrella',_i('24_karakasa')),('parasol',_i('04_parasol','item_interior_04_parasol_s2')),('rubber_boat',X.IN+'item_interior_01_boat_s2/item_interior_01_boat_s2'),('sand_castle',_i('16_sunasiro')),('bbq_set',_i('30_bbqset','item_interior_30_bbqset_s2')),('bronze_statue',_i('13_bronze')),
        ('chalk',_k('24_chalk')),('duster',_k('32_hataki')),('invitation',_k('15_syoutaijyou')),('train_ticket',_k('28_kippu')),('raffle_ticket',_k('39_fukubiki')),('id_card',_k('21_kaninsyo')),('picnic_mat',_k('30_seat')),('casual_clothes',_k('27_sifuku')),
        ('scary_book',X.KO+'item_komono_20_horror/item_komono_20_horror'),('rule_scroll',X.KO+'item_komono_33_okite/item_komono_33_okite'),('rule_scroll_play',_k('33_ensouokite')),('poster_scary',_i('12_poshorror')),('poster_new_members',_i('28_pos_sinkan','item_interior_28_possinkan_s1')),
        ('doodle_ui',X.IT+'rakugaki/item_rakugaki_ui/item_rakugaki_ui'),('doodle_nodoka',X.IT+'rakugaki/item_rakugaki_nodoka/item_rakugaki_nodoka'),('doodle_sawako',X.IT+'rakugaki/item_rakugaki_sawako/item_rakugaki_sawako')]
def white(P,tile,OUT):   # white/atlas: doodles, faces and cards of the whiteboard; P: pattern of the doodle files, tile: name -> picture
    os.makedirs(OUT+'/white',exist_ok=True)
    INK=(38,56,112)
    def doodle(n):   # chalk to marker: white lines become blue, wide white areas stay light
        a=Image.open(P%n).convert('RGBA');p=a.load();o=a.copy();q=o.load();W=lambda x,y:0<=x<a.width and 0<=y<a.height and p[x,y][3]>120 and min(p[x,y][:3])>215
        for y in range(a.height):
            for x in range(a.width):
                r,g,b,k=p[x,y]
                if k<60:q[x,y]=(0,0,0,0);continue
                if W(x,y):q[x,y]=(236,240,248,255) if all(W(x+i,y+j) for i in(-1,0,1) for j in(-1,0,1)) else INK+(255,)
                else:   # chalk colors are pale, a marker is brighter
                    m=(r+g+b)/3;q[x,y]=tuple(max(0,min(255,int(m*.86+(c-m)*1.7))) for c in(r,g,b))+(255,)
        return o
    def up(a,k):   # game pixels to a smooth line
        b=Image.new('RGBA',a.size);b.paste(a,(0,0),a);pm=Image.new('RGB',a.size);pm.paste(a.convert('RGB'),(0,0),a.split()[3]);A=a.split()[3]
        s=(a.width*k,a.height*k);pm=pm.resize(s,Image.BICUBIC).filter(ImageFilter.GaussianBlur(k*.32));A=A.resize(s,Image.BICUBIC).filter(ImageFilter.GaussianBlur(k*.32))
        o=Image.new('RGBA',s);x,y,z=pm.load(),A.load(),o.load()
        for j in range(s[1]):
            for i in range(s[0]):
                t=y[i,j]
                if t>40:c=x[i,j];z[i,j]=tuple(min(255,int(v*255/t)) for v in c)+(max(0,min(255,int((t-104)*4.2))),)
        return o
    D={n:doodle(n) for n in('azusa','mio','ritsu','tsumugi','yui')}
    CUT=dict(goal=('azusa',0,0,127,64),bunny=('mio',40,10,66,37),tune=('mio',31,20,42,34),ghost=('mio',70,3,90,24),sun=('mio',90,0,128,28),heartb=('mio',83,23,103,41),star=('mio',14,21,32,41),flower=('mio',23,0,44,20),heart=('mio',31,37,52,56),flowers=('mio',91,34,125,63),mice=('mio',0,37,36,63),
     ritsu=('ritsu',62,0,128,64),boom=('ritsu',0,0,69,60),rainbow=('tsumugi',0,30,46,64),maracas=('tsumugi',37,8,80,47),manbo=('tsumugi',90,0,117,64),nya=('yui',0,18,77,64),gita=('yui',72,4,128,64),gname=('yui',31,0,86,31))
    def clean(n,x0,y0,x1,y1,bad):   # drawings touch each other: drop foreign points by color and place
        a=D[n];w=Image.new('RGBA',(x1-x0+4,y1-y0+4));q=w.load();p=a.load()
        for y in range(y0,min(y1,a.height)):
            for x in range(x0,min(x1,a.width)):
                r,g,b,k=p[x,y];c='-' if k<60 else 'k' if (r,g,b)==INK or min(r,g,b)>225 else 'y' if b<130 and r>200 else 'p' if r>g+40 and b>g+40 else 'b'
                if c!='-' and not bad(x,y,c):q[x-x0+2,y-y0+2]=p[x,y]
        return w.crop(tuple(m+e for m,e in zip(w.getbbox(),(-2,-2,2,2))))
    def cut(n,x0,y0,x1,y1):   # only lines that lie fully inside the frame, so neighbours do not get in
        a=D[n];p=a.load();seen=set();o=Image.new('RGBA',a.size);q=o.load()
        for y in range(a.height):
            for x in range(a.width):
                if (x,y) in seen or p[x,y][3]<60:continue
                st=[(x,y)];seen.add((x,y));c=[]
                while st:
                    i,j=st.pop();c.append((i,j))
                    for u in(-1,0,1):
                        for v in(-1,0,1):
                            k=(i+u,j+v)
                            if 0<=k[0]<a.width and 0<=k[1]<a.height and k not in seen and p[k][3]>=60:seen.add(k);st.append(k)
                if sum(x0<=i<x1 and y0<=j<y1 for i,j in c)>=.9*len(c):
                    for k in c:q[k]=p[k]
        o=o.crop((x0,y0,x1,y1));w=Image.new('RGBA',(o.width+4,o.height+4));w.paste(o,(2,2));return w.crop(tuple(m+e for m,e in zip(w.getbbox(),(-2,-2,2,2))))
    IT={k:up(cut(*v),4) for k,v in CUT.items()}
    IT['nya']=up(clean('yui',0,18,77,64,lambda x,y,c:c in'yp' or x>72 and y<34 or y<26 and x>46),4);IT['gname']=up(clean('yui',31,0,84,31,lambda x,y,c:c=='b' or c=='k' and not(37<=x<=78 and 6<=y<=25)),4);IT['gita']=up(clean('yui',72,4,128,64,lambda x,y,c:c in'yp' and x<86 and y<34 or c=='b' or x<77 and not 22<=y<=33),4)
    RING=dict(yui=(226,82,104),mio=(58,98,190),ritsu=(238,160,46),tsumugi=(214,120,190),azusa=(70,170,96))
    for n,c in RING.items():   # faces: round magnets
        a=tile(n).convert('RGB');s=min(a.size);a=a.crop(((a.width-s)//2,0,(a.width-s)//2+s,s)).resize((352,352),Image.LANCZOS);o=Image.new('RGBA',(416,416));d=ImageDraw.Draw(o);d.ellipse((12,18,404,412),fill=(0,0,0,70));o=o.filter(ImageFilter.GaussianBlur(6));d=ImageDraw.Draw(o);d.ellipse((8,4,400,396),fill=c+(255,));d.ellipse((24,20,384,380),fill=(255,255,255,255));m=Image.new('L',(352,352));ImageDraw.Draw(m).ellipse((8,8,344,344),fill=255);o.paste(a,(28,24),m);IT['f_'+n]=o.resize((104,104),Image.LANCZOS)
    for n in('teaset','turtle','microphone','cookies','drums_ritsu','shortcake','question','sheets','xmas_tree','guitar_yui','textbook'):
        a=tile(n).convert('RGBA');w,h=a.width*2,a.height*2;a=a.resize((w,h),Image.LANCZOS);m=Image.new('L',(w*2,h*2));ImageDraw.Draw(m).rounded_rectangle((0,0,w*2-1,h*2-1),44,fill=255);m=m.resize((w,h),Image.LANCZOS);o=Image.new('RGBA',(w+12,h+12),(255,255,255,0));m2=Image.new('L',((w+12)*2,(h+12)*2));ImageDraw.Draw(m2).rounded_rectangle((0,0,(w+12)*2-1,(h+12)*2-1),54,fill=255);o.paste((255,255,255,255),(0,0),m2.resize(o.size,Image.LANCZOS));o.paste(a,(6,6),m);IT['t_'+n]=o.resize((112,int(112*o.height/o.width)),Image.LANCZOS)
    def mag(c):   # our own magnet
        o=Image.new('RGBA',(256,256));ImageDraw.Draw(o).ellipse((34,44,236,246),fill=(0,0,0,90));o=o.filter(ImageFilter.GaussianBlur(9));d=ImageDraw.Draw(o);d.ellipse((24,20,224,220),fill=tuple(int(v*.72) for v in c)+(255,));d.ellipse((28,20,220,210),fill=c+(255,));h=Image.new('RGBA',o.size);ImageDraw.Draw(h).ellipse((62,38,142,96),fill=(255,255,255,170));o.alpha_composite(h.filter(ImageFilter.GaussianBlur(9)));return o.resize((48,48),Image.LANCZOS)
    for n,c in dict(r=(222,48,62),y=(246,186,40),b=(62,120,214),g=(70,170,96)).items():IT['m_'+n]=mag(c)
    # shelf packing
    S=1024;im=Image.new('RGBA',(S,S));x=y=h=2;x=2;h=0;T=[]
    for n,a in sorted(IT.items(),key=lambda i:-i[1].height):
        if x+a.width+4>S:x=2;y+=h+4;h=0
        assert y+a.height<=S,n
        im.paste(a,(x,y));T.append('%s %d %d %d %d'%(n,x,y,a.width,a.height));x+=a.width+4;h=max(h,a.height)
    im.save(OUT+'/white/atlas.png',optimize=True);open(OUT+'/white/atlas.txt','w').write('\n'.join(T)+'\n')
STICK=dict(cake=('cake_strawberry',116),tart=('cake_tart',108),choco=('cake_chocolate',108),taiyaki=('taiyaki',112),cookies=('cookies',104),mug=('cat_mug',116),tea=('teaset',120),milk=('strawberry_milk',112),ice=('ice_pop',104),guitar=('guitar_yui',150),mustang=('guitar_azusa',150),bass=('bass_mio',150),drums=('drums_ritsu',138),keyboard=('keyboard_tsumugi',138),mic=('microphone',116),amp=('amp',116),radio=('radio',128),castanets=('castanets',96),tuner=('tuner',104),catears=('cat_ears',112),monster=('plush_monster',120),snowman=('snowman',112),rabbit=('bronze_rabbit',112),key=('key',104),lyrics=('lyrics_card',108),purse=('purse',100))
TURN=dict(guitar_yui=(0,0,.7),guitar_azusa=(0,0,.7),bass_mio=(0,0,3.84),microphone=(.4,.3,.6),taiyaki=(0,.6,0),cat_ears=(.3,.3,0),teaset=(.5,.5,0),cake_strawberry=(.6,.4,0),cake_tart=(.6,.4,0),cake_chocolate=(.6,.4,0),tuner=(.3,.3,0),radio=(.3,.2,0),cat_mug=(.4,.4,0),castanets=(.4,.5,0),plush_monster=(.2,.15,0),strawberry_milk=(.5,.25,0),cookies=(.4,.6,0),lyrics_card=(0,.9,.1),amp=(.5,.2,0),snowman=(.2,.1,0),key=(.3,1.2,.5),ice_pop=(.2,.2,.4),keyboard_tsumugi=(.4,.5,0),drums_ritsu=(.3,.3,0),bronze_rabbit=(.4,.2,0),purse=(.3,.2,0))
def stickers():   # ui/st.png: our own stickers are in the repository, heads and things are drawn here from the game models
    def load(b):
        d=open(OUT+'/'+b,'rb').read();n,o=struct.unpack_from('<2I',d,12);T=[]
        for i in range(n):T.append(Image.open(OUT+'/chibi/'+d[o+i*48:o+i*48+40].split(b'\0')[0].decode()).convert('RGBA').tobytes())
        return d,b''.join(T)
    A=np.array(Image.open(HERE_+'/st_own.png').convert('RGBA'));C=load('chibi/chibi.bin');P=load('chibi/props.bin');Q=json.load(open(HERE_+'/st_atlas.json'))
    def put(n,w,h,b):x,y,W,H=Q[n];a=np.frombuffer(b,np.uint8).reshape(h,w,4)[:H,:W];A[y:y+a.shape[0],x:x+a.shape[1]]=a
    for i,g in enumerate('yui mio ritsu mugi azusa sawako nodoka ui'.split()):put(g,*NAT.stick(*C,i,'',0,0,0,196))
    for n,(m,z) in STICK.items():put(n,*NAT.stick(*P,-1,m,*TURN[m],z))
    save('ui/st.png',A)
def concert():
    A={}
    def cut(at,x,y,w,h):
        if at not in A:A[at]=atlas(*at.split('/'))
        return Image.fromarray(clean(A[at][y:y+h,x:x+w]))
    P='play_m00/cp_onpu';I={}
    note=dict(circle=(7,7,33,48),cross=(47,7,32,48),triangle=(87,7,33,48),square=(127,7,31,48),star=(167,7,32,48),right=(127,63,32,48),down=(167,63,32,48),up=(207,63,32,48),left=(247,63,33,48))
    for L,src,col in(('A','circle',(232,52,66)),('B','cross',(20,120,222)),('X','triangle',(66,150,66)),('Y','square',(214,70,196))):
        im=up(cut(P,*note[src]));cx,cy=15*K,33.2*K;S=4;ov=Image.new('RGBA',(im.width*S,im.height*S),(255,255,255,0));d=ImageDraw.Draw(ov);r=11.2*K*S;x,y=cx*S,cy*S
        d.ellipse((x-r,y-r,x+r,y+r),fill=(255,255,255,255));f=ImageFont.truetype(FONT,round(19*K*S));bb=d.textbbox((0,0),L,font=f);d.text((x-(bb[0]+bb[2])/2,y-(bb[1]+bb[3])/2),L,font=f,fill=col+(255,))
        im.alpha_composite(up(ov,1/S));I['note_'+L]=im
    for n in('up','right','down','left','star'):I['note_'+n]=up(cut(P,*note[n]))
    def tint(im,stops,al=1.):
        a=np.array(im).astype(float);y=np.linspace(0,1,a.shape[0]);t=np.stack([np.interp(y,[s[0] for s in stops],[s[1][i] for s in stops]) for i in range(3)],-1);a[...,:3]*=t[:,None]/255;a[...,3]*=al;return Image.fromarray(a.round().astype(np.uint8))
    c=tint(up(cut(P,197,119,31,89)),[(0,(170,255,90)),(1,(150,255,150))],.62);b=tint(up(cut(P,351,120,11,92)),[(0,(180,255,60)),(.3,(255,214,40)),(.6,(255,90,90)),(1,(255,31,150))])
    W=Image.new('RGBA',(c.width+4,round(96*K)));W.alpha_composite(c,(0,0));W.alpha_composite(b,(round((15.3-5.5)*K),round(2*K)));I['playhead_720p']=W
    for n,r in dict(perfect=(4,3,48,18),great=(55,3,47,17),good=(6,23,40,17),bad=(62,23,32,18),miss=(7,43,37,18)).items():I['judge_'+n]=cut('play_m00/cp_hantei',*r)
    def strip(at,H,cw,cells,dy,oy):
        a=np.array(cut(at,0,0,9999,9999));st=np.zeros((H,cw*10,4),np.uint8)
        for i,(x,y,w,h) in enumerate(cells):ox=i*cw+(cw-w)//2;st[oy:oy+h,ox:ox+w]=a[y:y+h,x:x+w]
        return Image.fromarray(clean(st))
    for col in('gold','red','blue'):I[f'combo_{col}_strip']=strip('play_m00/cp_cmb_'+col,25,18,((3,4,17,23),(28,4,7,22),(44,3,15,24),(64,3,15,23),(84,4,15,22),(104,3,15,23),(3,31,17,23),(23,31,17,23),(43,31,17,23),(64,31,16,23)),0,1)
    H='circle cross triangle square star right down up left'.split()
    for n in('circle','cross','triangle','square','up','right','down','left'):x=3+14*H.index(n);I[f'hold_{n}_body']=cut(P,x+2,175,2,14);I[f'hold_{n}_end']=cut(P,x,175,11,14)
    for n,r in dict(fx_ring_soft=(204,204,48,48),fx_star_cross=(33,110,31,33),fx_star_burst=(2,111,32,26),fx_sparkle_mid=(7,152,39,50),fx_heart=(213,108,17,14),fx_heart_broken=(238,99,17,11),sym_eighth=(68,17,26,27),sym_beam=(85,41,25,25),sym_quarter=(46,4,20,23),sym_sharp=(4,42,21,23)).items():I[n]=cut('play_m00/cp_effe_go_pm',*r)
    R='menu/cp_result_music'
    for n,r in dict(rank_S=(8,424,35,44),rank_A=(53,425,43,42),rank_B=(106,425,36,42),rank_C=(151,424,38,44),rank_D=(200,425,38,42)).items():I[n]=cut(R,*r)
    I['digits_white_strip']=strip(R,17,16,[(186,160,13,17),(6,160,10,16),(26,160,12,16),(45,160,14,17),(65,160,14,16),(86,160,13,17),(106,160,13,16),(126,160,13,16),(146,160,13,16),(165,160,14,16)],0,0)
    for n,r in dict(stage_cleared=(245,148,238,93),perfect_cleared=(242,51,257,96),too_bad=(280,254,183,74)).items():I[n]=cut(R,*r)
    x=y=h=0;Q={};put=[]
    for n,i in sorted(I.items(),key=lambda t:-t[1].height):
        if x+i.width>1024:x=0;y+=h+2;h=0
        put.append((i,x,y));Q[n]=(x,y,i.width,i.height);x+=i.width+2;h=max(h,i.height)
    o=Image.new('RGBA',(1024,y+h));[o.paste(i,(a,b)) for i,a,b in put];save('live/atlas.png',o)
    order=[n for n in ['note_'+q for q in('A','B','X','Y','up','right','down','left','star')]+['playhead_720p']+['judge_'+q for q in('perfect','great','good','bad','miss')]+['combo_gold_strip','combo_red_strip','combo_blue_strip'] if n in Q]
    open(OUT+'/live/atlas.txt','w').write(''.join(f"{n} {' '.join(map(str,Q[n]))}\n" for n in order+[n for n in Q if n not in order]))
    stave()
def stave():
    b=bundle('play_m00');g=lambda e:next(b[k] for k in b if os.path.basename(k)==e)
    T=NN.uvr(g('linetes.uvr')).astype(float);o=NN.Obj(g('line_set.uno'),g('line_set.una'));th,tw=T.shape[:2];S=2;W,H=1280,round(106*K);x0,x1,y0,y1=(0-274)/389,(480-274)/389,(223.6-262)/68.6,(223.6-156)/68.6
    A=np.zeros((H*S,W*S,4))
    for m in o.meshes:
        if m['node'] not in(3,5):continue
        p=m['p'];X_=(p[:,0]-x0)/(x1-x0)*W*S;Y=(y1-p[:,1])/(y1-y0)*H*S
        for t in m['tri']:
            x,y=X_[t],Y[t];ar=(x[1]-x[0])*(y[2]-y[0])-(y[1]-y[0])*(x[2]-x[0])
            if abs(ar)<1e-6:continue
            i0,i1=max(0,int(x.min())),min(W*S,int(x.max())+2);j0,j1=max(0,int(y.min())),min(H*S,int(y.max())+2);gx,gy=np.meshgrid(np.arange(i0,i1)+.5,np.arange(j0,j1)+.5)
            w1=((gx-x[0])*(y[2]-y[0])-(gy-y[0])*(x[2]-x[0]))/ar;w2=((x[1]-x[0])*(gy-y[0])-(y[1]-y[0])*(gx-x[0]))/ar;w0=1-w1-w2;e=-1e-4;k=(w0>=e)&(w1>=e)&(w2>=e)
            if not k.any():continue
            uv=w0[...,None]*m['uv'][t[0]]+w1[...,None]*m['uv'][t[1]]+w2[...,None]*m['uv'][t[2]];c=(w0[...,None]*m['c'][t[0]]+w1[...,None]*m['c'][t[1]]+w2[...,None]*m['c'][t[2]])/255
            fu=((uv[...,0]-.5)%1)*tw-.5;fv=(uv[...,1]%1)*th-.5;iu=np.floor(fu).astype(int);iv=np.floor(fv).astype(int);a=(fu-iu)[...,None];bb=(fv-iv)[...,None];q=lambda i,j:T[np.clip(j,0,th-1),np.clip(i,0,tw-1)]
            s=(q(iu,iv)*(1-a)+q(iu+1,iv)*a)*(1-bb)+(q(iu,iv+1)*(1-a)+q(iu+1,iv+1)*a)*bb;s=s*c;R=A[j0:j1,i0:i1];R[k]=s[k]
    P=A.copy();P[...,:3]*=A[...,3:]/255;P=P.reshape(H,S,W,S,4).mean((1,3));al=np.maximum(P[...,3:],1e-6);P[...,:3]=P[...,:3]*255/al;save('live/stave.png',np.clip(P,0,255).round().astype(np.uint8))
def charts():
    SW={0:2,1:0,2:1,3:3,4:4,5:5,6:6,7:7,8:8}   # PSP button -> button number of the room
    r3=lambda v:round(v,3)
    for s,k in((0,'cagayake'),(2,'fuwafuwa')):
        b=bundle(f'play_m{s:02d}');g=lambda e:next(b[q] for q in b if q.endswith('/'+k+e))
        d=g('_dru.lld');n=struct.unpack_from('<I',d,0)[0];o=4+4*n;z=None
        for i in range(n):
            t,p=struct.unpack_from('<HH',d,4+4*i);L=struct.unpack_from('<H',d,o+p)[0]
            if z is None and d[o+p+2:o+p+2+L].rstrip(b'\0')==b'music_start':z=t
        for part,df in(('dru_no','d1'),('dru_ie','d0'),('key_no','k1')):
            d=g(f'_{part}.ksd');n=struct.unpack_from('<H',d,4)[0];o=len(d)-12*n;bars=[r3((struct.unpack_from('<I',d,12+8*i)[0]-z)/60) for i in range((o-12)//8)]
            N=[struct.unpack_from('<BBBBBBHHH',d,o+12*i) for i in range(n)];N=[(r3((x[8]-z)/60),x) for x in N];N=[q for q in N if q[0]>=0]
            open(f'{OUT}/live/{k}_{df}.txt','w').write(f"{len(bars)} {len(N)}\n"+' '.join(f'{x+.0417:.3f}' for x in bars)+'\n'+''.join(f"{t+.0417:.3f} {x[3]} {x[4]} {SW[x[2]]} {x[5]} {r3(x[6]/60)}\n" for t,x in N))
def _conv(p,rms,peak,cut=0):   # loudness of the loudest 60 ms
    w=wave.open(p);r=w.getframerate();a=np.frombuffer(w.readframes(w.getnframes()),'<i2').astype(float);w.close()
    if cut and len(a)>cut*r:a=a[:int(cut*r)]
    a=np.trunc(a);n=len(a);f=int(min(n*.5 if cut else .02*r,.18*r));a[n-f:]*=((f-1-np.arange(f))/f)**1.5
    W=int(.06*r);b=max(np.sqrt((a[i:i+W]**2).mean()) for i in range(0,max(1,n-W//2),W//2));g=min(rms/b,peak/np.abs(a).max());return r,np.trunc(a*g).astype('<i2')
RAW=dict(ring_metal='se/live/se11',hit_tick='se/live/se19',low_twang='se/live/se09',chirp_low='se/live/se08')
def psounds(S):   # sounds of the things: trimmed, leveled, with a soft end
    import array;os.makedirs(OUT+'/snd/p',exist_ok=True);t=OUT+'/t.wav'
    L=[('plop','se_plop_double',.5,.6),('run','se_plop_run',.6,.5),('boing','se_boing',.8,.4),('bell','se_boing_bell',.67,.32),('low','se_boing_low',.9,.4),('wood','se_wood',.27,.55),('waves','se_waves',2.6,.5),('birds','se_birds',1.6,.35),('rustle','se_rustle',.7,.6),('soft','se_chime_soft',1.5,.4),('spark','se_sparkle',1.4,.35),('rise','se_sparkle_rise',1.6,.35),('coin','se_coin',.44,.4),('beep','se_beep',.12,.3),('alarm','se_beep_alarm',.45,.25),('chord','se_guitar_chord',1.4,.4),('bass','se_bass_note',1.2,.5),('strum','se_guitar_strum_1',1.5,.35),('door','se_door_slide',.6,.4),('good','se_chime_correct',.93,.35),('ring','+ring_metal',1.3,.35),('tick','+hit_tick',.4,.5),('twang','+low_twang',.8,.4),('chirp','+chirp_low',.6,.35)]
    for n,s,d,g in L:
        a,r=NN.vag(SND.get('PSP_GAME/USRDIR/sound/'+(RAW[s[1:]] if s[0]=='+' else S[s][0])+'.vag'));X._wav(t,a,r);w=wave.open(t);r=w.getframerate();a=array.array('h',w.readframes(w.getnframes()));w.close();a=a[:int(d*r)];m=len(a);f=min(m,int(.12*r))
        for i in range(m):a[i]=int(a[i]*g*(min(1,(m-i)/f)))
        if n not in('coin','beep','spark','rise'):a=a[::2]
        with wave.open(f'{OUT}/snd/p/{n}.wav','wb') as q:q.setnchannels(1);q.setsampwidth(2);q.setframerate(24000 if len(a)<m else r);q.writeframes(a.tobytes())
    os.remove(t)
def sounds():
    S=json.load(open(HERE_+'/sounds.json'));os.makedirs(OUT+'/snd/v',exist_ok=True)
    L=[('se_'+s,'snd/'+d,r,6500,c) for d,s,r,c in(('ok','select',1700,.45),('back','cancel',1500,0),('open','open',1500,0),('edge','deny',1200,0),('game','decide',2200,0),('focus','cursor',1000,.26),('pop','plop',1700,0))]
    L+=[(n,'snd/v/'+n,2400,9000,0) for n in S if not n.startswith('se_') and n.split('_')[1] not in('morning','goodnight','bye')]
    for n,d,rms,pk,c in L:
        p=f'{OUT}/{d}.wav';a,r=NN.vag(SND.get('PSP_GAME/USRDIR/sound/'+S[n][0]+'.vag'));X._wav(p,a,r);r,a=_conv(p,rms,pk,c)
        with wave.open(p,'wb') as w:w.setnchannels(1);w.setsampwidth(2);w.setframerate(r);w.writeframes(a.tobytes())
    psounds(S)
def songs(native):
    for m,n in(('00','cagayake'),('02','fuwafuwa')):open(f'{OUT}/live/{n}.ogg','wb').write(native.song(*[SND.get(f'PSP_GAME/USRDIR/sound/music/music{m}/music{m}_{x}.at3') for x in('DR_CUT','DR_ONLY')]))
TUNES={'01':-5.5,'02':-2.7,'03':-5.1,'05':-4.5,'06':-6.2,'08':-5.6,'11':-3.9,'13':-4.8,'16':-3.7,'17':-4.1}   # gains in dB, the same loudness for all
def tune(n):
    os.makedirs(OUT+'/bgm',exist_ok=True);open(f'{OUT}/bgm/{n}.ogg','wb').write(NAT.bgm(SND.get(f'PSP_GAME/USRDIR/sound/bgm/bgm{n}.at3'),TUNES[n]))
STEPS=[('Models and motions of the girls',models),('Things of the club',props),('Icons',pictures),('Pictures of the concert',concert),('Charts',charts),('Voices and sounds',sounds),('Photo booth and posters',lambda:(booth(),posters())),('Whiteboard',lambda:white(OUT+'/chibi/prop_doodle_%s.png',lambda n:Image.fromarray(pick('tile_'+n)),OUT)),('Stickers',stickers)]
# ---- room.pak: game entries are added to the ready ones (pictures as plain RGBA + LZ4, no ASTC encoder needed)
def half(a):
    h,w=a.shape[:2];H,W=max(1,h//2),max(1,w//2)
    if h%2==0 and w%2==0:return a.reshape(H,2,W,2,-1).mean((1,3))
    def ax(n,m):x=(np.arange(m)+.5)*n/m-.5;i=np.floor(x).astype(int);return np.clip(i,0,n-1),np.clip(i+1,0,n-1),x-i
    y0,y1,fy=ax(h,H);x0,x1,fx=ax(w,W);fy=fy[:,None,None];fx=fx[None,:,None];return (a[y0][:,x0]*(1-fx)+a[y0][:,x1]*fx)*(1-fy)+(a[y1][:,x0]*(1-fx)+a[y1][:,x1]*fx)*fy
def entry(root,n,m,lz4):
    p=f'{root}/{n}'
    if n.endswith(('.png','.jpg')):
        im=Image.open(p);al=im.mode=='RGBA' or 'transparency' in im.info;a=np.array(im.convert('RGBA'))
        if al:f=a.reshape(-1,4);k=np.nonzero((f[1:,3]==0)&(f[:-1,3]!=0))[0]+1;f[k,:3]=f[k-1,:3]
        o=[a.astype(np.float32)]
        while max(o[-1].shape[:2])>1:o.append(np.round(half(o[-1])))
        L=[np.clip(x+.5,0,255).astype(np.uint8) for x in o];b=b''.join(l.tobytes() for l in L);h,w=a.shape[:2];z=lz4(b);z=z if len(z)<len(b) else b;t=(w,h,2,len(L),1,1,1,0,m,bytes(L[-1].reshape(-1,4)[0]))
    else:b=open(p,'rb').read();z=lz4(b);z=b if len(z)>len(b)*.93 else z;t=(0,0,0,0,0,0,0,0,m,b'\0'*4)
    return n,z,len(b),t
def pak(base,order,root,out,lz4):
    d=open(base,'rb').read();n,=struct.unpack_from('<I',d,4);E={}
    for i in range(n):
        e=struct.unpack_from('<56s3I2H6BH4s4x',d,32+88*i);nm=e[0].split(b'\0')[0].decode();E[nm]=(nm,d[e[1]:e[1]+e[2]],e[3],e[4:])
    A=[E.get(nm) or entry(root,nm,m,lz4) for m,nm in order];off=(32+88*len(A)+4095)&~4095;hd=[];bd=[]
    for nm,z,u,t in A:hd.append(struct.pack('<56s3I2H6BH4s4x',nm.encode(),off,len(z),u,*t));p=-len(z)%16;bd.append(z+b'\0'*p);off+=len(z)+p
    h=struct.pack('<4sII20s',b'KPK1',len(A),off,hashlib.sha1(b''.join(hd)).digest())+b''.join(hd);h+=b'\0'*(-len(h)%4096);open(out,'wb').write(h+b''.join(bd))
# ---- room.romfs: the same order and tables as build_romfs from switch-tools
def romfs(root,out):
    D=[''];F=[]
    for d,s,f in os.walk(root):
        r=os.path.relpath(d,root).replace(os.sep,'/');r='' if r=='.' else r+'/'
        D+=[r+x for x in s];F+=[r+x for x in f if x[0]!='.']
    key=lambda x:('/'+x).encode();D=sorted(D,key=lambda x:key(x) if x else b'');F.sort(key=key);al=lambda v,a:(v+a-1)//a*a;par=lambda p:p.rpartition('/')[0];nm=lambda p:p.rpartition('/')[2].encode()
    def tab(L,h):
        o={};p=0
        for x in L:o[x]=p;p+=h+al(len(nm(x)),4)
        return o,p
    def cnt(n):
        if n<3:return 3
        if n<19:return n|1
        while any(n%q==0 for q in(2,3,5,7,11,13,17)):n+=1
        return n
    do,dn=tab(D,24);fo,fn=tab(F,32);NO=0xffffffff;first={};fsib={};cf={};dsib={}
    for x in reversed(F):fsib[x]=first.get(par(x),NO);first[par(x)]=fo[x]
    for x in reversed(D[1:]):dsib[x]=cf.get(par(x),NO);cf[par(x)]=do[x]
    def hsh(p,b):
        h=p^123456789
        for c in b:h=((h>>5)|(h<<27))&NO;h^=c
        return h
    dh=[NO]*cnt(len(D));fh=[NO]*cnt(len(F));dt=b'';ft=b'';pad=lambda b:b+b'\0'*(-len(b)%4)
    for x in D:
        p=do[par(x)] if x else 0;i=hsh(p,nm(x))%len(dh);dt+=struct.pack('<6I',p,dsib.get(x,NO),cf.get(x,NO),first.get(x,NO),dh[i],len(nm(x)))+pad(nm(x));dh[i]=do[x]
    with open(out,'wb') as w:
        w.write(b'\0'*0x200);p=0
        for x in F:
            q=al(p,16);w.write(b'\0'*(q-p));b=open(root+'/'+x,'rb').read();w.write(b);p=q+len(b)
            y=do[par(x)];i=hsh(y,nm(x))%len(fh);ft+=struct.pack('<2I2Q2I',y,fsib[x],q,len(b),fh[i],len(nm(x)))+pad(nm(x));fh[i]=fo[x]
        o=al(p+0x200,4);w.write(b'\0'*(o-p-0x200));dhb=struct.pack(f'<{len(dh)}I',*dh);fhb=struct.pack(f'<{len(fh)}I',*fh);h=[0x50]
        for b in(dhb,dt,fhb,ft):w.write(b);h+=[o,len(b)];o+=len(b)
        w.seek(0);w.write(struct.pack('<10Q',*h,0x200))
