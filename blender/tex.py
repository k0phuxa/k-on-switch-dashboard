# Our own room textures: panels, floor, walls, cupboard, desks and the shared sheet of small things (atlas). Run: tools/venv/bin/python blender/tex.py
import os,random,numpy as np
from PIL import Image,ImageDraw,ImageFilter,ImageFont
D=os.path.dirname(os.path.abspath(__file__))+'/';T=D+'tex/';random.seed(7);np.random.seed(7)
op=lambda f:np.asarray(Image.open(T+f).convert('RGB')).astype(float)/255
def sv(a,f,q=90): Image.fromarray((np.clip(a,0,1)*255).astype('u1')).save(T+f,quality=q,subsampling=0)
def tone(a,mean,k=1,sat=.35):   # our own wood grain, color from a sample
    g=a.mean(2,keepdims=True);c=a-g;g=(g-g.mean())*k;m=np.array(mean)/255.;return m*(1+g/max(.05,m.mean()))+c*sat*0
# panels: vertical boards, as in the show and in Toyosato
o=op('oak_veneer_01.jpg');W=1024;a=np.zeros((512,W,3));n=8;w=W//n
for i in range(n):
    x=random.randrange(0,1024-w);b=o[:512,x:x+w] if i%2 else o[512:,x:x+w];a[:,i*w:(i+1)*w]=tone(b,(132+random.randint(-10,10),80,46),.62)
sv(a,'wains.jpg')
# floor: warm long boards
f=op('floor.jpg');g=f.mean(2,keepdims=True);m=np.array((172,108,58))/255.;x=m*(1+(g-g.mean())/g.mean()*.62);x=np.minimum(x*.86+f*.22,m*1.38);sv(x,'floor2.jpg')
w=op('wallc.jpg');w=w/w.mean();sv(w*np.array((236,225,204))/255.,'wall2.jpg',88)
for s,d,k in (('a','cab_a.jpg',1),('b','cab_b.jpg',1)):
    c=np.asarray(Image.open(f'{D}ph/vintage_cabinet_01/textures/vintage_cabinet_01_{s}_diff_1k.jpg').convert('RGB')).astype(float)/255;sv(np.clip(c**.78*np.array((1.45,1.22,1.05)),0,1),d)
sv(tone(o,(196,140,82),1.1),'desk.jpg');sv(tone(op('dwood2.jpg'),(112,52,30),.8),'door2.jpg')
# sheet of small things 1024: the upper 128 = colors, 16x2 of 64
A=Image.new('RGB',(1024,1024),(200,200,200));d=ImageDraw.Draw(A)
PAL=dict(white=(238,238,234),cream=(236,226,200),grey=(150,152,156),dgrey=(74,76,82),black=(24,24,28),alu=(196,200,206),blue=(44,74,138),lblue=(120,160,208),navy=(28,38,74),red=(188,42,46),yellow=(246,186,28),orange=(222,120,44),green=(58,122,78),dgreen=(34,74,54),pink=(238,150,172),brown=(84,48,28),
 wood=(150,92,50),dwood=(66,36,22),lwood=(204,156,100),card=(192,150,104),brass=(190,146,62),kettle=(206,186,132),steel=(176,180,184),toe=(36,84,150),shoe=(240,240,236),tube=(252,250,240),bin=(92,116,138),lead=(60,50,44),leaf=(74,126,58),pot=(176,92,58),frame=(176,170,158),cord=(38,36,40))
for i,(k,c) in enumerate(PAL.items()): x,y=i%16*64,i//16*64;d.rectangle((x,y,x+63,y+63),fill=c)
R={}
def reg(k,x,y,w,h): R[k]=(x,y,w,h);return x,y,w,h
F=lambda s:ImageFont.truetype(D+'../fonts/'+[f for f in os.listdir(D+'../fonts') if f.lower().endswith('.ttf') and 'yomogi' in f.lower()][0],s)
def spines(k,x,y,w,h,cols,lab):
    reg(k,x,y,w,h);q=x
    while q<x+w-13:
        b=random.randint(*lab['w']);b=min(b,x+w-q) if x+w-q-b>13 else x+w-q;c=random.choice(cols);d.rectangle((q,y,q+b-1,y+h-1),fill=c);d.line((q,y,q,y+h),fill=tuple(int(v*.45) for v in c),width=2);d.line((q+b-2,y,q+b-2,y+h),fill=tuple(int(v*.7) for v in c),width=2)
        if lab.get('binder'):
            d.rectangle((q+5,y+14,q+b-7,y+h*.48),fill=(248,248,244))
            for t in range(3): d.line((q+b//2-5,y+22+t*11,q+b//2+4,y+22+t*11),fill=(90,100,130),width=2)
            d.ellipse((q+b//2-6,y+h*.72-6,q+b//2+6,y+h*.72+6),fill=(40,46,60))
        else:
            l=tuple(min(255,int(v*1.5+45)) for v in c);d.rectangle((q+4,y+h*.16,q+b-5,y+h*.2),fill=l);d.rectangle((q+4,y+h*.78,q+b-5,y+h*.82),fill=l);d.rectangle((q+b*.35,y+h*.28,q+b*.62,y+h*.6),fill=l)
        q+=b
spines('binders',0,128,1024,128,[(66,108,150),(52,92,132),(224,226,224),(210,214,214),(78,122,158)],dict(w=(34,42),binder=1))
spines('old',0,256,512,112,[(74,40,30),(52,34,30),(94,58,38),(40,42,56),(60,66,52),(104,74,48)],dict(w=(20,40)));spines('books',512,256,512,112,[(178,58,48),(58,110,80),(222,196,120),(60,84,140),(206,120,60),(110,150,150),(150,60,90)],dict(w=(14,32)))
# door: frosted glass in lead with green squares
x,y,w,h=reg('glass',0,368,256,300);d.rectangle((x,y,x+w,y+h),fill=(222,226,216))
cs=[0,38,84,128,172,218,255];rs=[0,60,120,180,240,299]
for i in range(6):
    for j in range(5):
        c=(random.randint(214,232),)*2+(random.randint(202,216),);c=(118,158,104) if (i in(1,4) and j in(1,3)) else (204,214,190) if (i in(1,4)) or (j in(1,3) and i in(0,5)) else c;d.rectangle((x+cs[i],y+rs[j],x+cs[i+1],y+rs[j+1]),fill=c)
for c in cs: d.line((x+c,y,x+c,y+h),fill=(70,62,54),width=4)
for c in rs: d.line((x,y+c,x+w,y+c),fill=(70,62,54),width=4)
# boombox in the spirit of a 1980 studio model: black body, one round speaker, cassette on the left
x,y,w,h=reg('radio',256,368,512,300);d.rectangle((x,y,x+w,y+h),fill=(38,37,38));d.rectangle((x,y,x+w,y+66),fill=(196,190,178));d.rectangle((x+36,y+12,x+w-120,y+54),fill=(24,24,26))
for i in range(30): d.line((x+60+i*10,y+(26 if i%5 else 22),x+60+i*10,y+34),fill=(210,206,190),width=2)
d.line((x+196,y+14,x+196,y+52),fill=(80,220,120),width=3);d.rectangle((x+w-108,y+12,x+w-46,y+54),fill=(238,226,180));d.line((x+w-78,y+50,x+w-62,y+20),fill=(180,40,30),width=3)
for i in range(5): d.line((x+w-32,y+16+i*8,x+w-14,y+16+i*8),fill=(60,60,62),width=3)
cx,cy=x+318,y+184;[d.ellipse((cx-r,cy-r,cx+r,cy+r),fill=c) for r,c in((108,(18,18,19)),(104,(206,200,188)),(94,(30,30,31)))]
for i in range(-88,89,7):
    for j in range(-88,89,7):
        if i*i+j*j<86*86: d.point((cx+i,cy+j),fill=(92,92,92));d.point((cx+i+1,cy+j),fill=(76,76,76))
d.ellipse((cx-28,cy-28,cx+28,cy+28),fill=(44,44,45))
d.rounded_rectangle((x+22,y+84,x+190,y+196),8,fill=(16,16,17),outline=(90,88,84),width=3);d.rectangle((x+50,y+118,x+164,y+172),fill=(226,222,206));d.rectangle((x+50,y+136,x+164,y+158),fill=(224,128,140));[d.ellipse((q-8,y+139,q+8,y+155),fill=(30,28,30)) for q in(x+82,x+132)]
d.ellipse((x+446,y+84,x+496,y+134),fill=(190,186,176));d.ellipse((x+453,y+91,x+489,y+127),fill=(28,28,29));d.rectangle((x+450,y+176,x+478,y+250),outline=(150,148,140),width=2);d.rectangle((x+26,y+214,x+96,y+232),fill=(12,12,13));d.text((x+30,y+252),"音楽室",fill=(214,208,190),font=F(24))
# sheet music, notes, calendar
x,y,w,h=reg('score',768,368,256,180);d.rectangle((x,y,x+w,y+h),fill=(246,243,232));d.line((x+128,y,x+128,y+h),fill=(170,164,150),width=3)
for p in (x+12,x+140):
    for s in range(4):
        for l in range(5): d.line((p,y+22+s*40+l*5,p+104,y+22+s*40+l*5),fill=(110,108,112),width=1)
        for i in range(9): nx=p+10+i*11;ny=y+22+s*40+random.randint(0,18);d.ellipse((nx-3,ny-2,nx+3,ny+2),fill=(26,26,34));d.line((nx+3,ny,nx+3,ny-13),fill=(26,26,34),width=1)
x,y,w,h=reg('keys',768,548,256,60);d.rectangle((x,y,x+w,y+h),fill=(246,244,236))
for i in range(36): q=x+i*256/36;d.line((q,y,q,y+h),fill=(150,148,144),width=1)
for i in range(36):
    if i%7 not in(2,6): q=x+(i+.72)*256/36;d.rectangle((q,y,q+3,y+36),fill=(22,22,26))
x,y,w,h=reg('speaker',768,608,128,60);d.rectangle((x,y,x+w,y+h),fill=(92,66,48))
for i in range(4,124,5):
    for j in range(4,56,5): d.point((x+i,y+j),fill=(30,20,16));d.point((x+i+1,y+j),fill=(38,26,20))
x,y,w,h=reg('dots',896,608,128,60);d.rectangle((x,y,x+w,y+h),fill=(222,120,160))
for i in range(12):
    for j in range(5): q=(x+6+i*11+(j%2)*5,y+6+j*12);d.ellipse((q[0]-3,q[1]-3,q[0]+3,q[1]+3),fill=(250,226,236))
def paper(k,x,w,h,c,fn): x,y,w,h=reg(k,x,668,w,h);d.rectangle((x,y,x+w,y+h),fill=c);fn(x,y,w,h)
def lines(x,y,w,h,hd=(180,50,60),n=7):
    d.rectangle((x+10,y+12,x+w-10,y+34),fill=hd)
    for i in range(n): d.line((x+12,y+50+i*16,x+w-random.randint(14,46),y+50+i*16),fill=(120,120,130),width=3)
def cal(x,y,w,h):
    d.rectangle((x,y,x+w,y+h*.42),fill=(140,190,220));d.polygon([(x,y+h*.42),(x+w*.3,y+h*.2),(x+w*.55,y+h*.34),(x+w*.8,y+h*.16),(x+w,y+h*.42)],fill=(90,146,96));d.ellipse((x+w*.7,y+8,x+w*.86,y+8+w*.16),fill=(250,240,190))
    for i in range(7):
        for j in range(5): d.rectangle((x+8+i*(w-14)/7,y+h*.5+j*h*.09,x+16+i*(w-14)/7,y+h*.5+j*h*.09+7),fill=(190,60,60) if i==0 else (90,90,100))
paper('n1',0,128,170,(250,248,240),lambda *a:lines(*a));paper('n2',128,128,170,(250,232,160),lambda *a:lines(*a,hd=(60,100,160),n=6));paper('n3',256,128,170,(206,232,214),lambda *a:lines(*a,hd=(60,130,90),n=5));paper('cal',384,128,170,(250,250,248),cal)
def club(x,y,w,h): d.text((x+w/2,y+44),"軽音部",fill=(186,46,62),font=F(44),anchor='mm');d.text((x+w/2,y+92),"部員募集中",fill=(50,56,84),font=F(28),anchor='mm');[d.ellipse((x+20+i*28,y+124+(i%2)*10,x+34+i*28,y+136+(i%2)*10),fill=c) for i,c in enumerate(((226,90,100),(80,120,190),(240,190,60),(110,170,110),(150,110,180)))]
paper('club',512,170,170,(255,250,238),club)
def label(x,y,w,h): d.rectangle((x+6,y+h*.42,x+w-6,y+h*.5),fill=(214,190,150));d.text((x+w/2,y+h*.24),"楽譜",fill=(66,44,30),font=F(40),anchor='mm')
paper('box',682,170,170,(192,150,104),label)
x,y,w,h=reg('ply',852,668,172,170);A.paste(Image.fromarray((np.clip(tone(o[:170,:172],(150,92,50),1.3),0,1)*255).astype('u1')),(x,y))
A.save(T+'atlas.jpg',quality=93,subsampling=0);open(D+'atlas.txt','w').write(repr((PAL and {k:i for i,k in enumerate(PAL)},R)))
