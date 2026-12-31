#!/usr/bin/env python3
"""ISO of "K-ON! Houkago Live!!" -> chibi.bin, props.bin, textures, icons, sounds, music, 2D assets (see FORMAT.md).
usage: tools/venv/bin/python psp/extract.py [--iso PATH] [--out DIR] [--cache DIR] [models] [props] [icons] [sounds] [music] [ui]
With no step names everything is made. The ISO is only read. --cache keeps the unpacked bundles between runs."""
import sys,os,struct,argparse,json,subprocess,wave,tempfile,shutil
import numpy as np
HERE=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,HERE)
from nnpsp import *
from PIL import Image
A=argparse.ArgumentParser();A.add_argument('--iso',default='~/Downloads/K-ON! Houkago Live!! (Japan).iso');A.add_argument('--out',default=HERE+'/out');A.add_argument('--cache');A.add_argument('steps',nargs='*');A=A.parse_args()
OUT=A.out;os.makedirs(OUT,exist_ok=True);_cpk={}
def cpk(k):
    if k not in _cpk: _cpk[k]=Cpk(Iso(os.path.expanduser(A.iso)),f'/PSP_GAME/USRDIR/{k}.cpk')
    return _cpk[k]
_b={}
def bundle(n):
    if n not in _b:
        p=A.cache and os.path.join(A.cache,n)
        if p and os.path.exists(p): d=open(p,'rb').read()
        else:
            print('unpacking',n,flush=True);d=cpk('std').get('PSP_GAME/USRDIR/bind/'+n)
            if p: os.makedirs(A.cache,exist_ok=True);open(p,'wb').write(d)
        _b[n]=fmdx(d)
    return _b[n]

# ---------------------------------------------------------------- space: game is Y up, facing +Z, about 50 units tall -> Z up, facing -Y, metres
SCALE=0.02
C=np.array([[1.,0,0],[0,0,-1],[0,1,0]])
def quat(m):
    t=np.trace(m)
    if t>0: s=np.sqrt(t+1)*2;q=((m[2,1]-m[1,2])/s,(m[0,2]-m[2,0])/s,(m[1,0]-m[0,1])/s,s/4)
    else:
        i=int(np.argmax(np.diag(m)));j,k=(i+1)%3,(i+2)%3;s=np.sqrt(1+m[i,i]-m[j,j]-m[k,k])*2;q=[0]*4
        q[i]=s/4;q[j]=(m[j,i]+m[i,j])/s;q[k]=(m[k,i]+m[i,k])/s;q[3]=(m[k,j]-m[j,k])/s
    return np.array(q)/np.linalg.norm(q)

GIRLS=['yui','mio','ritsu','tsumugi','azusa','sawako','nodoka','ui']
BONES=['Hips','Chest','RightArm','RightForeArm','RightHand','Head','LeftArm','LeftForeArm','LeftHand','RightUpLeg','RightLeg','RightFoot','LeftUpLeg','LeftLeg','LeftFoot','gakki']
NODE={'Hips':2,'Chest':3,'RightArm':4,'RightForeArm':5,'RightHand':6,'Head':7,'LeftArm':34,'LeftForeArm':35,'LeftHand':36,'RightUpLeg':37,'RightLeg':38,'RightFoot':39,'LeftUpLeg':40,'LeftLeg':41,'LeftFoot':42,'gakki':43}

# ---------------------------------------------------------------- textures
TEX=[]
def texture(name,data):
    """name.png in OUT; returns index in TEX"""
    a=uvr(data);k=(name,a.shape[1],a.shape[0],int(a[...,3].min()<255))
    if k not in TEX: TEX.append(k);Image.fromarray(a).save(f'{OUT}/{name}.png',optimize=True)
    return TEX.index(k)

# ---------------------------------------------------------------- meshes
BLEND,TWOSIDED,ALPHATEST=1,2,4
VT=np.dtype([('p','<f4',3),('n','i1',4),('uv','<f4',2),('c','u1',4),('b','u1',4),('w','u1',4)]);assert VT.itemsize==36
class Model:
    def __init__(s,name,attach=-1): s.name=name;s.attach=attach;s.v=[];s.i=[];s.sub=[]
    def add(s,name,M,tex,flags,group,variant,W=np.eye(4),bone=0,nodebone=None):
        """M: mesh of nnpsp.Obj; W: node -> model space (game units); nodebone: node index -> bone for skinned meshes"""
        t=M['tri']
        if not len(t): return
        n=len(M['p']);v=np.zeros(n,VT);p=M['p']@W[:3,:3].T+W[:3,3];v['p']=p@C.T*SCALE;v['uv']=M['uv'];v['c']=255 if M['c'] is None else M['c']
        if nodebone is not None and M['w'] is not None and M['pal']:
            for k in range(n):
                acc={}
                for j,w in enumerate(M['w'][k]):
                    if w>1e-4 and j<len(M['pal']): b=nodebone[M['pal'][j]];acc[b]=acc.get(b,0)+w
                a=sorted(acc.items(),key=lambda x:-x[1])[:4] or [(0,1.)];tot=sum(w for _,w in a);q=[int(round(w/tot*255)) for _,w in a];q[0]+=255-sum(q)
                for j,(b,_) in enumerate(a): v['b'][k,j]=b;v['w'][k,j]=q[j]
        else: v['b'][:,0]=bone;v['w'][:,0]=255
        base=sum(map(len,s.v));s.v.append(v);first=sum(map(len,s.i));s.i.append((t+base).reshape(-1).astype('<u2'));s.sub.append((name,first,t.size,tex,flags,group,variant))
    def finish(s):
        v=np.concatenate(s.v);i=np.concatenate(s.i).astype(int).reshape(-1,3)
        # smooth normals: the game's meshes have none (drawn unlit)
        p=v['p'].astype(float);fn=np.cross(p[i[:,1]]-p[i[:,0]],p[i[:,2]]-p[i[:,0]]);acc=np.zeros((len(v),3))
        for k in range(3): np.add.at(acc,i[:,k],fn)
        unit=lambda a:a/np.maximum(np.linalg.norm(a,axis=-1,keepdims=True),1e-20);u=unit(acc);at={}
        for k,q in enumerate(np.round(p/1e-5).astype(int)): at.setdefault(tuple(q),[]).append(k)
        N=np.zeros_like(acc)
        for g in at.values():
            g=np.array(g);d=u[g]@u[g].T>0.0;N[g]=d@acc[g]
        v['n'][:,:3]=np.round(unit(N)*127)
        uq,inv=np.unique(v,return_inverse=True);order=np.full(len(uq),-1);out=[];seq=inv[i.reshape(-1)]   # drop unused/duplicate vertices, keep order of use
        for k in seq:
            if order[k]<0: order[k]=len(out);out.append(k)
        s.V=uq[out];s.I=order[seq].astype('<u2');assert len(s.V)<65536

def cstr(s,n): b=s.encode();assert len(b)<n,s;return b.ljust(n,b'\0')
def write(path,bones,motions,models):
    """flat little-endian file; every offset is from the start of the file and 16-byte aligned"""
    buf=bytearray(64)
    def put(b):
        while len(buf)%16: buf.append(0)
        o=len(buf);buf.extend(b);return o
    ot=put(b''.join(cstr(n+'.png',40)+struct.pack('<HHI',w,h,a) for n,w,h,a in TEX))
    ob=put(b''.join(cstr(n,24)+struct.pack('<i3f4f12f',p,*t,*q,*ib) for n,p,t,q,ib in bones)) if bones else 0
    mr=[]
    for n,fps,fl,ts,seat,root,data in motions: mr.append(cstr(n,16)+struct.pack('<IfIf4ffI8x',len(data),fps,fl,ts,*root,seat,put(data.tobytes())))
    om=put(b''.join(mr)) if mr else 0;cr=[]
    for m in models:
        ov=put(m.V.tobytes());oi=put(m.I.tobytes());os_=put(b''.join(cstr(n,16)+struct.pack('<IIiIBBHI',a,c,t,f,g,k,0,0) for n,a,c,t,f,g,k in m.sub))
        lo,hi=m.V['p'].min(0),m.V['p'].max(0);cr.append(cstr(m.name,32)+struct.pack('<6I6fi4x',ov,len(m.V),oi,len(m.I),os_,len(m.sub),*lo,*hi,m.attach))
    oc=put(b''.join(cr));struct.pack_into('<4s12I',buf,0,b'KCHB',1,len(buf),len(TEX),ot,len(bones),ob,len(motions),om,len(models),oc,VT.itemsize,0)
    open(path,'wb').write(buf);print(path,len(buf),'bytes',len(models),'models',len(motions),'motions')

def part(b,sub):
    u=[k for k in b if f'/{sub}01/' in k and k.endswith('.uno')];assert len(u)==1,(sub,u);k=u[0];return Obj(b[k],b.get(k[:-1]+'a')),os.path.dirname(k)

FL=lambda q:{2:BLEND,4:ALPHATEST}.get(q['type']&255,0)
LOOP,SEATED,ROOTMOVE,CLOSED,FLOOR=1,2,4,8,16
def models():
    TEX.clear();chars=[];bones=None
    for g in GIRLS:
        b=bundle(f'tt_chr_{g}_body01_hair01.bin');body,db=part(b,'body');face,df=part(b,'face');hair,dh=part(b,'hair');m=Model(g)
        assert [n['name'] for n in body.nodes][2:8]==['Hips','Chest','RightArm','RightForeArm','RightHand','Head']
        nb={0:0,1:0};nb.update({NODE[k]:i+1 for i,k in enumerate(BONES)})
        if bones is None:
            W=[np.eye(4)];W[0][:3,:3]=C;K=[C.T];bones=[('root',-1,np.zeros(3),quat(np.eye(3)),None)]
            for k in BONES:
                n=body.nodes[NODE[k]];p=nb[n['parent']];t=np.array(n['t'])*SCALE;R=euler(n['r']);L=np.eye(4);L[:3,:3]=R;L[:3,3]=t;W.append(W[p]@L)
                # bone frames are turned so that in the bind pose every bone has the model's axes (gakki: the axes its instrument is modelled in)
                K.append(C.T if k=='gakki' else W[-1][:3,:3].T);bones.append((k,p,K[p].T@t,quat(K[p].T@R@K[-1]),None))
            W=[w@np.block([[q,np.zeros((3,1))],[np.zeros((1,3)),np.ones((1,1))]]) for w,q in zip(W,K)];PAR=[x[1] for x in bones]
            bones=[(k,p,t,q,np.linalg.inv(w)[:3].reshape(-1)) for (k,p,t,q,_),w in zip(bones,W)]
        for o,d,nm in((body,db,'body'),(hair,dh,'hair'),(face,df,'face')):
            tx=[texture(f'{g}_{nm}' if i==0 else f'{g}_{nm}{i}',b[d+'/'+t]) for i,t in enumerate(o.textures)]
            for q in o.meshes:
                nn=o.nodes[q['node']];name=nn['name'] if nm=='face' else nm;grp=0;var=0
                for i,pre in enumerate(('me_','kuti_','mayu_')):
                    if name.startswith(pre): grp=i+1;var=int(name[len(pre):])
                m.add(name,q,tx[q['tex']],FL(q),grp,var,np.eye(4),BONES.index('Head')+1,nb)
        m.finish();chars.append(m);print(g,len(m.V),'verts',len(m.I)//3,'tris',m.V['p'].min(0),m.V['p'].max(0))
    mot=[];mb=bundle('teatime_mot.bin');info=json.load(open(HERE+'/motions.json')) if os.path.exists(HERE+'/motions.json') else {}
    rest=Obj(b[[k for k in b if '/body/' in k and k.endswith('.uno')][0]]).nodes
    for k in sorted(mb):
        M=Motion(mb[k]);nf=M.frames();P=np.zeros((nf,len(bones),7));P[:,0,3]=1
        for f in range(nf):
            for i,bn in enumerate(BONES):
                nd=NODE[bn];r=rest[nd];x=M.a+f;kp=K[PAR[i+1]].T;P[f,i+1,:4]=quat(kp@euler([M.ev(nd,a,x,r['r'][j]) for j,a in enumerate(('rx','ry','rz'))])@K[i+1]);P[f,i+1,4:]=kp@[M.ev(nd,a,x,r['t'][j])*SCALE for j,a in enumerate(('tx','ty','tz'))]
        for f in range(1,nf): s=(P[f,:,:4]*P[f-1,:,:4]).sum(-1)<0;P[f,s,:4]*=-1
        gap=np.abs(1-np.abs((P[0,:,:4]*P[-1,:,:4]).sum(-1))).max()+np.abs(P[0,:,4:]-P[-1,:,4:]).max();step=max((np.abs(1-np.abs((P[f,:,:4]*P[f-1,:,:4]).sum(-1))).max()+np.abs(P[f,:,4:]-P[f-1,:,4:]).max()) for f in range(1,nf))
        dist=lambda a,b:np.sqrt((((P[a,:,:4]-P[b,:,:4])**2).sum(-1).mean()))+np.abs(P[a,:,4:]-P[b,:,4:]).mean()
        gap=dist(0,nf-1);step0=(dist(0,1)+dist(nf-1,nf-2))/2;hip=P[:,1,4:]
        root=(hip[0,0],hip[0,1],hip[-1,0]-hip[0,0],hip[-1,1]-hip[0,1]);ts=float(np.abs(P[...,4:]).max())/32767;D=np.zeros((nf,len(bones),7),'<i2');D[...,:4]=np.round(P[...,:4]*32767);D[...,4:]=np.round(P[...,4:]/ts)
        n=os.path.basename(k)[:4];I=info.get(n,{});loop=I.get('loop',bool(gap<=step*1.6+1e-4));fl=(LOOP if loop else 0)|(SEATED if I.get('seated') else 0)|(FLOOR if I.get('floor') else 0)|(ROOTMOVE if np.hypot(root[2],root[3])>.05 else 0)|(CLOSED if gap<step0*.3 else 0)
        mot.append((n,M.fps,fl,ts,hip[:,2].min(),root,D));STAT.append(dict(n=n,fl=fl,frames=nf,gap=float(gap),step=float(step),hip=[hip.min(0).round(3).tolist(),hip.max(0).round(3).tolist()],root=[round(float(x),3) for x in root],gakki=sorted(M.tracks.get(43,{})),gk=P[0,16,4:].round(2).tolist(),other=M.other))
    write(OUT+'/chibi.bin',bones,mot,chars);json.dump(STAT,open((A.cache or OUT)+'/motstat.json','w'),indent=0,default=str)
    f=lambda r:f"| {r['n']} | {r['frames']/30:.2f} | {'loop' if r['fl']&1 else 'once'+(' → '+info.get(r['n'],{}).get('next','') if info.get(r['n'],{}).get('next') else '')} | {'chair' if r['fl']&2 else 'floor' if r['fl']&16 else ''} | {r['hip'][0][2]:.2f} | {info.get(r['n'],{}).get('tag','')} | {info.get(r['n'],{}).get('d','')} |"
    head=open(HERE+'/motions_head.md').read() if os.path.exists(HERE+'/motions_head.md') else ''
    open(HERE+'/MOTIONS.md','w').write(head+'| No. | seconds | plays | seat | lowest hips z | kind | what she does |\n|---|---|---|---|---|---|---|\n'+'\n'.join(map(f,STAT))+'\n')
STAT=[]
# ---------------------------------------------------------------- props: name, file under tea_time/ (no extension), piece ((lo),(hi)) box in final units or None, recentre?
IT='Item/';IN='Item/interior/';KO='Item/komono/'
def _i(d,n=None): return f'{IN}{d}/{n or "item_interior_"+d+"_s1"}'
def _k(d): return f'{KO}{d}/item_komono_{d}'
CHAIRS='Interior/item_spe_chair/item_spe_chair'
PROPS=[('guitar_yui','yui/musicalinstrument/C00_yui_sd_gakki'),('bass_mio','mio/musicalinstrument/C01_mio_sd_gakki'),('drums_ritsu','ritsu/musicalinstrument/C02_ritu_sd_gakki'),('keyboard_tsumugi','tsumugi/musicalinstrument/C03_mugi_sd_gakki'),('guitar_azusa','azusa/musicalinstrument/C04_azusa_sd_gakki'),
 ('shadow','char/common/shade/ch_shade'),
 ('table','Interior/item_spe_table/item_spe_table',None,1),('chair',CHAIRS,((-.2,-.68,-.1),(.18,-.36,.5)),(-.011,-.5415)),('chair_blue','Interior/item_spe_chair_side/item_spe_chair_side'),('kotatsu','Interior/item_spe_kotatu/item_spe_kotatu',None,1),('sofa',IN+'item_interior_36_sofa_s2/item_interior_36_sofa_s2'),
 ('teaset',_k('00_teaset')),('teapot',_k('00_teaset'),((-.11,-.052,-.1),(.19,.18,.3)),1,48),('teacup',_k('00_teaset'),((-.13,-.11,.004),(.03,.0,.08)),(-.063,-.056)),('cat_mug',_k('06_cupazusa')),('plate','Interior/item_spe_sara/item_spe_sara',None,1),
 ('cake_strawberry',IT+'eat/03_cake/item_eat_03_cake'),('cake_chocolate',IT+'eat/00_chocolat/item_eat_00_chocolat'),('cake_tart',IT+'eat/05_tarte/item_eat_05_tarte'),('taiyaki',IT+'eat/02_taiyaki/item_eat_02_taiyaki'),('cookies',IT+'eat/04_cookie/item_eat_04_cookie'),('rice_cracker',IT+'eat/06_dagasi/item_eat_06_dagasi'),('ice_pop',IT+'eat/01_ice/item_eat_01_ice'),('strawberry_milk',IT+'eat/07_ichigomilk/item_eat_07_ichigomilk'),
 ('cat_ears',_k('11_catear')),('tuner',_k('10_tuner')),('castanets',_k('19_castanets')),('microphone',_k('17_mic')),('board_game',_k('09_boardgame')),('textbook',_k('22_kyoukasyo')),('novel',_k('18_syousetu')),('memo_pad',KO+'item_komono_15_memo/item_komono_15_memo'),('album',KO+'item_komono_42_album/item_komono_42_album'),('secret_scores',KO+'item_komono_43_legend/item_komono_43_legend'),('lyrics_card',_k('12_kasicard')),('papers','Interior/item_spe_syorui/item_spe_syorui',None,1),('open_book','Interior/item_spe_kyoukasyo/item_spe_kyoukasyo'),
 ('phone',_k('41_cellphone')),('purse',_k('23_saifu')),('key',_k('31_kagi')),('costume_trunk',_k('08_trunk')),('shell',_k('07_kai')),('candle','Interior/item_spe_rousoku/item_spe_rousoku'),('club_room_sign',_k('40_plate')),('uniform',_k('25_seifuku')),('guitar_sawako',_k('38_guitarsawako')),
 ('case_yui',_i('31_caseyui')),('case_mio',_i('32_casemio')),('case_tsumugi',_i('33_casetumugi')),('case_azusa',_i('34_caseazusa')),('amp',_i('02_amp')),('radio',_i('00_rajikase')),('bookshelf',_i('05_hondana')),('cupboard',IN+'25_syokidana/item_interior_25_syokidana_s2'),('plant',_i('23_syokubutu')),('xmas_tree',_i('27_xtree')),('snowman',_i('03_yukidaruma')),('festival_sign',_i('17_kanban')),('bronze_rabbit',_i('14_usagi')),('tortoise',_i('15_kame')),
 ('plush_monster',_i('26_nuigurumi')),('suit_chicken',_i('18_torisuit')),('suit_horse',_i('19_umasuit')),('suit_dog',_i('20_inusuit')),('suit_cat',_i('21_nekosuit')),('suit_pig',_i('22_butasuit')),
 ('poster_yui',_i('06_posyui')),('poster_mio',_i('07_posmio')),('poster_ritsu',_i('08_posritu')),('poster_tsumugi',_i('09_postumugi')),('poster_azusa',_i('10_posazusa')),('poster_band',_i('11_posband')),
 ('doodle_yui',IT+'rakugaki/item_rakugaki_yui/item_rakugaki_yui'),('doodle_mio',IT+'rakugaki/item_rakugaki_mio/item_rakugaki_mio'),('doodle_ritsu',IT+'rakugaki/item_rakugaki_ritu/item_rakugaki_ritu'),('doodle_tsumugi',IT+'rakugaki/item_rakugaki_tumugi/item_rakugaki_tumugi'),('doodle_azusa',IT+'rakugaki/item_rakugaki_azusa/item_rakugaki_azusa')]
OPEN={'table','chair','chair_blue','kotatsu','sofa'}   # have faces missing on sides the game never shows
def pieces(M):
    """connected pieces of a mesh: lists of triangles"""
    ids={};k=[ids.setdefault(x.tobytes(),len(ids)) for x in np.round(M['p'],3)+0.];par=list(range(len(ids)))
    def f(x):
        while par[x]!=x: x=par[x]
        return x
    for a,b,c in M['tri']: par[f(k[b])]=f(k[a]);par[f(k[c])]=f(k[a])
    g={}
    for t in M['tri']: g.setdefault(f(k[t[0]]),[]).append(t)
    return [np.array(x) for x in g.values()]
def props():
    TEX.clear();out=[];b=dict(bundle('teatime_obj.bin'));b.update(bundle('teatime_chr.bin'));b.update(bundle('tokei_yu.bin'));tx={}
    for e in PROPS:
        name,path,box,cen,ntri=(e+(None,)*5)[:5];k=[p for p in b if p.endswith(path+'.uno')]
        if len(k)!=1: print('missing prop',name,k);continue
        k=k[0];o=Obj(b[k]);m=Model(name,-1 if 'musicalinstrument' not in k else 0 if name[0] in 'dk' else BONES.index('gakki')+1);d=os.path.dirname(k)
        for q in o.meshes:
            t=o.textures[q['tex']];u=(d,t)
            if u not in tx: tx[u]=texture('prop_'+(name if len(o.textures)==1 else f'{name}{q["tex"]}'),b[d+'/'+t])
            if box:
                P=q['p']@C.T*SCALE;keep=[z for z in pieces(q) if (P[z.reshape(-1)]>=box[0]).all() and (P[z.reshape(-1)]<=box[1]).all()]
                q=dict(q,tri=np.concatenate(keep))
            if name=='table':   # the game never shows its back, so the rear legs are cut away: mirror the front ones
                P=q['p']@C.T*SCALE;pc=pieces(q);y=lambda z:P[z.reshape(-1),1];front=np.concatenate([z for z in pc if y(z).max()<-1.2]);top=np.concatenate([z for z in pc if y(z).max()>-.8])
                Q=P.copy();Q[:,1]=-2.4-Q[:,1];n0=len(P);q=dict(q,p=np.concatenate([P,Q])/SCALE@C,uv=np.tile(q['uv'],(2,1)),c=np.tile(q['c'],(2,1)),tri=np.concatenate([top,front,front[:,::-1]+n0]))
            if cen:
                P=(q['p']@C.T*SCALE);z=P[q['tri'].reshape(-1)];c=[(z[:,0].min()+z[:,0].max())/2,(z[:,1].min()+z[:,1].max())/2] if cen==1 else cen;q=dict(q,p=(P-[c[0],c[1],z[:,2].min()])/SCALE@C)
            m.add('mesh',q,tx[u],FL(q)|(TWOSIDED if name in OPEN else 0),0,0)
        m.finish();out.append(m);print(name,len(m.V),'verts',len(m.I)//3,'tris',m.V['p'].min(0).round(3),m.V['p'].max(0).round(3))
    write(OUT+'/props.bin',[],[],out)
def icons():
    b=bundle('tokei_yu.bin');os.makedirs(OUT+'/emo',exist_ok=True)
    for k in sorted(b):
        if '/emotion/' in k and k.endswith('.uvr'): n='emo_'+os.path.basename(k).split('_')[-2] if 'emotion_icon' in k else os.path.basename(k)[:-4];a=uvr(b[k]);Image.fromarray(a).save(f'{OUT}/emo/{n}.png');print(n,a.shape,np.unique(a[...,3])[:4])
def ui():
    import uiassets;uiassets.run(cpk('std'),OUT)
def _wav(path,a,rate,gate=.01,pad=.02,peak=-9):
    """trim silence, 48 kHz (band-limited), short fades, peak -9 dBFS"""
    a=a.astype(float);on=np.nonzero(abs(a)>gate*abs(a).max())[0];a=a[max(0,on[0]-int(pad*rate)):on[-1]+int(pad*2*rate)];n=len(a);z=1
    while z<n+4096: z*=2
    a=np.pad(a,(0,z-n));m=round(z*48000/rate);a=np.fft.irfft(np.fft.rfft(a),m)[:round(n*48000/rate)]
    f=np.linspace(0,1,144);a[:144]*=f;a[-480:]*=np.linspace(1,0,480);a*=10**(peak/20)*32767/abs(a).max()
    with wave.open(path,'wb') as w: w.setparams((1,2,48000,0,'NONE',''));w.writeframes(np.round(a).astype('<i2').tobytes())
    return len(a)/48000
def sounds():
    """sounds.json: output name -> [file under sound/, category, note]"""
    S=json.load(open(HERE+'/sounds.json'));shutil.rmtree(OUT+'/snd',ignore_errors=True);os.makedirs(OUT+'/snd');c=cpk('snd');T={}
    for n,(f,cat,note) in S.items():
        a,r=vag(c.get('PSP_GAME/USRDIR/sound/'+f+'.vag'));T.setdefault(cat,[]).append(f"| {n}.wav | {_wav(f'{OUT}/snd/{n}.wav',a,r):.2f} | {note} | {f} |")
    md=open(HERE+'/sounds_head.md').read()
    for k,v in T.items(): md+=f'\n## {k}\n| file | s | what | source |\n|---|---|---|---|\n'+'\n'.join(v)+'\n'
    open(HERE+'/SOUNDS.md','w').write(md);print(len(S),'sounds')
def music():
    """ffmpeg miscounts the time stamps of these files (two ATRAC3+ frames per packet), so: raw PCM first, then cut to the exact sample range of the header"""
    os.makedirs(OUT+'/bgm',exist_ok=True);ff=shutil.which('ffmpeg') or '/opt/local/bin/ffmpeg';c=cpk('snd');J={}
    for f in sorted(c.f):
        if '/sound/bgm/' not in f or not f.endswith('.at3'): continue
        d=c.get(f);n=os.path.basename(f)[:-4];o=f'{OUT}/bgm/{n}.ogg';i=d.index(b'fact');total,_,skip=struct.unpack_from('<3I',d,i+8);loop=b'smpl' in d[:400]
        with tempfile.NamedTemporaryFile(suffix='.at3') as t:
            t.write(d);t.flush();raw=subprocess.run([ff,'-v','quiet','-i',t.name,'-f','s16le','-c:a','pcm_s16le','-'],capture_output=True).stdout
        a=np.frombuffer(raw[:len(raw)//4*4],'<i2').reshape(-1,2);short=skip+total-len(a);assert short<=0,(n,short);a=a[skip:skip+total]
        subprocess.run([ff,'-v','error','-y','-f','s16le','-ar','44100','-ac','2','-i','-','-ar','48000','-c:a','libvorbis','-q:a','4',o],input=a.tobytes(),check=True)
        J[n]=dict(seconds=round(total/44100,3),loop=loop,samples48k=round(total*48000/44100));print(n,J[n],os.path.getsize(o),'seam',int(abs(a[0].astype(int)-a[-1]).max()),'typical step',int(np.percentile(abs(np.diff(a[:,0].astype(int))),95)),flush=True)
    json.dump(J,open(OUT+'/bgm/bgm.json','w'),indent=0)
#STEPS
if __name__=='__main__':
    for s in A.steps or ['models','props','icons','sounds','music','ui']: globals()[s]()
