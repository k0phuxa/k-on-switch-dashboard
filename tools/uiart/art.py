#!/usr/bin/env python3
# Draws romfs/ui/ui.png (buttons, paper, cloth: all our own) and romfs/ui/st.png (stickers), writes src/ui_atlas.inc with coordinates
#   tools/venv/bin/python tools/uiart/art.py RENDER_FOLDER   (sticker renders come from isotool/parts/stick.cpp)
import sys,os,subprocess,io,math,tempfile
import numpy as np,cv2
from PIL import Image
R=os.path.realpath(os.path.join(os.path.dirname(os.path.realpath(__file__)),'..','..'));SS=4;RSVG=os.environ.get('RSVG','/opt/local/bin/rsvg-convert')
INK,DEEP,CORAL,CREAM='#5C1F2B','#C02C45','#F4808D','#FFF8EF'
_fc=tempfile.mkdtemp()+'/f.conf';open(_fc,'w').write('<?xml version="1.0"?><!DOCTYPE fontconfig SYSTEM "fonts.dtd"><fontconfig><dir>'+R+'/fonts</dir><cachedir>'+os.path.dirname(_fc)+'</cachedir></fontconfig>');os.environ['FONTCONFIG_FILE']=_fc
def svg(w,h,body,ss=SS):   # draw larger and scale down: clean edges
    s='<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %g %g">%s</svg>'%(w*ss,h*ss,w,h,body)
    p=subprocess.run([RSVG],input=s.encode(),stdout=subprocess.PIPE,check=True).stdout
    return Image.open(io.BytesIO(p)).convert('RGBA')
def pm(im,w,h):   # downscaling in premultiplied alpha
    a=np.asarray(im).astype(np.float32)/255;a=a.copy();a[...,:3]*=a[...,3:];b=cv2.resize(a,(w,h),interpolation=cv2.INTER_AREA);return b
def lay(w,h,body,tex=None):
    b=pm(svg(w,h,body),w,h)
    if tex is not None:t=np.tile(tex,(h//tex.shape[0]+1,w//tex.shape[1]+1))[:h,:w,None];b[...,:3]=np.clip(b[...,:3]*t,0,b[...,3:])
    return b
def comp(*L):
    o=L[0].copy()
    for l in L[1:]:o=l+o*(1-l[...,3:])
    return o
def done(b):
    a=b[...,3:];c=np.where(a>1e-4,b[...,:3]/np.maximum(a,1e-4),0);return np.clip(np.concatenate([c,a],2)*255+.5,0,255).astype(np.uint8)
rs=np.random.RandomState(7)
def noise(n,s):   # seamless noise
    a=rs.randn(n,n).astype(np.float32);a=np.tile(a,(3,3));a=cv2.GaussianBlur(a,(0,0),s)[n:2*n,n:2*n];return a/a.std()
def weave(n=64,amp=.05):
    o=np.zeros((n,n),np.float32)
    for y in range(n):
        for x in range(n):
            cx,cy=x//4,y//4;u,v=x%4,y%4;t=(v if (cx+cy)%2 else u);l=(u if (cx+cy)%2 else v);o[y,x]=[-.9,.55,.8,-.5][t]+[-.35,.2,.2,-.35][l]
    return 1+amp*(o-o.mean())+.010*noise(n,1.2)
PAPER=1+.009*noise(64,.8);CLOTH=weave(64,.050);DARKT=1+.055*np.clip(noise(64,1.1),-1.6,1.6)
P={}   # name -> picture
def grad(i,a,b,x2=0,y2=1):return '<linearGradient id="%s" x1="0" y1="0" x2="%g" y2="%g"><stop offset="0" stop-color="%s"/><stop offset="1" stop-color="%s"/></linearGradient>'%(i,x2,y2,a,b)
def blur(i,s):return '<filter id="%s" x="-50%%" y="-50%%" width="200%%" height="200%%"><feGaussianBlur stdDeviation="%g"/></filter>'%(i,s)
def rr(x,y,w,h,r,at):return '<rect x="%g" y="%g" width="%g" height="%g" rx="%g" %s/>'%(x,y,w,h,r,at)
def stitch(S,C,i,r,col,wd=2,dark=None):   # stitching around a nine-slice: corner C, inset i; fits a tile of 64 exactly
    o='';e=S-C;L=2*(C-i-r)+math.pi*r/2;n=round(L/16);p=L/n;d=p*.62
    def seg(path,p,d,dy):
        return '<path d="%s" fill="none" stroke="%s" stroke-width="%g" stroke-linecap="round" stroke-dasharray="%g %g" stroke-dashoffset="%g" transform="translate(0 %g)"/>'
    for dy,c in ([(1.1,dark)] if dark else [])+[(0,col)]:
        def draw(path,p):
            d=p*.62-wd*.5;return '<path d="%s" fill="none" stroke="%s" stroke-width="%g" stroke-linecap="round" stroke-dasharray="%g %g" stroke-dashoffset="%g" transform="translate(0 %g)"/>'%(path,c,wd,d,p-d,-(p-d)/2,dy)
        for q in range(4):
            o+='<g transform="rotate(%d %g %g)">'%(q*90,S/2,S/2)+draw('M%g %gV%gA%g %g 0 0 1 %g %gH%g'%(i,C,i+r,r,r,i+r,i,C),p)+draw('M%g %gH%g'%(C,i,e),16)+'</g>'
    return o
# ---- panels 160x160: corner 48, tile 64, shadow margin 14 ----
def panel(base,base2,edge,rad,tex,st,sh=.30,rim=None,m=14,shc='#3A0A14',S=160):
    w=S-2*m;s=lay(S,S,'<defs>'+blur('b',5)+blur('c',1.6)+'</defs>'+rr(m+1,m+5,w-2,w-1,rad,'fill="%s" opacity="%g" filter="url(#b)"'%(shc,sh))+rr(m,m+1.5,w,w,rad,'fill="%s" opacity="%g" filter="url(#c)"'%(shc,sh*.8)))
    b=lay(S,S,'<defs>'+grad('g',base,base2)+'</defs>'+rr(m,m,w,w,rad,'fill="url(#g)"'),tex)
    e=lay(S,S,rr(m+.75,m+.75,w-1.5,w-1.5,rad-.75,'fill="none" stroke="%s" stroke-width="1.5"'%edge)+(rr(m+2.2,m+2.2,w-4.4,w-4.4,rad-2,'fill="none" stroke="%s" stroke-width="1.4"'%rim) if rim else '')+(st or ''))
    return comp(s,b,e)
P['paper']=panel(CREAM,CREAM,'#E9CFC2',18,PAPER,stitch(160,48,24,10,'#EE8E99',2.2,'#FFFFFF'),rim='rgba(255,255,255,.9)')
P['pink']=panel('#F79AA5','#F79AA5','#D9606F',18,CLOTH,stitch(160,48,24,10,'#FFF3EC',2.4,'#C8596A'),rim='rgba(255,255,255,.35)')
P['dark']=panel('#4A1E27','#4A1E27','#2A0C12',18,DARKT,stitch(160,48,24,10,'#E8B9A0',2,'#22070C'),sh=.34,rim='rgba(255,220,205,.16)')
P['card']=panel('#FFFDFB','#FFFDFB','#E3D3CB',10,1+(PAPER-1)*.4,'',rim='rgba(255,255,255,1)')
# hint strip: 3 horizontal parts, height 44 + margins 10; tile 64
def strip(c,tex,st,std,edge,sh=.32,op=1):
    W,H,m=144,64,10;b='<defs>'+blur('b',3.5)+'</defs>'+rr(m,m+4,W-2*m,44,22,'fill="#3A0A14" opacity="%g" filter="url(#b)"'%sh)
    line='<path d="M40 %g H104" stroke="%s" stroke-width="1.8" stroke-linecap="round" stroke-dasharray="7.2 8.8" stroke-dashoffset="-4.4" fill="none"/>'
    caps=''
    for t in (0,180):caps+='<path transform="rotate(%d 72 32)" d="M40 15.5H31.5A16.5 16.5 0 0 0 31.5 48.5H40" fill="none" stroke="%s" stroke-width="1.8" stroke-linecap="round" stroke-dasharray="7.2 7.16" stroke-dashoffset="-3.6"/>'%(t,st)
    return comp(lay(W,H,b),lay(W,H,rr(m,m,W-2*m,44,22,'fill="%s"'%c),tex),lay(W,H,rr(m+.75,m+.75,W-2*m-1.5,42.5,21.2,'fill="none" stroke="%s" stroke-width="1.5"'%edge)+(line%(15.5,st)+line%(48.5,st)+caps if st else '')))
P['strip']=strip('#4A1E27',DARKT,'#D9A68F',None,'#2A0C12')
P['strip_pink']=strip('#F79AA5',CLOTH,'#FFF3EC',None,'#D9606F')
# ---- buttons: height 64, margins 12, cap 44 ----
def btn(top,bot,rimc,side,gloss,W=124,H=88,r=32,m=12):
    w,h=W-2*m,H-2*m
    return lay(W,H,'<defs>'+grad('g',top,bot)+grad('s','rgba(255,255,255,%g)'%gloss,'rgba(255,255,255,%g)'%(gloss*.15))+blur('b',3.2)+'</defs>'
      +rr(m+1,m+6,w-2,h-1,r,'fill="#3A0A14" opacity=".34" filter="url(#b)"')+rr(m,m+3,w,h-1,r,'fill="%s"'%side)+rr(m,m,w,h-2,r,'fill="%s"'%rimc)
      +rr(m+4,m+4,w-8,h-10,r-4,'fill="url(#g)"')+rr(m+4.6,m+4.6,w-9.2,h-11.2,r-4.6,'fill="none" stroke="rgba(120,20,40,.18)" stroke-width="1.2"')+rr(m+9,m+7,w-18,h*.36,h*.18,'fill="url(#s)"'))
P['btn']=btn('#FFFDF8','#FBE9E0','#F49AA5','#D06373',.9)
P['btn_on']=btn('#F98E9A','#EA5F74','#FFFDFB','#C9A39F',.45)
def disc(top,bot,rimc,side,gloss,D=96,m=14):
    S=D+2*m;c=S/2;r=D/2
    return lay(S,S,'<defs>'+grad('g',top,bot)+grad('s','rgba(255,255,255,%g)'%gloss,'rgba(255,255,255,0)')+blur('b',3.6)+'</defs><circle cx="%g" cy="%g" r="%g" fill="#3A0A14" opacity=".36" filter="url(#b)"/>'%(c,c+6,r-1)
      +'<circle cx="%g" cy="%g" r="%g" fill="%s"/><circle cx="%g" cy="%g" r="%g" fill="%s"/>'%(c,c+3.5,r-.5,side,c,c-.5,r,rimc)+'<circle cx="%g" cy="%g" r="%g" fill="url(#g)" stroke="rgba(120,20,40,.18)" stroke-width="1.4"/>'%(c,c-.5,r-5.5)
      +'<ellipse cx="%g" cy="%g" rx="%g" ry="%g" fill="url(#s)"/>'%(c,c-r*.42,r*.66,r*.36))
P['disc']=disc('#FFFDF8','#FBE6DD','#F49AA5','#D06373',.95);P['disc_on']=disc('#F98E9A','#E8586E','#FFFDFB','#C9A39F',.5)
# selection frame: soft glow and a thick line. Pill, circle, rectangle (corner 40, tile 64)
def ring(W,H,m,r,wd=5):return lay(W,H,'<defs>'+blur('b',4)+'</defs>'+rr(m,m,W-2*m,H-2*m,r,'fill="none" stroke="#FF6F86" stroke-width="%g" opacity=".75" filter="url(#b)"'%(wd+4))+rr(m,m,W-2*m,H-2*m,r,'fill="none" stroke="#FFFFFF" stroke-width="%g"'%(wd+3))+rr(m,m,W-2*m,H-2*m,r,'fill="none" stroke="#E0364F" stroke-width="%g"'%wd))
P['ring']=ring(140,104,14,38);P['ring_o']=ring(136,136,13,55)
P['frame']=comp(ring(160,160,18,16,8),lay(160,160,stitch(160,48,18,14,'#FFF3EC',2.2)))
P['row']=lay(96,56,'<defs>'+grad('g','#FCD3D8','#F9BFC8')+'</defs>'+rr(2,3,92,51,13,'fill="#E58C9A" opacity=".55"')+rr(2,2,92,50,13,'fill="url(#g)"')+rr(3,3,90,48,12,'fill="none" stroke="#FFFFFF" stroke-width="1.6" opacity=".75"'))
# ---- bookmark tab (white, tinted): cap 24, height 60 ----
P['tab']=lay(96,72,'<defs>'+grad('g','#FFFFFF','#F3EDEA')+blur('b',3)+'</defs><path d="M8 70V24A14 14 0 0 1 22 10H74A14 14 0 0 1 88 24V70Z" fill="#3A0A14" opacity=".30" filter="url(#b)"/><path d="M8 72V22A14 14 0 0 1 22 8H74A14 14 0 0 1 88 22V72Z" fill="url(#g)"/><path d="M9.2 72V22A12.8 12.8 0 0 1 22 9.2H74A12.8 12.8 0 0 1 86.8 22V72" fill="none" stroke="rgba(92,31,43,.22)" stroke-width="1.6"/><path d="M12 72V23A10.5 10.5 0 0 1 22.5 12.4H73.5A10.5 10.5 0 0 1 84 23V72" fill="none" stroke="#FFFFFF" stroke-width="1.6" opacity=".9"/>')
# ---- switch 84x40 (margins 8) and its knob ----
def well(a,b,edge):return lay(100,56,'<defs>'+grad('g',a,b)+blur('b',2.2)+grad('r','#E7D3C9','#FFFFFF')+'<clipPath id="k">'+rr(11,11,78,34,17,'')+'</clipPath></defs>'+rr(8,8,84,40,20,'fill="url(#r)"')+rr(8.6,8.6,82.8,38.8,19.4,'fill="none" stroke="%s" stroke-width="1.2"'%edge)+rr(11,11,78,34,17,'fill="url(#g)"')+'<g clip-path="url(#k)">'+rr(8,6,84,40,20,'fill="none" stroke="#2A0510" stroke-width="7" opacity=".42" filter="url(#b)"')+'</g>')
P['sw_off']=well('#A88F8D','#C6B1AC','#C9A9A0');P['sw_on']=well('#EF5F76','#FF97A2','#D9808C')
P['knob']=lay(56,60,'<defs>'+blur('b',2.6)+'<radialGradient id="g" cx=".36" cy=".28" r=".85"><stop offset="0" stop-color="#FFFFFF"/><stop offset=".45" stop-color="#E6E3E6"/><stop offset=".8" stop-color="#A9A4AC"/><stop offset="1" stop-color="#D9D6DC"/></radialGradient>'+grad('q','#F4F2F5','#77707A')+'</defs><circle cx="28" cy="32" r="17" fill="#2A0510" opacity=".5" filter="url(#b)"/><circle cx="28" cy="28" r="17.5" fill="url(#q)"/>'+''.join('<path d="M28 11.2v3.4" stroke="#6D6670" stroke-width="1.3" transform="rotate(%d 28 28)"/>'%(i*15) for i in range(24))+'<circle cx="28" cy="28" r="13.6" fill="url(#g)" stroke="#8B848E" stroke-width=".8"/><ellipse cx="24.5" cy="21.5" rx="6" ry="3.4" fill="#fff" opacity=".9" transform="rotate(-25 24.5 21.5)"/>')
# ---- fader: slot, fill, pick ----
P['slot']=lay(48,24,'<defs>'+blur('b',1.6)+'<clipPath id="k">'+rr(5,6,38,12,6,'')+'</clipPath></defs>'+rr(4,5.6,40,14,7,'fill="#FFFFFF" opacity=".85"')+rr(5,6,38,12,6,'fill="#B9969A"')+'<g clip-path="url(#k)">'+rr(2,3.5,44,16,8,'fill="none" stroke="#3A0A14" stroke-width="5" opacity=".55" filter="url(#b)"')+'</g>')
P['fill']=lay(48,24,'<defs>'+grad('g','#FFA3AD','#E9546B')+'</defs>'+rr(6,7,36,10,5,'fill="url(#g)"')+rr(9,8.4,30,2.4,1.2,'fill="#fff" opacity=".55"'))
PK='M32 57C28 57 10 32 8.5 22C7 11 18 8 32 8C46 8 57 11 55.5 22C54 32 36 57 32 57Z'
P['pick']=lay(64,72,'<defs>'+blur('b',3)+blur('c',3.4)+grad('g','#FF9AA6','#D93A55')+'<clipPath id="k"><path d="%s"/></clipPath></defs><path d="%s" fill="#2A0510" opacity=".45" filter="url(#b)" transform="translate(0 5)"/><path d="%s" fill="url(#g)"/>'%(PK,PK,PK)
  +'<g clip-path="url(#k)"><g filter="url(#c)" opacity=".55"><path d="M4 26C18 14 26 34 40 22S60 20 62 14" stroke="#FFE3E0" stroke-width="6" fill="none"/><path d="M8 44C22 30 30 48 52 32" stroke="#FFD0CF" stroke-width="5" fill="none"/></g></g><path d="%s" fill="none" stroke="#FFF4F0" stroke-width="2.6" transform="translate(32 30) scale(.93) translate(-32 -30)" opacity=".85"/><path d="%s" fill="none" stroke="#A8203A" stroke-width="1.2"/><path d="M16 17C22 12.5 40 12 47 16" stroke="#fff" stroke-width="3" stroke-linecap="round" fill="none" opacity=".8"/>'%(PK,PK))
# ---- console buttons: white Switch Lite plastic. Height 34 + margins 4 ----
def cap(path,W=50,H=44):return lay(W,H,'<defs>'+grad('g','#FFFFFF','#EDE6E3')+blur('b',1.5)+'</defs><g transform="translate(0 3)"><path d="%s" fill="#1C0509" opacity=".5" filter="url(#b)"/></g><g transform="translate(0 1.8)"><path d="%s" fill="#B9A9A6"/></g><path d="%s" fill="url(#g)"/><path d="%s" fill="none" stroke="#fff" stroke-width="1.2" transform="translate(%g 20) scale(.92 .9) translate(-%g -20)"/>'%(path,path,path,path,W/2,W/2))
P['key']=cap('M20 4H30A16 16 0 0 1 30 36H20A16 16 0 0 1 20 4Z');P['key_l']=cap('M22 4H42A5 5 0 0 1 47 9V31A5 5 0 0 1 42 36H9A5 5 0 0 1 4 31V20A16 16 0 0 1 22 4Z');P['key_r']=P['key_l'][:,::-1].copy()
# ---- tag: cotton ribbon with stitching at the ends. Height 48, margins 8, cap 32 ----
def tag(c,edge,st,std,tex):
    W,H=128,64;z=''
    for x in (22,106):
        for k in range(5):z+='<path d="M%g %gl%g 6.4" stroke="%s" stroke-width="2" stroke-linecap="round"/><path d="M%g %gl%g 6.4" stroke="%s" stroke-width="2" stroke-linecap="round"/>'%(x-1.6,13+k*8.1,0,std,x-2,12+k*8.1,0,st)
    s='M9 8H119L118 12L120 16L118 20L120 24L118 28L120 32L118 36L120 40L118 44L120 48L118 52L119 56H9L10 52L8 48L10 44L8 40L10 36L8 32L10 28L8 24L10 20L8 16L10 12Z'
    return comp(lay(W,H,'<defs>'+blur('b',2.6)+'</defs><path d="%s" fill="#3A0A14" opacity=".42" filter="url(#b)" transform="translate(0 3)"/>'%s),lay(W,H,'<path d="%s" fill="%s"/>'%(s,c),tex),lay(W,H,'<path d="M10 10.2H118M10 53.8H118" stroke="%s" stroke-width="1.4"/><path d="M10 8.8H118" stroke="#fff" stroke-width="1" opacity=".5"/>'%edge+z))
P['tag']=tag('#FFF7EC','#EBD6C8','#EB7D8B','#D9C2B4',CLOTH);P['tag_pink']=tag('#F58C99','#DE6A7A','#FFF6EF','#C35467',CLOTH);P['tag_dark']=tag('#4A1E27','#6A323C','#E8B9A0','#22070C',1+(CLOTH-1)*1.6)
# ---- torn sheet: 3 parts, height 56, cap 40, tile 64 ----
def torn():
    W,H=144,72;r=np.random.RandomState(3);L=[];top=[(40,8),(104,8)];y=8;pts=[]
    def edge(x0,side):
        o=[];y=8
        while y<64:o.append((x0+side*(r.uniform(-3,3.5)),y));y+=r.uniform(2.2,4.4)
        o.append((x0,64));return o
    a=edge(12,1);b=edge(132,-1);path='M'+' L'.join('%.1f %.1f'%p for p in a)+' L'+' L'.join('%.1f %.1f'%p for p in reversed(b))+'Z'
    a2=[(x+3.2+r.uniform(-1,1.4),y) for x,y in a];b2=[(x-3.2+r.uniform(-1.4,1),y) for x,y in b];p2='M'+' L'.join('%.1f %.1f'%p for p in a2)+' L'+' L'.join('%.1f %.1f'%p for p in reversed(b2))+'Z'
    return comp(lay(W,H,'<defs>'+blur('b',3)+'</defs><path d="%s" fill="#3A0A14" opacity=".45" filter="url(#b)" transform="translate(0 4)"/>'%path),lay(W,H,'<path d="%s" fill="#FFFFFF"/>'%path),lay(W,H,'<path d="%s" fill="#FFF6E6"/><path d="M8 20H136M8 36H136M8 52H136" stroke="#BFD0E4" stroke-width="1.2" opacity=".75"/><path d="M29 8V64" stroke="#F0A0A8" stroke-width="1.4" opacity=".8"/>'%p2,PAPER))
P['torn']=torn()
# ---- label of an object and its tail ----
P['label']=lay(80,80,'<defs>'+blur('b',4)+'</defs>'+rr(12,17,56,54,14,'fill="#3A0A14" opacity=".38" filter="url(#b)"')+rr(12,12,56,56,14,'fill="#F08795"')+rr(14.5,14.5,51,51,11.5,'fill="#FFF9F1"')+rr(16,16,48,48,10,'fill="none" stroke="#fff" stroke-width="1.6"'))
P['tail']=lay(40,28,'<path d="M4 -4L20 24L36 -4Z" fill="#F08795" stroke="#F08795" stroke-width="3" stroke-linejoin="round"/><path d="M7 -5L20 19L33 -5Z" fill="#FFF9F1"/>')
P['badge']=lay(44,40,'<defs>'+blur('b',1.6)+grad('g','#F4586E','#D5304A')+'</defs>'+rr(5,6,34,30,15,'fill="#3A0A14" opacity=".45" filter="url(#b)"')+rr(5,4,34,30,15,'fill="#fff"')+rr(7.6,6.6,28.8,24.8,12.4,'fill="url(#g)"')+rr(12,8.4,20,7,3.5,'fill="#fff" opacity=".3"'))
# ---- tape, magnets ----
def tape():
    W,H=112,40;z=lambda x,s:' '.join('L%g %g'%(x+(s if k%2 else 0),6+k*3.5) for k in range(9))
    p='M6 6 L106 6 %s L6 34 %s Z'%(z(106,-4),' '.join('L%g %g'%(6+(4 if k%2 else 0),34-k*3.5) for k in range(9)))
    return lay(W,H,'<defs>'+blur('b',1.6)+'</defs><path d="%s" fill="#3A0A14" opacity=".22" filter="url(#b)" transform="translate(0 2)"/><path d="%s" fill="#FFFFFF" opacity=".80"/><g opacity=".5" fill="#F7A8B2">%s</g><path d="M8 8.5H104" stroke="#fff" stroke-width="2" opacity=".8"/>'%(p,p,''.join('<circle cx="%g" cy="%g" r="2.6"/>'%(14+k*7,13 if k%2 else 27) for k in range(13))+''.join('<circle cx="%g" cy="20" r="2.6"/>'%(17.5+k*14) for k in range(6))))
P['tape']=tape()
def magnet(a,b,c):return lay(72,76,'<defs>'+blur('b',3.4)+'<radialGradient id="g" cx=".38" cy=".3" r=".8"><stop offset="0" stop-color="%s"/><stop offset=".6" stop-color="%s"/><stop offset="1" stop-color="%s"/></radialGradient></defs><circle cx="38" cy="42" r="25" fill="#1C0509" opacity=".5" filter="url(#b)"/><circle cx="36" cy="36" r="27" fill="%s"/><circle cx="36" cy="35" r="26" fill="url(#g)"/><circle cx="36" cy="35.5" r="18.5" fill="none" stroke="#fff" stroke-width="1.6" opacity=".28"/><circle cx="36" cy="34.6" r="18.5" fill="none" stroke="%s" stroke-width="1.4" opacity=".6"/><ellipse cx="28" cy="22" rx="10" ry="5" fill="#fff" opacity=".75" transform="rotate(-28 28 22)"/>'%(a,b,c,c,c))
P['mag_red']=magnet('#FF9FA9','#E8485F','#A51E38');P['mag_steel']=magnet('#FFFFFF','#C9C7CE','#7C7883');P['mag_mint']=magnet('#BDF3DC','#57C3A0','#2C8469');P['mag_yellow']=magnet('#FFF3B5','#F7C84B','#C28A17')
# ---- battery cup: cup and tea separately ----
CUP='M9 14H45C45 30 40 41 33 43H21C14 41 9 30 9 14Z'
P['cup']=lay(68,56,'<defs>'+blur('b',1.8)+grad('g','#FFFFFF','#EADDD8',1,0)+'</defs><ellipse cx="28" cy="49" rx="24" ry="4.4" fill="#1C0509" opacity=".35" filter="url(#b)"/><path d="M43 19C56 15 58 32 40 33" fill="none" stroke="#C9A8A2" stroke-width="6.4"/><path d="M43 19C56 15 58 32 40 33" fill="none" stroke="#fff" stroke-width="3.8"/><ellipse cx="27" cy="46.4" rx="23" ry="3.8" fill="#fff" stroke="#C9A8A2" stroke-width="1.3"/><path d="%s" fill="url(#g)" stroke="#C9A8A2" stroke-width="1.5"/><path d="M12.6 17H41.4C41 29 37 38 31.6 40H22.4C17 38 13 29 12.6 17Z" fill="#B78F88" opacity=".35"/>'%CUP)
P['tea']=lay(68,56,'<defs>'+grad('g','#E9704A','#B5341F')+'</defs><path d="M12.6 17H41.4C41 29 37 38 31.6 40H22.4C17 38 13 29 12.6 17Z" fill="url(#g)"/><path d="M16 20C17 28 19 34 23 37" stroke="#fff" stroke-width="2.4" stroke-linecap="round" fill="none" opacity=".55"/>')
# ---- checkered cloth of the curtain, 128x128 ----
g=np.zeros((128,128,4),np.float32);g[...,3]=1;base=np.array([.992,.925,.930]);md=np.array([.976,.800,.822]);dk=np.array([.955,.640,.680])
for y in range(128):
    for x in range(128):n=(x//64)+(y//64);g[y,x,:3]=[base,md,dk][n]
g[...,:3]*=np.tile(CLOTH,(2,2))[...,None];P['check']=np.clip(g,0,1)
# ---- cassette for the waiting screen ----
def screw(x,y):return '<circle cx="%g" cy="%g" r="5" fill="#CFC8CB" stroke="#8B7F86" stroke-width="1"/><path d="M%g %gl5 -5" stroke="#6D6269" stroke-width="1.6"/>'%(x,y,x-2.5,y+2.5)
P['tape_c']=comp(lay(320,214,'<defs>'+blur('b',6)+grad('g','#F79AA6','#E46478')+'</defs>'+rr(16,20,288,182,16,'fill="#3A0A14" opacity=".42" filter="url(#b)"')+rr(14,10,292,186,16,'fill="#B73A52"')+rr(14,8,292,185,16,'fill="url(#g)"')+rr(17,11,286,179,13,'fill="none" stroke="#fff" stroke-width="2" opacity=".5"')+screw(30,25)+screw(290,25)+screw(30,177)+screw(290,177)),
  lay(320,214,rr(40,24,240,118,8,'fill="#FFF8EC"'),PAPER),
  lay(320,214,'<path d="M52 44H268M52 60H268" stroke="#BFD0E4" stroke-width="1.6"/>'+rr(40,76,240,22,0,'fill="#F7C84B"')+rr(40,98,240,22,0,'fill="#F08091"')+rr(76,72,168,54,27,'fill="#4A2530"')+rr(78,74,164,50,25,'fill="none" stroke="#fff" stroke-width="1.4" opacity=".35"')+rr(136,80,48,38,4,'fill="#1E0C12"')+'<circle cx="126" cy="99" r="26" fill="#2A1218"/><path d="M138 82A30 30 0 0 1 138 116L150 118V80Z" fill="#5B3428"/><path d="M182 82A14 14 0 0 0 182 116L172 118V80Z" fill="#5B3428"/><path d="M86 193L98 154H222L234 193Z" fill="#C9485E"/><path d="M88 192L99.5 156H220.5L232 192" fill="none" stroke="#fff" stroke-width="1.4" opacity=".4"/>'+''.join('<circle cx="%g" cy="177" r="5.4" fill="#5A1826"/>'%x for x in (118,142,178,202))))
P['reel']=lay(48,48,'<circle cx="24" cy="24" r="19" fill="#FFF8F2" stroke="#C9A8A2" stroke-width="1.6"/><circle cx="24" cy="24" r="12.6" fill="#3A1A22"/>'+''.join('<path d="M22 9.5h4v6h-4z" fill="#FFF8F2" transform="rotate(%d 24 24)"/>'%(k*60) for k in range(6)))
# ---- "well done" stamp from a school notebook: a hanamaru in red ink ----
def hana():
    p='M64 64 '+' '.join('L%.1f %.1f'%(64+(3+t*.62)*math.cos(t*.22),64+(3+t*.62)*math.sin(t*.22)) for t in range(0,58))
    fl='';n=9
    for k in range(n):a=2*math.pi*k/n;b=2*math.pi*(k+1)/n;m=(a+b)/2;fl+='M%.1f %.1f Q%.1f %.1f %.1f %.1f '%(64+42*math.cos(a),64+42*math.sin(a),64+70*math.cos(m),64+70*math.sin(m),64+42*math.cos(b),64+42*math.sin(b))
    b=lay(128,128,'<path d="%s" fill="none" stroke="#E0364F" stroke-width="6" stroke-linecap="round" stroke-linejoin="round"/><path d="%s" fill="none" stroke="#E0364F" stroke-width="6" stroke-linejoin="round" stroke-linecap="round"/>'%(p,fl));q=np.clip(.86+.16*np.tile(noise(64,1.6),(2,2)),.35,1)[...,None];return b*q
P['hana']=hana()
P['glow']=lay(64,64,'<defs><radialGradient id="g"><stop offset="0" stop-color="#fff"/><stop offset=".5" stop-color="#fff" stop-opacity=".35"/><stop offset="1" stop-color="#fff" stop-opacity="0"/></radialGradient></defs><circle cx="32" cy="32" r="31" fill="url(#g)"/>')
P['white']=np.ones((8,8,4),np.float32)
# ---- icons: grid 24, white, tinted in the code ----
W='fill="none" stroke="#fff" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round"';F='fill="#fff" stroke="#fff" stroke-width="1.6" stroke-linejoin="round"'
p=lambda d,a=W:'<path d="%s" %s/>'%(d,a);ci=lambda x,y,r,a=W:'<circle cx="%g" cy="%g" r="%g" %s/>'%(x,y,r,a)
num=lambda t:'<text x="12" y="16.4" font-family="Balsamiq Sans" font-weight="bold" font-size="8.6" text-anchor="middle" fill="#fff">%s</text>'%t
def cut(shape,hole):return '<mask id="m"><rect width="24" height="24" fill="#fff"/>%s</mask><g mask="url(#m)">%s</g>'%(hole,shape)
K=lambda d,w=2.4:'<path d="%s" fill="none" stroke="#000" stroke-width="%g" stroke-linecap="round" stroke-linejoin="round"/>'%(d,w)
HEART='M12 20.2C5 15.4 3 12 3 8.8C3 5.8 5.2 4 7.6 4C9.6 4 11.2 5.2 12 7C12.8 5.2 14.4 4 16.4 4C18.8 4 21 5.8 21 8.8C21 12 19 15.4 12 20.2Z'
star=lambda R_,r_,cx=12,cy=12.4,n=5,o=-math.pi/2:'M'+'L'.join('%.2f %.2f'%(cx+(r_ if k%2 else R_)*math.cos(o+k*math.pi/n),cy+(r_ if k%2 else R_)*math.sin(o+k*math.pi/n)) for k in range(2*n))+'Z'
I={
'play':p('M8 5.2V18.8L19 12Z','fill="#fff" stroke="#fff" stroke-width="2.6" stroke-linejoin="round"'),
'pause':p('M8.2 6V18M15.8 6V18','fill="none" stroke="#fff" stroke-width="4.4" stroke-linecap="round"'),
'prev':p('M18.5 6V18L9.5 12Z','fill="#fff" stroke="#fff" stroke-width="2.4" stroke-linejoin="round"')+p('M6 6V18'),
'next':p('M5.5 6V18L14.5 12Z','fill="#fff" stroke="#fff" stroke-width="2.4" stroke-linejoin="round"')+p('M18 6V18'),
'back10':p('M6.2 6.6A8.6 8.6 0 1 1 3.4 13')+p('M6.6 2.6L5.8 7L10.2 7.8')+num('10'),
'fwd10':p('M17.8 6.6A8.6 8.6 0 1 0 20.6 13')+p('M17.4 2.6L18.2 7L13.8 7.8')+num('10'),
'shuffle':p('M3.5 7H6.5C11.5 7 12 17 17 17H20')+p('M3.5 17H6.5C8 17 9 16.2 9.8 15M13.4 9C14.4 7.8 15.6 7 17 7H20')+p('M17.6 4.2L20.6 7L17.6 9.8M17.6 14.2L20.6 17L17.6 19.8'),
'repeat':p('M4 11V10A4 4 0 0 1 8 6H18.5')+p('M20 13V14A4 4 0 0 1 16 18H5.5')+p('M16 3L19.2 6L16 9M8 15L4.8 18L8 21'),
'heart':p(HEART,F),'heart_o':p(HEART),
'list':p('M9 6.5H20M9 12H20M9 17.5H20')+''.join(ci(4.6,y,1.4,'fill="#fff"') for y in (6.5,12,17.5)),
'folder':p('M3.4 18V6.6A1.6 1.6 0 0 1 5 5H9L11.4 7.6H19A1.6 1.6 0 0 1 20.6 9.2V18A1.6 1.6 0 0 1 19 19.6H5A1.6 1.6 0 0 1 3.4 18Z',F)[:-2]+'/>',
'grid':''.join(rr(x,y,6.8,6.8,1.8,'fill="#fff"') for x in (4,13.2) for y in (4,13.2)),
'sort':p('M4 6.5H13M4 12H10.5M4 17.5H8')+p('M17 5.5V18.5M13.6 15.2L17 18.6L20.4 15.2'),
'speed':p('M4.6 17.4A8.8 8.8 0 1 1 19.4 17.4')+p('M12 13.4L16 8.6')+ci(12,13.6,1.6,'fill="#fff"'),
'sub':cut(rr(3,5,18,14,3.4,'fill="#fff"'),K('M6.8 11.4H10.4M13.4 11.4H17.2M6.8 15.2H13.6M16.6 15.2H17.2',2.1)),
'timer':ci(12,13.4,7.4)+p('M12 9.6V13.6L14.6 15M9.6 2.9H14.4'),
'trash':cut(p('M6 8.4H18L17 19.4A1.6 1.6 0 0 1 15.4 20.8H8.6A1.6 1.6 0 0 1 7 19.4Z',F),K('M10 11.6V17.2M14 11.6V17.2',1.9))+p('M4.4 6H19.6M9.4 5.4C9.4 2.6 14.6 2.6 14.6 5.4'),
'copy':p('M15.6 4.2H6A1.8 1.8 0 0 0 4.2 6V15.6')+rr(8.4,8.4,12,12,2.4,'fill="#fff"'),
'info':cut(ci(12,12,9.4,'fill="#fff"'),K('M12 11.4V16.6',2.8)+'<circle cx="12" cy="7.4" r="1.7" fill="#000"/>'),
'close':p('M6.4 6.4L17.6 17.6M17.6 6.4L6.4 17.6',W.replace('2.6','3.4')),'plus':p('M12 5V19M5 12H19',W.replace('2.6','3.4')),'minus':p('M5 12H19',W.replace('2.6','3.4')),
'star':p(star(9.4,4.4),F),'star_o':p(star(9,4.3)),
'home':cut(p('M3.4 11.8L12 4L20.6 11.8',W)+p('M5.8 11.6L12 6L18.2 11.6V19.6H5.8Z',F),'<path d="M10 20.6V15.4A2 2 0 0 1 14 15.4V20.6Z" fill="#000"/>'),
'web':ci(12,12,8.6,W.replace('2.6','2.1'))+p('M3.6 12H20.4M12 3.6C7 8 7 16 12 20.4C17 16 17 8 12 3.6Z',W.replace('2.6','2.1')),
'check':p('M4.8 12.8L9.8 17.8L19.4 6.8',W.replace('2.6','3.6')),'lock':cut(rr(4.8,10.4,14.4,10,2.6,'fill="#fff"'),'<circle cx="12" cy="14.4" r="1.7" fill="#000"/>'+K('M12 14.6V17.2',1.8))+p('M7.8 10.4V8A4.2 4.2 0 0 1 16.2 8V10.4'),
'edit':p('M4.6 19.4L5.6 15L15.8 4.8A1.7 1.7 0 0 1 18.2 4.8L19.2 5.8A1.7 1.7 0 0 1 19.2 8.2L9 18.4Z',F),
'note':p('M9.2 17.4V5.4L19 3.6V15.2')+'<ellipse cx="6.8" cy="17.6" rx="3.4" ry="2.7" fill="#fff" transform="rotate(-18 6.8 17.6)"/><ellipse cx="16.6" cy="15.6" rx="3.4" ry="2.7" fill="#fff" transform="rotate(-18 16.6 15.6)"/>',
'up':p('M5.6 15.2L12 8.8L18.4 15.2',W.replace('2.6','3.4')),'down':p('M5.6 8.8L12 15.2L18.4 8.8',W.replace('2.6','3.4')),'left':p('M15.2 5.6L8.8 12L15.2 18.4',W.replace('2.6','3.4')),'right':p('M8.8 5.6L15.2 12L8.8 18.4',W.replace('2.6','3.4')),
'dpad':p('M9 4.6A1.4 1.4 0 0 1 10.4 3.2H13.6A1.4 1.4 0 0 1 15 4.6V9H19.4A1.4 1.4 0 0 1 20.8 10.4V13.6A1.4 1.4 0 0 1 19.4 15H15V19.4A1.4 1.4 0 0 1 13.6 20.8H10.4A1.4 1.4 0 0 1 9 19.4V15H4.6A1.4 1.4 0 0 1 3.2 13.6V10.4A1.4 1.4 0 0 1 4.6 9H9Z','fill="#fff"'),
'wifi':p('M3.4 10C8.4 5 15.6 5 20.6 10M6.8 13.8C9.8 10.8 14.2 10.8 17.2 13.8')+ci(12,17.8,2,'fill="#fff"'),
'wifi_off':p('M3.4 10C5.2 8.2 7.4 7 9.6 6.6M15 6.8C17 7.4 19 8.4 20.6 10M6.8 13.8C8 12.6 9.4 11.8 11 11.6')+ci(12,17.8,2,'fill="#fff"')+p('M5 3.6L19 20.4'),
'power':p('M12 3.6V11.6')+p('M7 6.4A8 8 0 1 0 17 6.4'),'moon':p('M19.4 14.6A8.4 8.4 0 1 1 9.4 4.6A7 7 0 0 0 19.4 14.6Z',F),
'sun':ci(12,12,4.4,'fill="#fff"')+''.join('<path d="M12 2.8V4.8" %s transform="rotate(%d 12 12)"/>'%(W,k*45) for k in range(8)),
'gamepad':cut(p('M7.6 6.4H16.4C20 6.4 22 17.8 19.4 18.6C17.4 19.2 16.2 15.6 14.6 15.6H9.4C7.8 15.6 6.6 19.2 4.6 18.6C2 17.8 4 6.4 7.6 6.4Z',F),K('M8.4 9.2V12.8M6.6 11H10.2',1.7)+'<circle cx="15" cy="12.2" r="1.2" fill="#000"/><circle cx="17.2" cy="9.8" r="1.2" fill="#000"/>'),
'camera':cut(p('M4.4 7.6H7.6L9.2 5H14.8L16.4 7.6H19.6A1.4 1.4 0 0 1 21 9V17.6A1.4 1.4 0 0 1 19.6 19H4.4A1.4 1.4 0 0 1 3 17.6V9A1.4 1.4 0 0 1 4.4 7.6Z',F),'<circle cx="12" cy="13" r="3.5" fill="none" stroke="#000" stroke-width="2"/>'),
'volume':p('M4 9.6V14.4H7.4L12 18.4V5.6L7.4 9.6Z',F)+p('M15.4 9.2C16.8 10.8 16.8 13.2 15.4 14.8M18.4 6.4C21.4 9.6 21.4 14.4 18.4 17.6'),
'chat':cut(p('M12 4C17.4 4 21 7 21 11.2S17.4 18.4 12 18.4C11 18.4 10 18.3 9.2 18L4.8 20.4L5.8 16.4C4 15 3 13.2 3 11.2C3 7 6.6 4 12 4Z',F),''.join('<circle cx="%g" cy="11.3" r="1.3" fill="#000"/>'%x for x in (8,12,16))),
'bag':cut(p('M5 8.6H19L20 19A1.6 1.6 0 0 1 18.4 20.6H5.6A1.6 1.6 0 0 1 4 19Z',F),K('M9 11.6A3 3 0 0 0 15 11.6',1.8))+p('M8.6 8V7A3.4 3.4 0 0 1 15.4 7V8'),
}
for k,v in I.items():
    b=lay(60,60,'<g transform="translate(4 4) scale(2.1667)">%s</g>'%v);b[...,:3]=b[...,3:];P['i_'+k]=b
# ================= stickers =================
ST={}
def die(b,S,bd=5,cut_=None):   # white border, thin shadow, margin 5
    a=b[...,3];k=cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(2*bd*3+1,)*2);H,W_=a.shape
    A=cv2.resize(a,(W_*3,H*3),interpolation=cv2.INTER_CUBIC);A=np.clip(A,0,1);A=(A>.35).astype(np.float32);D=cv2.dilate(A,k);kk=cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(19,19));D=cv2.morphologyEx(D,cv2.MORPH_CLOSE,kk)
    n,l,s,_=cv2.connectedComponentsWithStats((D<.5).astype(np.uint8),connectivity=4)   # fill small holes with paper
    for i in range(1,n):
        if s[i,4]<2600:D[l==i]=1
    D=cv2.resize(cv2.GaussianBlur(D,(0,0),1.2),(W_,H),interpolation=cv2.INTER_AREA)
    sh=cv2.GaussianBlur(np.roll(D,2,0),(0,0),2.2)*.42;o=np.zeros_like(b);o[...,3]=sh;o[...,:3]=np.array([.18,.04,.08])*sh[...,None]
    w=np.dstack([D*.995,D*.985,D*.975,D]);e=cv2.erode(D,np.ones((3,3)));w[...,:3]*=(.86+.14*e)[...,None];return comp(o,w,b)
def fitin(im,S,sq=False):   # trim the empty space and fit into S
    a=im[...,3];y,x=np.where(a>.03);im=im[y.min():y.max()+1,x.min():x.max()+1];h,w=im.shape[:2];k=(S-22)/max(h,w);b=cv2.resize(im,(max(1,round(w*k)),max(1,round(h*k))),interpolation=cv2.INTER_AREA);return cv2.copyMakeBorder(b,11,11,11,11,cv2.BORDER_CONSTANT,value=(0,0,0,0))
OWN=set()
def own(name,body,S=112,vb=64):OWN.add(name);ST[name]=die(fitin(pm(svg(vb,vb,body,16),vb*16,vb*16),S),S)
def pam(f):
    b=open(f,'rb').read();k=b.index(b'ENDHDR\n')+7;a=np.frombuffer(b[k:],np.uint8).reshape(1024,1024,4).astype(np.float32)/255;a=a.copy();a[...,3]=(a[...,3]>.5);a[...,:3]*=a[...,3:];return a
D_=sys.argv[1] if len(sys.argv)>1 else ''
for n,o in [('yui','yui'),('mio','mio'),('ritsu','ritsu'),('mugi','tsumugi'),('azusa','azusa'),('sawako','sawako'),('nodoka','nodoka'),('ui','ui')]:
    f=D_+'/g_'+o+'.pam'
    if not os.path.exists(f):continue
    a=pam(f);H=780;yy,xx=np.mgrid[0:1024,0:1024];cx=512;cy=430   # rounded lower edge, like a die-cut sticker
    m=((xx-cx)/470.)**2+((yy-cy)/395.)**2;a[m>1]=0;ST[n]=die(fitin(a,196),196)
for n,o,S in [('cake','cake_strawberry',116),('tart','cake_tart',108),('choco','cake_chocolate',108),('taiyaki','taiyaki',112),('cookies','cookies',104),('mug','cat_mug',116),('tea','teaset',120),('milk','strawberry_milk',112),('ice','ice_pop',104),('guitar','guitar_yui',150),('mustang','guitar_azusa',150),('bass','bass_mio',150),('drums','drums_ritsu',138),('keyboard','keyboard_tsumugi',138),('mic','microphone',116),('amp','amp',116),('radio','radio',128),('castanets','castanets',96),('tuner','tuner',104),('catears','cat_ears',112),('monster','plush_monster',120),('snowman','snowman',112),('rabbit','bronze_rabbit',112),('key','key',104),('lyrics','lyrics_card',108),('purse','purse',100)]:
    f=D_+'/p_'+o+'.pam'
    if os.path.exists(f):ST[n]=die(fitin(pam(f),S),S)
t=np.asarray(Image.open(R+'/romfs/turtlef.png').convert('RGBA')).astype(np.float32)/255;t=t.copy();t[...,:3]*=t[...,3:];ST['turtle']=die(fitin(t,136),136)
G=lambda a,b:'<defs>'+grad('g',a,b)+'</defs>'
own('note',G('#FF9AA6','#E0445C')+'<path d="M24 47V14L50 8V41" fill="none" stroke="url(#g)" stroke-width="6" stroke-linejoin="round"/><path d="M24 23L50 17V9L24 15Z" fill="#E0445C"/><ellipse cx="17" cy="48" rx="10" ry="7.6" fill="url(#g)" transform="rotate(-18 17 48)"/><ellipse cx="43" cy="42" rx="10" ry="7.6" fill="url(#g)" transform="rotate(-18 43 42)"/><path d="M11 45C13 42 17 41 20 42M37 39C39 36 43 35 46 36" stroke="#fff" stroke-width="2.2" stroke-linecap="round" fill="none" opacity=".8"/>',104)
own('note_blue',G('#8CC8FF','#2F7FD6')+'<path d="M30 49V8C32 18 46 18 45 32" fill="none" stroke="url(#g)" stroke-width="6" stroke-linejoin="round" stroke-linecap="round"/><ellipse cx="22" cy="50" rx="11" ry="8" fill="url(#g)" transform="rotate(-18 22 50)"/><path d="M15 47C17 43.6 21 43 24 43.6" stroke="#fff" stroke-width="2.2" stroke-linecap="round" fill="none" opacity=".8"/>',100)
own('pick','<defs>'+grad('g','#FF9AA6','#D93A55')+'</defs><path d="%s" fill="url(#g)"/><path d="M14 18C22 12 42 12 50 17" stroke="#fff" stroke-width="3.4" stroke-linecap="round" fill="none" opacity=".8"/><path d="%s" fill="#FFF6EE" transform="translate(18 14) scale(1.15)"/>'%(PK,HEART),100)
own('heart',G('#FF8FA0','#E5304E')+'<g transform="translate(-4 -4) scale(3)"><path d="%s" fill="url(#g)"/><path d="M6 8.6C6 7 7 6.2 8 6" stroke="#fff" stroke-width="1.6" stroke-linecap="round" fill="none"/></g>'%HEART,104,68)
own('star',G('#FFE680','#F7A92B')+'<path d="%s" fill="url(#g)" stroke="url(#g)" stroke-width="5" stroke-linejoin="round"/><path d="M22 27L29 25" stroke="#fff" stroke-width="3" stroke-linecap="round"/><g fill="#7A3B12"><circle cx="26" cy="36" r="2.4"/><circle cx="38" cy="36" r="2.4"/></g><path d="M28.6 41C30.4 43.4 33.6 43.4 35.4 41" stroke="#7A3B12" stroke-width="2" fill="none" stroke-linecap="round"/>'%star(26,13,32,34),108)
own('star_pink',G('#FFB3BD','#F0607A')+'<path d="%s" fill="url(#g)" stroke="url(#g)" stroke-width="5" stroke-linejoin="round"/><path d="M22 27L29 25" stroke="#fff" stroke-width="3" stroke-linecap="round"/>'%star(26,13,32,34),88)
own('medal',G('#FFE680','#EFA022')+'<path d="M14 4H27L34 24H22Z" fill="#E0445C"/><path d="M50 4H37L30 24H42Z" fill="#F4808D"/><circle cx="32" cy="42" r="18" fill="url(#g)"/><circle cx="32" cy="42" r="13.4" fill="none" stroke="#FFF6D0" stroke-width="2"/><path d="%s" fill="#FFF9E0"/>'%star(9,4.4,32,42.6),112)
own('crown',G('#FFE680','#F0A020')+'<path d="M8 20L20 32L32 12L44 32L56 20L51 50H13Z" fill="url(#g)" stroke="#D98A12" stroke-width="2" stroke-linejoin="round"/><path d="M14 43H50" stroke="#FFF6D0" stroke-width="3"/><circle cx="8" cy="19" r="4" fill="#E5304E"/><circle cx="32" cy="11" r="4.4" fill="#E5304E"/><circle cx="56" cy="19" r="4" fill="#E5304E"/><circle cx="32" cy="38" r="3.4" fill="#5CB8E8"/>',104)
own('clef','<g transform="translate(18 1) scale(1.02)"><path d="M16 60C10 62 6 57 9 53C12 50 17 53 15 57M16 60C22 58 20 50 19 44L13 14C12 6 17 1 20 2C25 6 22 17 14 25C6 33 2 38 5 46C9 54 25 53 27 43C28 34 16 30 12 38C10 43 14 47 18 46" fill="none" stroke="#5C1F2B" stroke-width="4.4" stroke-linecap="round" stroke-linejoin="round"/></g>',116)
own('ribbon',G('#FF9AA6','#D93A55')+'<path d="M29 32L18 58L27 53L33 60L34 34ZM35 32L46 58L37 53L31 60L30 34Z" fill="#C9304A"/><path d="M32 28C20 10 4 12 6 28C8 44 22 42 32 30Z" fill="url(#g)"/><path d="M32 28C44 10 60 12 58 28C56 44 42 42 32 30Z" fill="url(#g)"/><path d="M12 24C16 22 22 24 28 28M52 24C48 22 42 24 36 28" stroke="#A8203A" stroke-width="2" fill="none" stroke-linecap="round"/><rect x="26" y="22" width="12" height="15" rx="5" fill="#EE5E74"/>',108)
own('cassette',G('#7FD0C0','#3FA08E')+rr(4,12,56,40,5,'fill="url(#g)"')+rr(9,16,46,22,3,'fill="#FFF8EC"')+'<path d="M12 21H52" stroke="#E0445C" stroke-width="2.4"/>'+rr(16,25,32,11,5.5,'fill="#3A2530"')+'<circle cx="22" cy="30.5" r="3.8" fill="#FFF8EC"/><circle cx="42" cy="30.5" r="3.8" fill="#FFF8EC"/><path d="M18 52L21 43H43L46 52Z" fill="#2F7F70"/>',116)
own('strawberry',G('#FF7F86','#DB2140')+'<path d="M32 60C14 52 6 34 12 24C18 16 28 18 32 21C36 18 46 16 52 24C58 34 50 52 32 60Z" fill="url(#g)"/><path d="M32 22C24 26 16 22 14 16C22 16 25 12 32 14C39 12 42 16 50 16C48 22 40 26 32 22Z" fill="#6BBF4B"/><path d="M32 15V6" stroke="#4E9A35" stroke-width="4" stroke-linecap="round"/><g fill="#FFE9A8"><ellipse cx="22" cy="33" rx="1.7" ry="2.5"/><ellipse cx="32" cy="31" rx="1.7" ry="2.5"/><ellipse cx="42" cy="33" rx="1.7" ry="2.5"/><ellipse cx="27" cy="42" rx="1.7" ry="2.5"/><ellipse cx="37" cy="42" rx="1.7" ry="2.5"/><ellipse cx="32" cy="51" rx="1.7" ry="2.5"/></g>',104)
own('phones',G('#FF9AA6','#D93A55')+'<path d="M12 40V32A20 20 0 0 1 52 32V40" fill="none" stroke="#5C3540" stroke-width="6" stroke-linecap="round"/>'+rr(6,34,14,22,6,'fill="url(#g)"')+rr(44,34,14,22,6,'fill="url(#g)"')+rr(16,35,6,20,3,'fill="#5C3540"')+rr(42,35,6,20,3,'fill="#5C3540"'),108)
own('camera',G('#FFF3EC','#E9C9C2')+rr(5,18,54,36,7,'fill="url(#g)" stroke="#C98F8C" stroke-width="1.6"')+rr(5,30,54,12,0,'fill="#F4808D"')+rr(12,12,15,8,3,'fill="#C98F8C"')+'<circle cx="33" cy="36" r="14" fill="#fff" stroke="#C98F8C" stroke-width="1.6"/><circle cx="33" cy="36" r="9.6" fill="#3A4A66"/><circle cx="30" cy="33" r="3" fill="#BFE0FF"/><circle cx="51" cy="24" r="2.6" fill="#F7C84B"/>',112)
own('flower',''.join('<ellipse cx="32" cy="15" rx="9.5" ry="12.5" fill="#FFB9C6" stroke="#F48BA0" stroke-width="1.4" transform="rotate(%d 32 32)"/>'%(k*72) for k in range(5))+'<circle cx="32" cy="32" r="7.6" fill="#FFD75E" stroke="#F0A93A" stroke-width="1.4"/>',100)
own('sparkle',G('#FFF3B0','#FFC43B')+'<path d="M26 6C28 22 32 27 48 30C32 33 28 38 26 54C24 38 20 33 4 30C20 27 24 22 26 6Z" fill="url(#g)"/><path d="M49 36C50 44 52 46 60 48C52 50 50 52 49 60C48 52 46 50 38 48C46 46 48 44 49 36Z" fill="url(#g)"/>',96)
own('new',G('#FF8495','#E0304E')+'<path d="%s" fill="url(#g)" stroke="url(#g)" stroke-width="3" stroke-linejoin="round"/><path d="M32 18l4.2 8.6 9.5 1.3-6.9 6.7 1.7 9.4-8.5-4.5-8.5 4.5 1.7-9.4-6.9-6.7 9.5-1.3z" fill="#fff" stroke="#fff" stroke-width="2" stroke-linejoin="round"/>'%star(29,24,32,32,14),104)
own('gift',G('#FFB3BD','#EE6A80')+rr(8,26,48,32,4,'fill="url(#g)"')+rr(5,18,54,13,4,'fill="#F4808D"')+rr(27,18,10,40,0,'fill="#FFE08A"')+'<path d="M32 18C22 2 10 10 20 18ZM32 18C42 2 54 10 44 18Z" fill="#FFD35C" stroke="#E0A52E" stroke-width="1.6" stroke-linejoin="round"/>',108)
# ================= packing =================
def pack(items,W,H,pad,out):
    o=np.zeros((H,W,4),np.uint8);x=y=pad;hh=0;R_={}
    for n,b in sorted(items.items(),key=lambda q:(-q[1].shape[0],q[0])):
        h,w=b.shape[:2]
        if x+w+pad>W:x=pad;y+=hh+pad;hh=0
        if y+h+pad>H:raise SystemExit('the atlas is full: '+n+' in '+out)
        a=done(b);o[y:y+h,x:x+w]=a
        if n=='check' or n=='white':   # tiles up to the very edge: the margins repeat the edge
            o[y-pad:y+h+pad,x-pad:x+w+pad]=np.pad(a,((pad,pad),(pad,pad),(0,0)),mode='wrap')
        R_[n]=(x,y,w,h);x+=w+pad;hh=max(hh,h)
    # color under transparent pixels: the nearest one, so that there is no dark rim
    A=o[...,3]>0;f=o[...,:3].astype(np.float32);m=A.astype(np.float32);
    for s in (1,2,4,8):
        B=cv2.GaussianBlur(f*m[...,None],(0,0),s);M=cv2.GaussianBlur(m,(0,0),s);k=(m==0)&(M>1e-3);f[k]=(B/np.maximum(M,1e-6)[...,None])[k];m[k]=1
    o[...,:3]=np.where(A[...,None],o[...,:3],np.clip(f,0,255).astype(np.uint8));Image.fromarray(o).save(R+'/romfs/ui/'+out,optimize=True);
    if out=='st.png':   # the same layout without the stickers from the game: for the ISO tool
        for n,(x,y,w,h) in R_.items():
            if n not in OWN:o[y-1:y+h+1,x-1:x+w+1]=0
        Image.fromarray(o).save(R+'/friends-need/st_own.png',optimize=True)
    print(out,len(items),'used up to',y+hh,'of',H);return R_
os.makedirs(R+'/romfs/ui',exist_ok=True)
a=pack(P,1024,1024,4,'ui.png');b=pack(ST,1024,1024,3,'st.png')
with open(R+'/src/ui_atlas.inc','w') as f:
    f.write('// Built by tools/uiart/art.py, do not edit by hand: name, x, y, width, height\nstruct UR{const char*n;short x,y,w,h;};\n')
    f.write('enum{'+','.join('U_'+n for n in a)+',U_N};static const UR UA[]={'+','.join('{"%s",%d,%d,%d,%d}'%((n,)+r) for n,r in a.items())+'};\n')
    f.write('static const UR SA[]={'+','.join('{"%s",%d,%d,%d,%d}'%((n,)+r) for n,r in b.items())+'};\n')
