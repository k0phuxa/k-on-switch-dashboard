import bpy,bmesh,math,os,sys,json,numpy as np
from mathutils import Matrix,Vector
A=sys.argv[sys.argv.index('--')+1:];MODE=A[0] if A else 'geo'
D=os.path.dirname(os.path.abspath(__file__))+'/';OUT=D+'../romfs/'
bpy.ops.wm.read_factory_settings(use_empty=True);C=bpy.context;SC=C.scene
MATS={}
def mat(n,col=(.8,.8,.8),tex=None,rough=.6,metal=0,emit=0):
    if n in MATS: return MATS[n]
    m=bpy.data.materials.new(n);m.use_nodes=True;b=m.node_tree.nodes['Principled BSDF'];b.inputs['Base Color'].default_value=(*col,1);b.inputs['Roughness'].default_value=1;b.inputs['Specular IOR Level'].default_value=0
    if tex:
        t=m.node_tree.nodes.new('ShaderNodeTexImage');t.image=bpy.data.images.load(D+tex,check_existing=True);m.node_tree.links.new(t.outputs['Color'],b.inputs['Base Color'])
    m['tex']=tex or '';m['col']=col;m['rough']=rough;m['metal']=metal;m['emit']=emit;MATS[n]=m;return m
OB=[]
def reg(o,oid,m=None):
    me=o.data;mw=o.matrix_world.copy() if o.parent else Matrix.LocRotScale(o.location,o.rotation_euler if o.rotation_mode!='QUATERNION' else o.rotation_quaternion,o.scale)
    for q in list(o.users_collection): q.objects.unlink(o)
    if m: me.materials.clear();me.materials.append(m)
    me.transform(mw);o.matrix_world=Matrix();o.parent=None
    if len(me.uv_layers)==0: me.uv_layers.new(name='UV')
    me.uv_layers[0].name='UV'
    while len(me.uv_layers)>1: me.uv_layers.remove(me.uv_layers[-1])
    a=me.attributes.new('oid','INT','FACE');a.data.foreach_set('value',[oid]*len(me.polygons));OB.append(o);return o
def boxuv(me,s):
    uv=(me.uv_layers[0] if me.uv_layers else me.uv_layers.new(name='UV')).data
    for p in me.polygons:
        n=p.normal;k=max(range(3),key=lambda i:abs(n[i]))
        for li in p.loop_indices:
            c=me.vertices[me.loops[li].vertex_index].co;u=(c.y,c.z) if k==0 else (c.x,c.z) if k==1 else (c.x,c.y);uv[li].uv=(u[0]/s,u[1]/s)
def box(c,d,m,oid=0,s=1,bev=0,rot=(0,0,0)):
    bpy.ops.mesh.primitive_cube_add(size=1);o=C.object;o.data.transform(Matrix.Diagonal((*d,1)))
    if bev:
        q=o.modifiers.new('b','BEVEL');q.width=bev;q.segments=2;bpy.ops.object.modifier_apply(modifier='b')
    boxuv(o.data,s);o.location=c;o.rotation_euler=rot;return reg(o,oid,m)
def cyl(c,r,h,m,oid=0,rot=(0,0,0),n=24,r2=None,caps=True):
    bpy.ops.mesh.primitive_cone_add(vertices=n,radius1=r,radius2=r if r2 is None else r2,depth=h,end_fill_type='NGON' if caps else 'NOTHING');o=C.object
    for p in o.data.polygons: p.use_smooth=len(p.vertices)==4
    o.location=c;o.rotation_euler=rot;return reg(o,oid,m)
def rod(a,b,r,m,oid=0):
    a,b=Vector(a),Vector(b);d=b-a;return cyl((a+b)/2,r,d.length,m,oid,d.to_track_quat('Z','Y').to_euler(),8)
def quad(c,w,h,m,oid=0,rot=(math.pi/2,0,0),rep=(1,1)):
    bpy.ops.mesh.primitive_plane_add(size=1);o=C.object;o.data.transform(Matrix.Diagonal((w,h,1,1)))
    for l in o.data.uv_layers[0].data: l.uv=(l.uv[0]*rep[0],l.uv[1]*rep[1])
    o.location=c;o.rotation_euler=rot;return reg(o,oid,m)
def lathe(pts,c,m,oid=0,rot=(0,0,0),n=32):
    rm=max(p[0] for p in pts);bm=bmesh.new();rings=[[bm.verts.new((r*math.cos(t*2*math.pi/n),r*math.sin(t*2*math.pi/n),z)) for t in range(n)] for r,z in pts]
    for a,b in zip(rings,rings[1:]):
        for i in range(n): bm.faces.new((a[i],a[(i+1)%n],b[(i+1)%n],b[i])).smooth=True
    me=bpy.data.meshes.new('l');bm.to_mesh(me);o=bpy.data.objects.new('l',me);C.collection.objects.link(o);uv=me.uv_layers.new(name='UV').data
    for l in me.loops: v=me.vertices[l.vertex_index].co;uv[l.index].uv=(v.x/rm/2+.5,v.y/rm/2+.5)
    o.location=c;o.rotation_euler=rot;return reg(o,oid,m)
def model(n,loc,rz,size,oid=0,axis='z',tris=6000,rough=.6):
    before=set(bpy.data.objects);bpy.ops.import_scene.gltf(filepath=f'{D}ph/{n}/{n}.gltf');new=[o for o in bpy.data.objects if o not in before];ms=[o for o in new if o.type=='MESH']
    C.view_layer.update();P=[o.matrix_world@Vector(v) for o in ms for v in o.bound_box];lo=Vector(map(min,zip(*P)));hi=Vector(map(max,zip(*P)));dim=hi-lo;k=size/dim['xyz'.index(axis)];mid=Vector(((lo.x+hi.x)/2,(lo.y+hi.y)/2,lo.z))
    T=Matrix.Translation(loc)@Matrix.Rotation(rz,4,'Z')@Matrix.Scale(k,4)@Matrix.Translation(-mid);tot=sum(len(o.data.loop_triangles) or (o.data.calc_loop_triangles() or len(o.data.loop_triangles)) for o in ms);print('MODEL',n,[round(x*k,2) for x in dim],tot)
    for o in ms:
        w=o.matrix_world.copy();o.parent=None;o.data=o.data.copy();o.matrix_world=T@w
        if tot>tris:
            C.view_layer.objects.active=o;q=o.modifiers.new('d','DECIMATE');q.ratio=tris/tot;[x.select_set(x==o) for x in C.scene.objects];bpy.ops.object.modifier_apply(modifier='d')
        for i,sl in enumerate(o.data.materials):
            img=None;gl=bool(sl) and 'glass' in sl.name.lower();print('   mat',sl.name if sl else None)
            if sl:
                b=sl.node_tree.nodes.get('Principled BSDF');q=[b.inputs['Base Color']];seen=0
                while q and seen<20:
                    s=q.pop();seen+=1
                    for l in s.links:
                        if l.from_node.type=='TEX_IMAGE': img=l.from_node.image
                        else: q+=list(l.from_node.inputs)
            tx=os.path.relpath(bpy.path.abspath(img.filepath),D) if img else None;tx={'vintage_cabinet_01_a_diff_1k.jpg':'tex/cab_a.jpg','vintage_cabinet_01_b_diff_1k.jpg':'tex/cab_b.jpg'}.get(os.path.basename(tx or ''),tx);o.data.materials[i]=mat('cabglass',(.10,.13,.14),None,.05) if gl else mat('m_'+(tx or n),(.7,.7,.7),tx,rough)
        if n=='wall_clock':
            bm=bmesh.new();bm.from_mesh(o.data);gi={i for i,m in enumerate(o.data.materials) if m.name=='cabglass'};bmesh.ops.delete(bm,geom=[f for f in bm.faces if f.material_index in gi],context='FACES');bm.to_mesh(o.data);bm.free()
        reg(o,oid)
    for o in new:
        if o.type!='MESH': bpy.data.objects.remove(o)
def relief(png,h,loc,rot,oid,thick=.045,base=None,step=6):
    im=bpy.data.images.load(D+png);W,H=im.size;px=np.empty(W*H*4,'f');im.pixels.foreach_get(px);a=px.reshape(H,W,4)[...,3]>.5
    g=a[::step,::step];g=np.pad(g,2);edges={}
    for y,x in np.argwhere(g):   # oriented border edges
        for (dy,dx),(p,q) in {(-1,0):((x,y),(x+1,y)),(0,1):((x+1,y),(x+1,y+1)),(1,0):((x+1,y+1),(x,y+1)),(0,-1):((x,y+1),(x,y))}.items():
            if not g[y+dy,x+dx]: edges.setdefault(p,[]).append(q)
    best=[]
    while edges:
        s=next(iter(edges));l=[s];c=s
        while c in edges:
            n=edges[c].pop();
            if not edges[c]: del edges[c]
            c=n;l.append(c)
            if c==s: break
        if len(l)>len(best): best=l
    P=np.array(best[:-1],'f')
    for _ in range(3): P=(np.roll(P,1,0)+2*P+np.roll(P,-1,0))/4
    P=P[::2];k=h/H;cu=bpy.data.curves.new('r','CURVE');cu.dimensions='2D';cu.fill_mode='BOTH';cu.extrude=thick/2-.006;cu.bevel_depth=.006;cu.bevel_resolution=1;sp=cu.splines.new('POLY');sp.points.add(len(P)-1);sp.use_cyclic_u=True
    for i,(x,y) in enumerate(P): sp.points[i].co=((x-2)*step*k-W*k/2,(y-2)*step*k,0,1)
    o=bpy.data.objects.new('r',cu);C.collection.objects.link(o);C.view_layer.update();me=bpy.data.meshes.new_from_object(o);bpy.data.objects.remove(o);o=bpy.data.objects.new('r',me);C.collection.objects.link(o)
    uv=(me.uv_layers[0] if me.uv_layers else me.uv_layers.new(name='UV')).data
    for l in me.loops: v=me.vertices[l.vertex_index].co;uv[l.index].uv=(min(.999,max(.001,(v.x/k+W/2)/W)),min(.999,max(.001,v.y/k/H)))
    o.location=loc;o.rotation_euler=rot;return reg(o,oid,mat('rel_'+png,(1,1,1),png.replace('.png','.jpg'),.25))
pi=math.pi
# ---------- shared sheet of small things: one picture, one draw call ----------
PALI,AR=eval(open(D+'atlas.txt').read());atl=mat('atlas',(.8,.8,.8),'tex/atlas.jpg',.55)
def swuv(k): i=PALI[k];return ((i%16*64+32)/1024,1-(i//16*64+32)/1024)
def ruv(k,sub=None):
    x,y,w,h=AR[k]
    if sub: x+=sub[0]*w;w*=sub[1]-sub[0]
    return x/1024+.001,1-(y+h)/1024+.001,(x+w)/1024-.001,1-y/1024-.001
def paint(me,col):
    uv=(me.uv_layers[0] if me.uv_layers else me.uv_layers.new(name='UV')).data;u=swuv(col)
    for l in uv: l.uv=u
def ab(c,d,col,oid=0,rot=(0,0,0),pic=None,side='-y',sub=None,bev=0,m=None):
    """box from the sheet of small things; pic: a picture on the given side in its own axes"""
    bm=bmesh.new();bmesh.ops.create_cube(bm,size=1);bmesh.ops.scale(bm,vec=d,verts=bm.verts)
    if bev: bmesh.ops.bevel(bm,geom=list(bm.edges),offset=bev,segments=1,affect='EDGES')
    me=bpy.data.meshes.new('b');bm.to_mesh(me);bm.free();o=bpy.data.objects.new('b',me);C.collection.objects.link(o)
    paint(o.data,col)
    if pic:
        k='xyz'.index(side[1]);sg=-1 if side[0]=='-' else 1;a,b,e,f=ruv(pic,sub);uv=o.data.uv_layers[0].data
        for p in o.data.polygons:
            if p.normal[k]*sg>.9:
                for li in p.loop_indices:
                    v=o.data.vertices[o.data.loops[li].vertex_index].co;h=(v.x/d[0] if side[1]=='y' else v.y/d[1])*(1 if side in('-y','+x') else -1)
                    if side[1]=='z': h=v.x/d[0]
                    t=v.y/d[1] if side[1]=='z' else v.z/d[2];uv[li].uv=(a+(h+.5)*(e-a),b+(t+.5)*(f-b))
    o.location=c;o.rotation_euler=rot;return reg(o,oid,m or atl)
def ac(c,rr,h,col,oid=0,rot=(0,0,0),n=10,r2=None,caps=True):
    o=cyl((0,0,0),rr,h,atl,oid,(0,0,0),n,r2,caps);paint(o.data,col);o.data.transform(Matrix.LocRotScale(Vector(c),__import__('mathutils').Euler(rot),None));return o
def ar(a,b,rr,col,oid=0,n=6):
    a,b=Vector(a),Vector(b);d=b-a;return ac((a+b)/2,rr,d.length,col,oid,d.to_track_quat('Z','Y').to_euler(),n)
def al(pts,c,col,oid=0,n=16,rot=(0,0,0)): o=lathe(pts,c,atl,oid,rot,n);paint(o.data,col);return o
def tube(P,rr,m,oid=0,n=5,k=5):
    """wire through points, smoothed"""
    P=[Vector(p) for p in P];Q=[]
    for i in range(len(P)-1):
        a,b,c,d=P[max(0,i-1)],P[i],P[i+1],P[min(len(P)-1,i+2)]
        for j in range(k): t=j/k;Q.append(.5*((2*b)+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t**3))
    Q.append(P[-1]);bm=bmesh.new();R=[]
    for i,q in enumerate(Q):
        t=(Q[min(i+1,len(Q)-1)]-Q[max(i-1,0)]).normalized();u=t.cross(Vector((0,0,1)));u=u.normalized() if u.length>.05 else Vector((1,0,0));v=u.cross(t);R.append([bm.verts.new(q+(u*math.cos(x*2*pi/n)+v*math.sin(x*2*pi/n))*rr) for x in range(n)])
    for a,b in zip(R,R[1:]):
        for i in range(n): bm.faces.new((a[i],a[(i+1)%n],b[(i+1)%n],b[i])).smooth=True
    me=bpy.data.meshes.new('w');bm.to_mesh(me);o=bpy.data.objects.new('w',me);C.collection.objects.link(o);boxuv(me,1);return reg(o,oid,m)
# ---------- room ----------
wd=mat('floor',(.5,.3,.2),'tex/floor2.jpg',.26);wall=mat('wall',(.86,.8,.68),'tex/wall2.jpg',.9);wains=mat('wains',(.2,.12,.08),'tex/wains.jpg',.42);trim=mat('trim',(.13,.062,.034),None,.38);ceil=mat('ceil',(.88,.85,.78),None,.95);white=mat('white',(.52,.50,.45),None,.45);chrome=mat('chrome',(.75,.76,.78),None,.15,1);black=mat('black',(.03,.03,.035),None,.35)
X,Y,H=4.5,4,3.5
quad((0,0,0),2*X,2*Y,wd,rot=(0,0,0),rep=(4.5,4));quad((0,0,H),2*X,2*Y,ceil,rot=(pi,0,0))
for y in (-Y+.05,Y-.05): box((0,y,H-.06),(2*X,.1,.12),ceil,bev=.02)
for x in (-X+.05,X-.05): box((x,0,H-.06),(.1,2*Y,.12),ceil,bev=.02)
def wallseg(ax,p,a,b,z0,z1,m,s=2,t=.12):
    c=(a+b)/2;L=b-a;sg=1 if p>0 else -1
    box((p+sg*t/2,c,(z0+z1)/2) if ax=='x' else (c,p+sg*t/2,(z0+z1)/2),(t,L,z1-z0) if ax=='x' else (L,t,z1-z0),m,s=s)
    if m is wains:   # standing boards, 0.3 m each: picture 2.4 x 1.2 m
        me=OB[-1].data;uv=me.uv_layers[0].data
        for q in me.polygons:
            for li in q.loop_indices: v=me.vertices[me.loops[li].vertex_index].co;uv[li].uv=((v.y if ax=='x' else v.x)/2.4,v.z/1.2)
        n0=math.ceil((a+.06)/.3)
        while n0*.3<b-.04: y=n0*.3;box((p-sg*.008,y,(z0+z1)/2) if ax=='x' else (y,p-sg*.008,(z0+z1)/2),(.016,.034,z1-z0) if ax=='x' else (.034,.016,z1-z0),trim);n0+=1
wallseg('y',Y,-X,X,0,1.05,wains);wallseg('y',Y,-X,X,1.05,H,wall);wallseg('y',-Y,-X,X,0,1.05,wains);wallseg('y',-Y,-X,X,1.05,H,wall)
wins=[(-3.1,-1.5),(-.8,.8),(1.5,3.1)];ed=[-Y]+[e for w in wins for e in w]+[Y]
for i in range(0,len(ed),2): wallseg('x',-X,ed[i],ed[i+1],.75,3.05,wall)
wallseg('x',-X,-Y,Y,0,.75,wains);wallseg('x',-X,-Y,Y,3.05,H,wall)
D0,D1,DH=-3.2,-1.88,2.48;N0,N1,NZ0,NZ1=-1.55,-.37,1.22,2.40   # double door with a transom and a niche with folders
for a,b in ((-Y,D0),(D1,Y)): wallseg('x',X,a,b,0,1.05,wains)
for a,b,c,d in ((-Y,D0,1.05,H),(D1,N0,1.05,H),(N1,Y,1.05,H),(N0,N1,1.05,NZ0),(N0,N1,NZ1,H)): wallseg('x',X,a,b,c,d,wall)
wallseg('x',X,D0,D1,DH,H,wall)
for p,L,ax in ((Y,2*X,0),(-Y,2*X,0)): box((0,p-math.copysign(.02,p),1.07),(L,.05,.07),trim,bev=.008);box((0,p-math.copysign(.015,p),.07),(L,.04,.14),trim,bev=.008)
box((-X+.03,0,.77),(.16,2*Y,.05),trim,bev=.01);box((-X+.015,0,.07),(.04,2*Y,.14),trim)
for a,b in ((-Y,D0),(D1,Y)): box((X-.02,(a+b)/2,1.07),(.05,b-a,.07),trim,bev=.008)
for a,b in wins:   # window sill and latches
    box((-X+.07,(a+b)/2,.80),(.30,b-a+.16,.035),trim,bev=.008)
    for y in ((a*3+b)/4,(a+b*3)/4): ab((-X+.012,y,1.565),(.02,.11,.022),'dgrey');ab((-X+.03,y+.03,1.575),(.03,.02,.035),'dgrey')
for a,b in wins:   # tall windows with glazing bars
    m=(a+b)/2;w=b-a
    for y in (a,m,b): box((-X-.03,y,1.9),(.08,.07,2.3),white,bev=.006)
    for z in (.78,1.55,2.3,3.03): box((-X-.03,m,z),(.07,w,.055),white,bev=.006)
cur=mat('curtain',(.78,.62,.5),'tex/curt.jpg',.95)
for a,b in wins:
    for s0,e in ((a-.22,.42),(b-.2,.42)):
        bm=bmesh.new();N=40;R=[[bm.verts.new((-X+.17+.045*math.sin(i*.95+z*.4)*(1.15-.25*z/3),s0+e*i/N,.835+z*2.335)) for i in range(N+1)] for z in (0,.35,.7,1)]
        for r,q in zip(R,R[1:]):
            for i in range(N): bm.faces.new((r[i],r[i+1],q[i+1],q[i])).smooth=True
        me=bpy.data.meshes.new('c');bm.to_mesh(me);o=bpy.data.objects.new('c',me);C.collection.objects.link(o);boxuv(me,.6);reg(o,15 if a==1.5 and s0==a-.22 else 0,cur)
    rod((-X+.17,a-.3,3.19),(-X+.17,b+.3,3.19),.014,chrome)
# blackboard
box((-.35,Y-.03,1.98),(4.3,.05,1.42),mat('oakframe',(.42,.24,.12),'tex/oak_veneer_01.jpg',.45),s=.7,bev=.012);quad((-.35,Y-.058,1.98),4.14,1.27,mat('board',(.035,.15,.10),'tex/board.jpg',.8),1);box((-.35,Y-.1,1.27),(4.2,.12,.03),MATS['oakframe'],bev=.006)
for i,c in enumerate(((.95,.95,.92),(1,.55,.6),(.98,.88,.45))): rod((-1.2+i*.14,Y-.1,1.292),(-1.12+i*.14,Y-.11,1.292),.006,mat(f'chalk{i}',c))
box((.55,Y-.1,1.305),(.17,.06,.045),mat('eraser',(.15,.2,.4)),bev=.006)
ab((-.35,Y-.17,2.95),(1.5,.15,.05),'green',bev=.012);ab((-.35,Y-.17,2.922),(1.42,.09,.02),'white');box((-.35,Y-.17,2.905),(1.36,.03,.022),mat('lamp',(1,.95,.85),None,.5,0,1))
for x in (-.85,.15): ab((x,Y-.09,3.0),(.03,.18,.03),'dgreen')
ab((2.06,Y-.015,1.77),(.44,.03,1.02),'dgrey')
for q in ((.22-.02,0,1.02),(-.22+.02,0,1.02)): ab((2.06+q[0],Y-.024,1.77),(.035,.025,1.04),'wood')
for z in (1.27,2.27): ab((2.06,Y-.024,z),(.46,.025,.035),'wood')
for k,x,z,w,q in (('n1',1.965,2.10,.155,.03),('n2',2.155,2.09,.155,-.04),('cal',2.06,1.80,.24,0),('n3',1.965,1.47,.155,-.03),('n1',2.155,1.46,.155,.05)): ab((x,Y-.034,z),(w,.004,w*170/128),'white',0,(0,q,0),k)
# door and corridor (oid 8)
door=mat('door',(.33,.18,.09),'tex/door2.jpg',.4);ym=(D0+D1)/2
LH=2.05;LW=(D1-D0)/2
for i in (0,1):   # the left leaf (hinge y=-3.2) moves, the other one stands still
    yc=D0+LW*(i+.5);O_=8 if i==0 else 0;box((X+.05,yc,LH/2),(.05,LW-.008,LH),door,O_,s=1,bev=.008)
    for z0,h in ((.32,.42),(.80,.38)): box((X+.018,yc,z0+.0),(.02,.46,h),door,O_,s=1.3,bev=.012)
    ab((X+.016,yc,1.48),(.014,.50,.74),'dwood',O_);ab((X+.008,yc,1.48),(.012,.44,.68),'white',O_,(0,0,0),'glass','-x')
    ab((X+.018,yc+(LW/2-.07)*(1 if i==0 else -1),1.02),(.02,.04,.20),'brass',O_);ar((X-.02,yc+(LW/2-.07)*(1 if i==0 else -1),.94),(X-.02,yc+(LW/2-.07)*(1 if i==0 else -1),1.10),.009,'brass',O_)
box((X+.03,ym,2.08),(.14,D1-D0,.06),trim,bev=.008)
for i in range(4): ab((X+.05,D0+(i+.5)*(D1-D0)/4,2.27),(.012,(D1-D0)/4-.03,.33),'tube')
for i in range(1,4): box((X+.04,D0+i*(D1-D0)/4,2.27),(.06,.045 if i==2 else .03,.33),trim)
for y in (D0-.02,D1+.02): box((X+.0,y,DH/2),(.17,.09,DH),trim,bev=.01)
box((X,ym,DH-.01),(.18,D1-D0+.13,.09),trim,bev=.01)
ab((X-.09,ym+.1,2.86),(.18,.46,.27),'brown',0,(0,-.18,0),'speaker','-x')   # school loudspeaker
ar((X-.012,ym+.1,3.0),(X-.012,ym+.1,H),.008,'cream')
hall=mat('hall',(.7,.6,.48));quad((X+1.4,ym,1.5),4,3,hall,rot=(pi/2,0,-pi/2));quad((X+.75,ym,0),1.4,4,wd,rot=(0,0,0))
# lamps
lamp=MATS['lamp'];LP=[(-2.4,-1.2),(1.6,-1.2),(-2.4,1.4),(1.6,1.4)]
for x,y in LP: rod((x,y,H),(x,y,2.95),.008,black);al([(.012,.17),(.03,.15),(.034,.10),(.10,.07),(.20,-.035),(.205,-.045)],(x,y,2.83),'kettle',0,24);lathe([(.03,.06),(.055,.02),(.06,-.02),(.04,-.06),(.001,-.075)],(x,y,2.83),lamp,n=14)
# ---------- table ----------
TX,TY,TZ=.6,.55,.74;cl=mat('cloth',(.9,.45,.45),'tex/cloth.jpg',.95)
# four desks pushed together and a runner cloth
desk=mat('desk',(.6,.42,.25),'tex/desk.jpg',.34)
for ix in (-1,1):
    for iy in (-1,1):
        cx,cy=TX+ix*.603,TY+iy*.328;box((cx,cy,TZ-.012),(1.2,.65,.03),desk,s=.9,bev=.006);ab((cx,cy+.02*iy,TZ-.095),(1.06,.46,.12),'grey')
        for q in (-1,1): 
            ab((cx+q*.53,cy,TZ-.045),(.03,.56,.03),'steel');ar((cx+q*.53,cy-.05,.03),(cx+q*.53,cy-.05,TZ-.04),.018,'steel');ab((cx+q*.53,cy,.02),(.034,.54,.028),'steel')
        ar((cx-.53,cy-.05,.16),(cx+.53,cy-.05,.16),.012,'steel')
box((TX,TY-.0,TZ+.008),(2.0,.98,.007),cl,s=.5,bev=.002)
def chair(x,y,a):
    M_=Matrix.Translation((x,y,0))@Matrix.Rotation(a,4,'Z');f=lambda *v:M_@Vector(v);z=(0,0,a)
    ab(f(0,0,.43),(.43,.42,.06),'blue',0,z,bev=.014);ab(f(0,.20,.71),(.40,.045,.23),'blue',0,(-.12,0,a),bev=.012)
    for q in (-1,1):
        ab(f(q*.225,-.17,.31),(.034,.04,.62),'dwood',0,z);ab(f(q*.225,.205,.41),(.034,.04,.82),'dwood',0,(-.05,0,a));ab(f(q*.225,.0,.635),(.045,.42,.026),'wood',0,z);ab(f(q*.225,.02,.36),(.026,.36,.04),'dwood',0,z)
    ab(f(0,-.17,.375),(.42,.026,.04),'dwood',0,z);ab(f(0,.21,.56),(.42,.026,.03),'dwood',0,z)
for x,a in ((-.75,0),(.1,.12),(.85,-.08)): chair(TX+x,TY+1.12,a)
chair(TX-1.62,TY,pi/2+.1);chair(TX+1.66,TY+.1,-pi/2-.2)
model('tea_set_01',(TX+.0,TY+.36,TZ+.012),0,.95,0,'x',11000,.12)
# ---------- stage by the window ----------
yel=mat('shell',(.93,.62,.05),None,.12);head=mat('head',(.93,.91,.85),None,.5);gold=mat('gold',(.86,.62,.22),None,.22,1);O=4
def drum(c,r,h,rot,front=None):
    cyl(c,r,h,yel,O,rot,40,caps=False);R=Matrix.Rotation(rot[2],4,'Z')@Matrix.Rotation(rot[1],4,'Y')@Matrix.Rotation(rot[0],4,'X')
    for s in (-1,1):
        p=Vector(c)+R@Vector((0,0,s*h/2));lathe([(r+.012,-.018),(r+.014,.01),(r-.004,.016),(r-.008,.004)],p,chrome,O,rot,40)
        lathe([(r-.003,.0),(.001,.001)] if s>0 else [(.001,0),(r-.003,.0)],Vector(c)+R@Vector((0,0,s*(h/2+.004))),front if s>0 and front else head,O,rot,40)
    for i in range(8):
        a=i*pi/4+.2;q=Vector((math.cos(a)*(r+.012),math.sin(a)*(r+.012),0));rod(Vector(c)+R@(q+Vector((0,0,-h/2))),Vector(c)+R@(q+Vector((0,0,h/2))),.004,chrome,O);box(Vector(c)+R@q,(.02,.02,.05),chrome,O,rot=rot)
dx,dy=-3.05,2.95;ht=mat('htt',(1,1,1),'tex/htt.jpg',.5)
drum((dx,dy-.05,.31),.29,.4,(pi/2,0,0),ht);drum((dx-.2,dy-.12,.78),.155,.2,(.35,0,0));drum((dx+.2,dy-.12,.78),.165,.22,(.35,0,0));drum((dx-.58,dy+.1,.42),.205,.38,(.06,0,0));drum((dx+.55,dy+.12,.62),.18,.14,(.12,0,0))
for x,y,z,r,t in ((-.62,-.12,1.2,.23,.25),(.62,-.1,1.24,.25,.22),(.75,.32,.92,.18,0)):
    p=(dx+x,dy+y,z);lathe([(.001,.035),(.03,.03),(.045,.012),(r*.6,.006),(r,-.012)],p,gold,O,(t,0,0),48);rod((dx+x,dy+y+.02,.25),(dx+x,dy+y+.02,z+.05),.009,chrome,O)
    for k in range(3): a=k*2.09+.5;rod((dx+x,dy+y+.02,.32),(dx+x+.2*math.cos(a),dy+y+.02+.2*math.sin(a),.02),.007,chrome,O)
rod((dx,dy-.1,.6),(dx,dy-.1,.72),.014,chrome,O);cyl((dx,dy+.62,.5),.17,.08,black,O);rod((dx,dy+.62,0),(dx,dy+.62,.48),.02,chrome,O)
# synthesizer (oid 2)
sx,sy,sz=-1.95,1.55,.86;tl=.42;q=box((sx,sy,sz),(1.24,.355,.075),black,2,bev=.012,rot=(tl,0,0));n=Vector((0,-math.sin(tl),math.cos(tl)));quad(Vector((sx,sy,sz))+n*.039,1.225,.351,mat('syn',(1,1,1),'tex/syn.jpg',.3),2,(tl,0,0))
for s in (-1,1): rod((sx-s*.42,sy+.05,0),(sx+s*.42,sy+.05,sz-.05),.017,black,2);rod((sx-s*.42,sy-.17,.018),(sx-s*.42,sy+.27,.018),.017,black,2);rod((sx+s*.42,sy-.17,sz-.11),(sx+s*.42,sy+.2,sz+.03),.013,black,2)
# amplifiers and guitars
def amp(c,w,h,oid,rz=0):
    R=Matrix.Rotation(rz,3,'Z');f=lambda v:Vector(c)+R@Vector(v)
    box(f((0,0,h/2)),(w,.28,h),mat('tolex',(.035,.035,.04),'tex/tolex.jpg',.7),oid,s=.3,bev=.012,rot=(0,0,rz));box(f((0,-.142,h*.42)),(w-.07,.012,h*.7),mat('grille',(.2,.18,.16),'tex/grille.jpg',.9),oid,s=.12,rot=(0,0,rz));box(f((0,-.143,h*.87)),(w-.06,.014,h*.13),gold,oid,rot=(0,0,rz))
    for i in range(7): cyl(f(((i-3)*(w-.16)/6,-.16,h*.87)),.016,.03,black,oid,(pi/2,0,rz),14)
amp((-4.05,1.75,0),.62,.62,3,.9);amp((-1.05,3.62,0),.56,.5,7,0)
relief('tex/t_lpD.png',1.18,(-3.55,1.0,.0),(pi/2-.16,0,.5),6);relief('tex/t_bass.png',1.13,(-1.12,3.18,.02),(pi/2-.12,0,-.05),7)
rod((-3.55+.0,1.12,.02),(-3.55,1.1,.5),.01,black,6);rod((-1.1,3.3,.02),(-1.1,3.28,.6),.01,black,7)
# cupboard, sofa, aquarium
model('vintage_cabinet_01',(3.35,3.72,0),0,2.25,5,'z',9000);model('potted_plant_02',(-4.05,-3.45,0),0,1.2,0,'z',7000);model('wall_clock',(2.55,Y-.05,2.75),0,.36,0,'z',4000)

def bench(x,y,w):   # blue bench with wooden sides
    ab((x-.02,y,.375),(.50,w-.08,.09),'blue',bev=.02);ab((x+.235,y,.67),(.075,w-.08,.46),'blue',0,(0,.13,0),bev=.018);ab((x+.27,y,.50),(.02,w-.08,.80),'dwood',0,(0,.10,0))
    for q in (-1,1):
        t=y+q*(w/2-.02);ab((x-.24,t,.29),(.055,.045,.58),'dwood');ab((x+.24,t,.46),(.055,.045,.92),'dwood',0,(0,.10,0));ab((x-.02,t,.585),(.54,.06,.032),'brown',bev=.008);ab((x,t,.30),(.46,.03,.05),'dwood')
    ab((x-.24,y,.31),(.03,w-.08,.05),'dwood')
bench(3.97,.42,1.30)
for i,(yy,a) in enumerate(((.12,.1),(.24,-.05),(.62,.2),(.74,.12))):   # indoor shoes under the bench
    R_=Matrix.Translation((3.82,yy,0))@Matrix.Rotation(pi/2+a,4,'Z')
    for (c,d,k) in (((0,.02,.032),(.075,.15,.05),'shoe'),((0,.105,.026),(.074,.06,.042),'toe'),((0,-.03,.064),(.05,.07,.02),'navy')): ab(R_@Vector(c),d,k,0,(0,0,pi/2+a),bev=.012)
# cabinet with sliding doors: boombox, books, a box
kx,ky=4.17,2.66;box((kx,ky,.31),(.54,.88,.56),desk,s=.9,bev=.006);ab((kx+.01,ky,.02),(.48,.82,.04),'dwood');ab((kx-.01,ky,.60),(.57,.92,.03),'wood',bev=.006)
for q in (-1,1): box((kx-.275+.006*q,ky+q*.21,.32),(.014,.43,.47),door,s=1.6,bev=.004);ac((kx-.286,ky+q*.36,.34),.022,.012,'brass',0,(0,pi/2,0),10)
rr=-pi/2+.10;RM=Matrix.Translation((4.03,2.82,.617))@Matrix.Rotation(rr,4,'Z');rf=lambda *v:RM@Vector(v)
ab(rf(0,0,.145),(.46,.13,.27),'black',9,(0,0,rr),'radio','-y',bev=.004)
for q in (-1,1): ab(rf(q*.205,0,.325),(.014,.02,.10),'alu',9,(0,0,rr));ab(rf(q*.17,.0,.004),(.05,.10,.012),'black',9,(0,0,rr))
ab(rf(0,0,.372),(.43,.03,.022),'black',9,(0,0,rr),bev=.005);ar(rf(.19,.05,.28),rf(.30,.06,.62),.003,'steel',9)
for i in range(5): ab(rf(-.13+i*.034,-.02,.285),(.026,.03,.012),'alu',9,(0,0,rr))
for i in range(2): ac(rf(.08+i*.05,-.02,.29),.012,.022,'steel',9,(0,0,0),10)
ab((4.13,2.36,.715),(.15,.16,.20),'brown',0,(0,0,-.04),'books','-x',(.02,.20));ab((4.12,2.50,.69),(.16,.14,.15),'dots',0,(0,0,.25),'dots','-x') if 'dots' in PALI else ab((4.12,2.50,.69),(.16,.14,.15),'pink',0,(0,0,.25),'dots','-x')
tx,ty=3.98,1.65;box((tx,ty,.42),(.52,.96,.82),door,10,s=1.1,bev=.010);ab((tx+.01,ty,.01),(.46,.9,.02),'dwood',10);ab((tx-.265,ty,.42),(.008,.012,.70),'dwood',10);[ac((tx-.268,ty+q*.05,.46),.014,.02,'brass',10,(0,pi/2,0),10) for q in(-1,1)];ab((tx+.02,ty,1.445),(.15,.62,.045),'dgrey',10,bev=.01);ab((tx+.19,ty+.34,1.30),(.07,.10,.26),'black',10);box((tx,ty,.865),(.42,.9,.05),black,10,bev=.005);box((tx,ty,.915),(.38,.86,.05),mat('sand',(.75,.6,.38),'tex/sand.jpg',1),10,s=.3);box((tx,ty,1.4),(.42,.9,.045),black,10,bev=.005)
for a in (-1,1):
    for b in (-1,1): box((tx+a*.2,ty+b*.44,1.13),(.012,.012,.5),mat('glassedge',(.35,.6,.58),None,.1),10)
for i,(y,z,r,w) in enumerate(((1.12,1.72,-.06,.5),(.52,1.93,.05,.56),(-.03,1.68,-.03,.46),(.54,1.45,.04,.44))):
    h=w*.72;box((X-.012,y,z),(.006,w+.05,h+.09),mat('photopaper',(.93,.91,.87),None,.5),1+10,rot=(r,0,0));quad((X-.017,y,z+.012),w,h,mat(f'kon{i+1}',(1,1,1),f'tex/kon{i+1}.jpg',.35),11,(pi/2,0,-pi/2) if 0 else (pi/2-0,0,-pi/2));OB[-1].data.transform(Matrix.Translation((0,y,z))@Matrix.Rotation(r,4,'X')@Matrix.Translation((0,-y,-z)))
    cyl((X-.025,y,z+h/2+.01),.014,.02,mat(f'mag{i%2}',((.85,.2,.25),(.95,.7,.2))[i%2],None,.2),11,(0,pi/2,0),14)
for k,y,z,w,h in (('club',1.86,1.92,.44,.44),('cal',2.62,1.86,.30,.40)): ab((X-.012,y,z),(.006,w,h),'white',0,(0,0,0),k,'-x')
# niche with folders and books (behind the whiteboard, as in the show)
nc=(N0+N1)/2;nw=N1-N0;ab((X+.33,nc,(NZ0+NZ1)/2),(.02,nw+.06,NZ1-NZ0+.06),'dwood')
for y in (N0-.01,N1+.01): ab((X+.16,y,(NZ0+NZ1)/2),(.34,.03,NZ1-NZ0),'brown')
for z in (NZ0,1.62,2.03,NZ1): ab((X+.16,nc,z),(.33,nw+.02,.026),'brown')
for y in (N0-.03,N1+.03): box((X-.012,y,(NZ0+NZ1)/2),(.035,.06,NZ1-NZ0+.12),trim,bev=.006)
for z in (NZ0-.03,NZ1+.03): box((X-.012,nc,z),(.035,nw+.12,.06),trim,bev=.006)
for z,h,k,L in ((1.633,.30,'binders',((-1.53,-1.03,.02,.24),(-1.02,-.62,.30,.50),(-.57,-.40,.60,.68))),(1.233,.31,'binders',((-1.53,-.85,.5,.83),(-.8,-.4,.1,.3))),(2.043,.25,'old',((-1.53,-1.12,0,.36),(-1.10,-.80,.4,.66))),(2.043,.22,'books',((-.78,-.42,.1,.42),))):
    for a,b,u,v in L: ab((X+.15,(a+b)/2,z+h/2),(.2,b-a,h),'cream',0,(0,0,0),k,'-x',(u,v))
# whiteboard on wheels (oid 14): the surface is clean, the code writes on it
WO=Vector((3.90,-.90,1.32));wa=.12;wn=Vector((-math.cos(wa),-math.sin(wa),0));wr=Vector((math.sin(wa),-math.cos(wa),0));wz=math.atan2(wr.y,wr.x);f=lambda x,y,z:WO+wr*x+wn*z+Vector((0,0,y));RZ=(0,0,wz)
box(f(0,0,-.006),(1.22,.012,.76),mat('wbrd',(.90,.91,.91),None,.16),14,rot=RZ);ab(f(0,0,-.016),(1.22,.006,.76),'grey',14,RZ)
for q in (-1,1): ab(f(0,q*.392,-.004),(1.28,.028,.026),'alu',14,RZ,bev=.004);ab(f(q*.622,0,-.004),(.026,.028,.81),'alu',14,RZ,bev=.004)
for q in (-1,1):
    ab(f(q*.665,-.42,-.012),(.034,.034,1.68),'alu',14,RZ,bev=.004);ab(f(q*.665,-1.235,-.012),(.045,.52,.034),'alu',14,RZ,bev=.006)
    for t in (-.23,.23): ac(f(q*.665,-1.287,-.012+t),.031,.022,'black',14,(0,pi/2,wz),12);ab(f(q*.665,-1.262,-.012+t),(.03,.05,.03),'dgrey',14,RZ)
    ac(f(q*.692,.02,-.012),.022,.03,'dgrey',14,(0,pi/2,wz),10)
ab(f(0,-.90,-.012),(1.30,.026,.03),'alu',14,RZ);ab(f(0,-.425,.030),(1.0,.085,.010),'alu',14,RZ);ab(f(0,-.418,.070),(1.0,.006,.024),'alu',14,RZ)
for x,k in ((-.36,'black'),(-.21,'red'),(-.06,'blue')): ac(f(x,-.411,.034),.0085,.12,k,14,(0,pi/2,wz+.04),8);ac(f(x+.052,-.411,.034),.0095,.03,'dgrey' if k=='black' else k,14,(0,pi/2,wz+.04),8)
ab(f(.26,-.402,.032),(.13,.05,.032),'navy',14,RZ,bev=.005);ab(f(.26,-.416,.032),(.125,.048,.008),'grey',14,RZ)
# electric organ by the window, a stool, sheet music
gx,gy=-4.24,-.60;ab((gx,gy,.82),(.40,1.24,.16),'dwood',bev=.006);ab((gx-.12,gy,1.02),(.05,1.24,.26),'dwood',0,(0,-.15,0));ab((gx+.10,gy,.905),(.17,1.12,.012),'white',0,(0,0,0));OB[-1].data.materials[0]=atl
me=OB[-1].data;a_,b_,c_,d_=ruv('keys')
for p in me.polygons:
    if p.normal.z>.9:
        for li in p.loop_indices: v=me.vertices[me.loops[li].vertex_index].co;me.uv_layers[0].data[li].uv=(a_+(v.y-gy+.56)/1.12*(c_-a_),d_-(v.x-gx-.015)/.17*(d_-b_))
for q in (-1,1): ab((gx,gy+q*.58,.38),(.34,.05,.76),'dwood');ab((gx+.05,gy+q*.58,.02),(.48,.06,.04),'dwood')
ab((gx-.05,gy,.42),(.03,1.12,.30),'brown');ab((gx-.075,gy+.06,1.09),(.008,.36,.25),'white',0,(0,-.15,0),'score','+x')
ab((gx+.55,gy,.44),(.30,.52,.05),'dwood',bev=.01)
for q in (-1,1):
    for t in (-1,1): ab((gx+.55+t*.11,gy+q*.21,.21),(.03,.03,.42),'dwood')
# music stand by the blackboard
px,py=-.42,3.60;rod((px,py,.10),(px,py,.92),.009,black);ab((px,py-.02,1.03),(.42,.012,.28),'black',0,(-.35,0,0));ab((px,py-.034,1.035),(.37,.004,.26),'white',0,(-.35,0,0),'score');ab((px,py-.075,.905),(.42,.05,.008),'black',0,(-.35,0,0))
for k in range(3): a=k*2.09+.5;rod((px,py,.18),(px+.21*math.cos(a),py+.21*math.sin(a),.012),.006,black)
# basket, a box of sheet music, sockets, wires
o=al([(.001,.0),(.105,.0),(.135,.30),(.142,.305),(.128,.30),(.10,.02),(.001,.02)],(1.62,3.76,0),'bin',0,16)
for x,y,z,q in ((1.60,3.74,.27,.05),(1.67,3.79,.28,.045),(1.58,3.81,.26,.04)): bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1,radius=q);C.object.location=(x,y,z);C.object.rotation_euler=(x*9,y*5,1);paint(C.object.data,'white');reg(C.object,0,atl)
ab((1.18,3.74,.15),(.40,.30,.30),'card',0,(0,0,.06),'box');ab((1.10,3.71,.302),(.18,.30,.006),'card',0,(0,.35,.06));ab((1.18,3.73,.33),(.24,.18,.09),'cream',0,(0,.1,.3),'n1','+z')
for c,d,ax in (((-1.62,Y-.02,.32),(.075,.012,.115),0),((3.0-.75,Y-.02,.32),(.075,.012,.115),0),((X-.02,2.17,.32),(.012,.075,.115),1),((-X+.02,2.62,.36),(.012,.075,.115),1)):
    ab(c,d,'cream',bev=.003)
    for z in (-.024,.024): ab((c[0]-(.007 if ax else 0)*(1 if c[0]>0 else -1),c[1]-(0 if ax else .007),c[2]+z),(.003,.028,.018) if ax else (.028,.003,.018),'dgrey')
cord=mat('cord',(.02,.02,.022),None,.5)
tube([(-3.95,1.55,.30),(-3.72,1.42,.03),(-3.3,1.62,.008),(-3.05,1.28,.008),(-3.30,.86,.008),(-3.52,.95,.10),(-3.50,.98,.22)],.0065,cord)
tube([(-1.05,3.46,.34),(-1.0,3.28,.03),(-.62,3.02,.008),(-.68,2.72,.008),(-1.0,2.86,.008),(-1.06,3.08,.14)],.0065,cord)
tube([(-1.45,1.62,.80),(-1.38,1.75,.10),(-1.15,2.05,.008),(-1.42,2.6,.008),(-1.75,3.0,.008),(-1.66,3.6,.008),(-1.62,3.95,.20),(-1.62,3.965,.32)],.0055,cord)
tube([(-4.12,1.98,.12),(-4.25,2.25,.01),(-4.36,2.55,.02),(-4.47,2.62,.35)],.0055,cord);tube([(4.22,2.13,1.2),(4.36,2.17,.9),(4.40,2.17,.5),(4.47,2.17,.33)],.005,cord)
# window sill: Ritsu's helmet, a kettle, books
al([(.001,.145),(.05,.138),(.10,.10),(.125,.04),(.132,.0),(.175,-.012),(.17,-.018),(.12,-.008)],(-4.37,2.02,.838),'yellow',0,20);ab((-4.37,2.02,.945),(.22,.03,.09),'yellow',0,(0,0,0),bev=.02)
al([(.001,0),(.09,0),(.115,.05),(.11,.11),(.07,.15),(.065,.155),(.03,.17),(.001,.175)],(-4.38,2.52,.82),'kettle',0,18);al([(.014,.17),(.02,.20),(.001,.205)],(-4.38,2.52,.82),'black',0,8);ar((-4.30,2.47,.88),(-4.20,2.41,.97),.013,'kettle',0,7);tube([(-4.38,2.42,.95),(-4.38,2.44,1.05),(-4.38,2.60,1.05),(-4.38,2.62,.95)],.008,atl,0,5,4);paint(OB[-1].data,'kettle')
ab((-4.38,2.27,.835),(.17,.23,.03),'red',0,(0,0,.2));ab((-4.38,2.27,.862),(.15,.21,.024),'blue',0,(0,0,-.1))
json.dump({'table':[TX,TY,TZ],'lcd':[sx,sy,sz,tl],'tank':[tx,ty,1.13],'door':[X+.05,D0,D1]},open(D+'anchors.json','w'))
# ---------- one mesh ----------
for o in OB: C.collection.objects.link(o)
bpy.ops.object.select_all(action='DESELECT')
for o in OB: o.select_set(True)
C.view_layer.objects.active=OB[0];bpy.ops.object.join();R=C.object;R.name='ROOM'
bm=bmesh.new();bm.from_mesh(R.data);bmesh.ops.triangulate(bm,faces=bm.faces);bm.to_mesh(R.data);bm.free();print('TRIS',len(R.data.polygons),'MATS',len(R.data.materials))
if R.data.uv_layers.get('LM') is None: R.data.uv_layers.new(name='LM')
R.data.uv_layers['LM'].active=True;bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT');bpy.ops.uv.smart_project(angle_limit=1.15,island_margin=.0011,area_weight=.4,correct_aspect=False,scale_to_bounds=False);bpy.ops.object.mode_set(mode='OBJECT')
# stretch narrow pieces of the unwrap (frames, legs) to at least 4 texels of the 2048 map, otherwise they bake black
import numpy as np
me=R.data;nl=len(me.loops);uvl=me.uv_layers['LM'].data;uv=np.empty(nl*2,'f');uvl.foreach_get('uv',uv);uv=uv.reshape(-1,2).astype('f8');vi=np.empty(nl,'i');me.loops.foreach_get('vertex_index',vi)
key=np.stack([vi,np.round(uv[:,0]*1e5),np.round(uv[:,1]*1e5)],1).astype('i8');_,nid=np.unique(key,axis=0,return_inverse=True);nid=nid.reshape(-1);t3=nid.reshape(-1,3);lab=np.arange(nid.max()+1)
while 1:
    m=lab[t3].min(1);n=lab.copy()
    for k in range(3): np.minimum.at(n,t3[:,k],m)
    n=n[n]
    if (n==lab).all(): break
    lab=n
g=lab[nid];od=np.argsort(g,kind='stable');cut_=np.flatnonzero(np.diff(g[od]))+1;NW=4.5/2048;cnt=0
for ix in np.split(od,cut_):
    p=uv[ix];c=p.mean(0);q=p-c;w,v=np.linalg.eigh(q.T@q+np.eye(2)*1e-18)
    for k in (0,1):
        d=v[:,k];h=q@d;e=h.max()-h.min()
        if e<NW: f=NW/max(e,1e-6);q=q+np.outer(h*(f-1),d);cnt+=k==0
    uv[ix]=q+c
uvl.foreach_set('uv',uv.astype('f').reshape(-1));print('LM islands',len(cut_)+1,'widened',cnt)
bpy.ops.object.mode_set(mode='EDIT');bpy.ops.uv.select_all(action='SELECT');bpy.ops.uv.pack_islands(rotate=True,rotate_method='CARDINAL',scale=True,margin_method='FRACTION',margin=.0012,shape_method='AABB');bpy.ops.object.mode_set(mode='OBJECT')
bpy.ops.wm.save_as_mainfile(filepath=D+'room.blend')
