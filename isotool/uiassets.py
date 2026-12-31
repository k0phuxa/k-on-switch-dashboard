"""2D assets: std.cpk sprites -> out/ui/<archive>/*.png, single pieces -> out/ui/pick/*.png, contact sheets, out/ui/pick.json"""
import os,re,json,shutil
import numpy as np
from PIL import Image,ImageDraw
from nnpsp import fmdx,uvr
# archives in the order in which a picture that is in several of them gets its folder
BUNDLES='menu static option save_load teatime teatime_tushin teatime_album teatime_utaou teatime_kisekae teatime_item teatime_ensou teatime_tokei tokei_yu tokei_mi tokei_ri tokei_mu tokei_az tokei_ui tokei_no tokei_sa result gallery adv sawako play_m00 mrg_pv_pack mrg_pv_mode_select mrg_pv_preview mrg_pv_stand'.split()
MERGE=[(r'tokei_..$','tokei'),(r'mrg_pv_special.*','mrg_pv_special'),(r'mrg_pv_sp_cam.*','mrg_pv_sp_cam')]
# left out: credits, tutorial pages, screenshots, song title art, anime stills (not UI; a few show swimwear), portrait busts
SKIP=r'staffroll|tutorial|eve_cap|cp_title_music|cp_eff_chara|kon_anim|sel_item_(yui|mio|ritsu|tsumugi|azusa)|save_icon|linetes|heart[A]|sel_album_bg|event_image'
KEEP=r'event_image_(01|12|13)(_|$)'
BLANK={'sel_tea_item_icon_acc_1':[(252,382,86,76)]}      # the swimwear tile
# name: atlas, a point inside the piece (or x,y,w,h)
P={}
def p(a,**k): P.update({n:(a,v) for n,v in k.items()})
p('sel_tea',disc_red=(36,104),disc_blue=(116,104),disc_mint=(196,104),disc_pink=(276,104),disc_yellow=(356,104),disc_grey=(436,104),disc_lime=(168,296),disc_orange=(248,296),disc_purple=(328,296),disc_cyan=(408,296),disc_half_stars=(60,260))
p('sel_album',pill_green=(200,176),pill_pink=(345,176),bar_pink=(90,406),bar_green=(280,406),frame_dashed_96=(8,144,93,93),frame_dashed_50=(5,245,51,51),panel_dark=(50,345),
  card_catears=(12,120),card_microphone=(95,120),card_notebook=(180,120),card_stove=(264,120),card_film=(348,120),
  sticker_item=(138,268),sticker_etc=(203,283),sticker_utaou=(266,283),sticker_sound=(330,283),sticker_costume=(395,283),sticker_item_green=(138,330),sticker_etc_green=(203,328),sticker_utaou_green=(266,328),sticker_sound_green=(330,328),sticker_costume_green=(395,328),sticker_item_pink=(138,375),sticker_etc_pink=(203,374),sticker_utaou_pink=(266,374),sticker_sound_pink=(330,374),sticker_costume_pink=(395,374),
  round_question_green=(450,272),round_question_pink=(450,320),badge_warning=(477,56),tab_L=(400,172),tab_R=(434,172),name_yui=(113,215),name_mio=(152,215),name_ritsu=(197,215),name_azusa=(262,215),name_tsumugi=(338,215))
p('sel_utaou',head_named_yui=(196,105),head_named_mio=(243,105),head_named_ritsu=(290,105),head_named_azusa=(196,152),head_named_tsumugi=(243,152),badge_all_kon=(292,152),icon_lock=(443,160),icon_check=(468,186),window_red_84=(40,260),
  mini_clef=(334,293,19,24),mini_building=(370,304),mini_shirt=(398,304),mini_forbidden=(426,304),mini_sparkle=(444,293,22,24),mini_sp=(482,304),sparkle_red=(16,132),sparkle_cyan=(44,132),sparkle_green=(16,156),sparkle_pink=(44,156),sparkle_purple=(16,181))
p('sel_isyou_edit',head_yui=(22,267),head_mio=(62,267),head_ritsu=(102,267),head_tsumugi=(22,307),head_azusa=(62,307),bubble_dark=(290,330),window_red_a=(40,400),window_red_b=(137,400),window_red_c=(227,430),window_red_d=(420,400))
p('sel_tushin',panel_yellow=(30,100),pill_orange_light=(260,64),pill_orange=(330,64),bubble_white_left=(200,30),bubble_white_up=(460,262),star_white=(130,300,136,140),star_outline=(227,180))
for r,g in enumerate(('yui','mio','ritsu','tsumugi','azusa')): p('sel_tushin',**{f'face_{g}_{e}':(288+40*c,328+40*r) for c,e in enumerate(('cheer','happy','normal','serious','panic'))})
p('cp_onpu',note_red=(22,40),note_blue=(62,40),note_green=(102,40),note_pink=(142,40),note_yellow=(182,40),clef=(212,200),ring_white=(191,269),stars_five=(166,243,16,74))
p('cp_result_music',heart_dots=(120,320),star_best=(163,86,70,70),sparkle_white=(188,59),panel_lime=(250,30),panel_sky=(300,20))
p('sel_music',panel_lined_pink=(300,40),panel_lined_blue=(264,129,205,117),panel_star_pink=(75,4,82,67),panel_star_blue=(85,170),crown=(251,112),arrow_down=(488,132),arrow_up=(488,196),icon_forbidden=(158,3,36,36))
p('tea_time_fukidashi',bubble_round=(3,3,108,71),bubble_tail_round=(4,74,36,24),bubble_tail_pointed=(43,74,41,27),bubble_dot=(13,98,17,17),bubble_shout=(150,40),bubble_next=(94,82))
p('sel_common',star_orange=(20,176),panel_orange=(50,130),icon_lock_yellow=(88,159,12,13),badge_new=(39,158,48,15))
p('sel_tea_item',tile_question=(340,150),arrow_green=(228,107),cross_red=(222,81),frame_black=(215,160),bar_outline=(39,183,166,27),bar_white=(100,224),pill_white=(140,18),pill_black=(200,18),star_white_tilted=(90,130),tab_L_yellow=(262,109),tab_R_yellow=(284,109))
p('sel_common_system_window',window_red=(3,3,122,122),text_check=(127,64,109,28))
p('sel_option',panel_orange_tall=(30,160),pill_pink_small=(84,129),pill_green_small=(84,153),bar_outline_thin=(67,193,142,19),chevron_left=(76,104),chevron_right=(102,104))
p('sel_save',button_glossy_pink=(56,43,69,23),button_glossy_green=(56,67,69,23),button_grey=(56,91,69,23))
for i,g in enumerate('yui mio ritsu tsumugi azusa sawako ui nodoka'.split()): p('sel_tea_item_chara_icon',**{'tile_'+g:(4+84*(i%3),4+76*(i//3),80,72)})
for i,g in enumerate('chocolate_cake ice_pop taiyaki shortcake cookies tart rice_cracker strawberry_milk'.split()): p('sel_tea_item_icon_food',**{'tile_'+g:(4+84*(i%3),4+76*(i//3),80,72)})
for i,g in {0:'teaset',1:'microphone',2:'guitar_yui',3:'guitar_azusa',4:'bass_mio',6:'drums_ritsu',7:'keyboard_tsumugi',10:'sheets',13:'textbook',14:'cat_mug',15:'tuner',18:'cat_ears',22:'purse',23:'key',24:'memo'}.items(): p('sel_tea_item_icon_acc_1',**{'tile_'+g:(4+84*(i%6),4+76*(i//6),80,72)})
for i,g in {0:'radio',1:'cupboard',2:'bench',3:'amp',15:'bookshelf',16:'snowman',20:'xmas_tree',22:'turtle'}.items(): p('sel_tea_item_icon_interior',**{'tile_'+g:(4+84*(i%6),4+76*(i//6),80,72)})
GIRLS=dict(yui='yu',mio='mi',ritsu='ri',tsumugi='mu',azusa='az',sawako='sa',ui='ui',nodoka='no')
for g,k in GIRLS.items(): p('sel_timer_widow_'+k,**{'clockpanel_'+g:(9,11,240,176)})
CLOCK=[(4,276,58,86),(74,276,36,86),(133,276,56,86),(196,276,58,86),(258,276,60,86),(324,276,57,86),(388,276,58,86),(451,276,60,86),(3,372,60,86),(68,372,58,86),(130,372,30,86)]
# gradients, noise or dashes the automatic measure trips over
FIX=dict(panel_lime=[8,8,8,9],panel_sky=[8,8,8,9],panel_yellow=[8,8,9,9],panel_orange=[7,20,7,6],pill_orange_light=[18,17,18,18],pill_orange=[18,17,18,18],window_red_d=[23,23,23,23],frame_dashed_96=None,frame_dashed_50=None)
SLICE=r'^(clockpanel|pill|bar|panel_(dark|yellow|lime|sky|orange)|window|frame|button|bubble_round)'
def comp(a):
    """connected pieces: label image, boxes"""
    m=a[...,3]>8;d=m.copy();d[1:]|=m[:-1];d[:-1]|=m[1:];e=d.copy();e[:,1:]|=d[:,:-1];e[:,:-1]|=d[:,1:];return m,e
def piece(a,s):
    if len(s)==4: x,y,w,h=s;b=a[y:y+h,x:x+w].copy();ox,oy=x,y
    else:
        m,d=comp(a);H,W=m.shape;q=[(s[1],s[0])]
        if not d[q[0]]: raise SystemExit(f'nothing at {s}')
        t=np.zeros_like(d);t[q[0]]=1
        while q:
            y,x=q.pop()
            for u,v in((y+1,x),(y-1,x),(y,x+1),(y,x-1)):
                if 0<=u<H and 0<=v<W and d[u,v] and not t[u,v]: t[u,v]=1;q.append((u,v))
        b=a.copy();b[~t]=0;ox=oy=0
    yy,xx=np.nonzero(b[...,3]);x0,x1,y0,y1=xx.min(),xx.max()+1,yy.min(),yy.max()+1
    return b[y0:y1,x0:x1],[int(ox+x0),int(oy+y0),int(x1-x0),int(y1-y0)]
def nine(b,tol=10):
    """left, top, right, bottom margins: everything between them repeats the middle column / row"""
    c=b.astype(int)*(b[...,3:]>0);H,W=c.shape[:2];r=[]
    for z in(c.transpose(1,0,2),c):
        n=len(z);k=n//2;i=j=k
        while i>0 and abs(z[i-1]-z[k]).max()<=tol: i-=1
        while j<n-1 and abs(z[j+1]-z[k]).max()<=tol: j+=1
        r.append((i,n-1-j))
    return [r[0][0],r[1][0],r[0][1],r[1][1]]
def sheet(items,path,T=200,cols=8):
    from PIL import ImageFont
    f=ImageFont.load_default();R=(len(items)+cols-1)//cols;im=Image.new('RGB',(cols*T,R*(T//2+44)),(112,128,140));d=ImageDraw.Draw(im)
    for i,(cap,a) in enumerate(items):
        X,Y=i%cols*T,i//cols*(T//2+44);h=T//2+8;t=Image.fromarray(a);s=min((T-8)/t.width,h/t.height,2);t=t.resize((max(1,round(t.width*s)),max(1,round(t.height*s))),Image.LANCZOS if s<1 else Image.NEAREST);im.paste(t,(X+(T-t.width)//2,Y+4),t)
        for k in range(0,min(len(cap),64),32): d.text((X+4,Y+h+8+k//32*11),cap[k:k+32],fill=(255,255,170),font=f)
    im.save(path,quality=90)
def run(cpk,out):
    U=out+'/ui';shutil.rmtree(U,ignore_errors=True);os.makedirs(U+'/pick');B='PSP_GAME/USRDIR/bind/';names=[n[len(B):-4] for n in cpk.f if n.startswith(B)]
    todo=BUNDLES+sorted(n for n in names if re.match(r'mrg_pv_(special|sp_cam_)\d+$',n))+sorted(n for n in names if re.match(r'teatime_nomal_event_',n))
    seen={};G={};A={}
    def add(g,k,d):
        x=os.path.basename(k)[:-4];h=hash(d)
        if h in seen or (re.search(SKIP,x) and not re.search(KEEP,x)): return
        a=uvr(d).copy();n=re.sub(r'_kiridash[i]?','',x);seen[h]=1
        for X,Y,w,q in BLANK.get(n,[]): a[Y:Y+q,X:X+w]=0
        if n in G.get(g,{}): n+='_b'
        G.setdefault(g,{})[n]=a;A.setdefault(n,a)
    for n in todo:
        g=next((r for q,r in MERGE if re.match(q,n)),n)
        for k,d in fmdx(cpk.get(B+n+'.bin')).items():
            if k.endswith('.uvr') and re.match(r'sprite/|font/|tea_time/(cursol|emotion)',k): add(g,k,d)
    for n in sorted(cpk.f):
        if n.startswith('PSP_GAME/USRDIR/font/') and n.endswith('.uvr'): add('font',n,cpk.get(n))
    A.setdefault('sel_timer_widow_ri',A['sel_timer_widow_yu'])      # identical file
    J={};pk=[]
    for n,(at,s) in P.items():
        b,r=piece(A[at],s);J[n]=dict(atlas=at,rect=r)
        if re.search(SLICE,n): J[n]['slice']=FIX.get(n,None) if n in FIX else nine(b)
        Image.fromarray(b).save(f'{U}/pick/{n}.png');pk.append((f'{n} {r[2]}x{r[3]}',b))
    os.makedirs(U+'/clock')
    for g,k in GIRLS.items():
        for i,s in enumerate(CLOCK): Image.fromarray(piece(A['sel_timer_moji_'+k],s)[0]).save(f"{U}/clock/{g}_{'0123456789'[i] if i<10 else 'colon'}.png")
    json.dump(J,open(U+'/pick.json','w'),indent=0);it=[]
    for g,v in G.items():
        os.makedirs(f'{U}/{g}',exist_ok=True)
        for n,a in sorted(v.items()): Image.fromarray(a).save(f'{U}/{g}/{n}.png',optimize=True)
        it.append((g,[(f'{g}/{n} {a.shape[1]}x{a.shape[0]}',a) for n,a in sorted(v.items())]))
        print(g,len(v))
    fl=[x for g,v in it for x in v]
    for k in range(0,len(fl),48): sheet(fl[k:k+48],f'{U}/sheet_{k//48+1:02d}.jpg')
    for k in range(0,len(pk),64): sheet(pk[k:k+64],f'{U}/sheet_pick_{k//64+1}.jpg')
    print(len(fl),'pictures',len(pk),'pieces')
