import bpy,math,os,sys
from mathutils import Vector,Matrix
D=os.path.dirname(os.path.abspath(__file__))+'/';O=D+'../romfs/'
bpy.ops.wm.read_factory_settings(use_empty=True);S=bpy.context.scene
def M(n,c,r,m=0,tex=None,sc=(1,1,1),bump=0,emit=0):
    x=bpy.data.materials.new(n);x.use_nodes=True;t=x.node_tree;b=t.nodes['Principled BSDF'];b.inputs['Base Color'].default_value=(*c,1);b.inputs['Roughness'].default_value=r;b.inputs['Metallic'].default_value=m
    if bump:
        no=t.nodes.new('ShaderNodeTexNoise');no.inputs['Scale'].default_value=1;tc=t.nodes.new('ShaderNodeTexCoord');mp=t.nodes.new('ShaderNodeMapping');mp.inputs['Scale'].default_value=sc;bu=t.nodes.new('ShaderNodeBump');bu.inputs['Strength'].default_value=bump
        t.links.new(tc.outputs['Object'],mp.inputs[0]);t.links.new(mp.outputs[0],no.inputs['Vector']);t.links.new(no.outputs[0],bu.inputs['Height']);t.links.new(bu.outputs[0],b.inputs['Normal'])
    if tex: i=t.nodes.new('ShaderNodeTexImage');i.image=bpy.data.images.load(D+tex);i.projection='BOX';tc=t.nodes.new('ShaderNodeTexCoord');mp=t.nodes.new('ShaderNodeMapping');mp.inputs['Scale'].default_value=sc;t.links.new(tc.outputs['Object'],mp.inputs[0]);t.links.new(mp.outputs[0],i.inputs[0]);t.links.new(i.outputs[0],b.inputs['Base Color'])
    return x
body=M('body',(.055,.075,.13),.42,.55,sc=(60,60,60),bump=.12);blk=M('blk',(.012,.012,.014),.35);wood=M('wood',(1,1,1),.35,0,'tex/dark_wood.jpg',(.25,.25,.25));al=M('al',(.75,.77,.8),.28,1,sc=(2,90,2),bump=.1);ink=M('ink',(.8,.84,.9),.6);gold=M('gold',(.9,.66,.28),.3,1);btn=M('btn',(.23,.25,.3),.5);key=M('key',(.88,.86,.8),.22);kb=M('kb',(.02,.02,.022),.25);red=M('red',(.7,.09,.12),.4)
W=lambda x,y,z=0:Vector(((x-640)/100,(360-y)/100,z))
def box(x,y,w,h,z0,z1,m,b=.03):
    bpy.ops.mesh.primitive_cube_add(size=1);o=bpy.context.object;o.dimensions=(w/100,h/100,z1-z0);bpy.ops.object.transform_apply(location=False,scale=True);o.location=W(x+w/2,y+h/2,(z0+z1)/2);q=o.modifiers.new('b','BEVEL');q.width=b;q.segments=3;o.data.materials.append(m);return o
def cyl(x,y,r,z0,z1,m,n=48,r2=None):
    bpy.ops.mesh.primitive_cone_add(vertices=n,radius1=r/100,radius2=(r2 or r)/100,depth=z1-z0);o=bpy.context.object;o.location=W(x,y,(z0+z1)/2);q=o.modifiers.new('b','BEVEL');q.width=.02;q.segments=2;o.data.materials.append(m)
    for p in o.data.polygons: p.use_smooth=len(p.vertices)==4
    return o
F={}
def txt(s,x,y,sz,m=ink,f='BalsamiqSans-Bold.ttf',al='CENTER'):
    c=bpy.data.curves.new('t','FONT');c.body=s;F.setdefault(f,bpy.data.fonts.load(D+'../fonts/'+f));c.font=F[f];c.size=sz/100;c.align_x=al;c.extrude=.002;o=bpy.data.objects.new('t',c);S.collection.objects.link(o);o.location=W(x,y,.012);c.materials.append(m);return o
KN=[(170,215),(170,425)];TG=[(1010+(i%2)*130,190+(i//2)*105) for i in range(6)];PG=[(400+i*96,452) for i in range(6)]
def knob(x,y,r,rot):
    p=bpy.data.objects.new('p',None);S.collection.objects.link(p);p.location=W(x,y,0);a=[cyl(x,y,r,.0,.10,blk),cyl(x,y,r*.86,.08,.52,blk,48,r*.76),cyl(x,y,r*.70,.50,.56,al)]
    for i in range(28):
        t=i/28*2*math.pi;a.append(box(x+math.cos(t)*r*.84-3,y+math.sin(t)*r*.84-3,6,6,.08,.42,blk,.012))
    a.append(box(x-2.5,y-r*.78,5,r*.5,.5,.575,red if 0 else ink,.006))
    bpy.context.view_layer.update()
    for o in a: o.parent=p;o.matrix_parent_inverse=p.matrix_world.inverted()
    p.rotation_euler=(0,0,rot);return p
def lights():
    def A(l,r,e,s,c=(1,1,1)): d=bpy.data.lights.new('a','AREA');d.energy=e;d.size=s;d.color=c;o=bpy.data.objects.new('a',d);o.location=l;o.rotation_euler=(-Vector(l)).to_track_quat('-Z','Y').to_euler();S.collection.objects.link(o)
    A((-5,6,7),0,900,3,(1,.96,.9));A((7,2,6),0,260,5,(.75,.85,1));A((0,-7,5),0,160,6)
    w=bpy.data.worlds.new('W');S.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(.25,.28,.34,1)
    c=bpy.data.cameras.new('c');c.type='ORTHO';c.ortho_scale=12.8;o=bpy.data.objects.new('c',c);o.location=(0,0,12);S.collection.objects.link(o);S.camera=o;return o
S.render.engine='CYCLES';p=bpy.context.preferences.addons['cycles'].preferences;p.compute_device_type='NONE';S.cycles.device='CPU';S.cycles.samples=64;S.cycles.use_denoising=True;S.view_settings.view_transform='AgX';S.view_settings.look='AgX - Medium High Contrast';S.render.resolution_x=1280;S.render.resolution_y=720;cam=lights()
if 'strip' in sys.argv:
    k=knob(640,360,64,0);S.render.film_transparent=True;cam.data.ortho_scale=1.8;S.render.resolution_x=S.render.resolution_y=192;S.cycles.samples=48;S.render.image_settings.color_mode='RGBA'
    for i in range(21): k.rotation_euler=(0,0,math.radians(135-i*13.5));S.render.filepath=f'{D}strip/{i:02d}.png';bpy.ops.render.render(write_still=True)
else:
    box(-20,-20,1320,760,-.3,0,body,.01);box(-30,-20,66,760,-.2,.55,wood,.08);box(1244,-20,66,760,-.2,.55,wood,.08)
    for x,y in((62,26),(1218,26),(62,560),(1218,560)): cyl(x,y,10,0,.05,al,24);box(x-8,y-1.5,16,3,.05,.056,blk,.001)
    txt('HTT',120,72,54,red,'DelaGothicOne-Regular.ttf');txt('TEA TIME WORKSTATION',190,64,24,ink,al='LEFT');box(190,74,262,2,.0,.01,gold,.001)
    box(352,100,576,312,-.02,.14,blk,.05);box(372,118,536,276,.1,.16,kb,.02)
    for x,y in KN:
        cyl(x,y,82,0,.03,blk,64)   # labels are drawn by synth.inc in the chosen language
        for i in range(11): t=math.radians(135-i*27);box(x-math.sin(t)*94-2,y-math.cos(t)*94-2,4,4,0,.02,ink,.001)
    box(285,110,2,400,0,.012,gold,.001);box(955,110,2,400,0,.012,gold,.001)
    for x,y in TG: box(x-46,y-26,92,46,0,.16,btn,.03);box(x-38,y-19,20,8,.15,.17,blk,.002)
    for x,y in PG: box(x-40,y-14,80,30,0,.14,btn,.03);box(x-8,y-9,16,5,.13,.15,blk,.001)
    box(36,574,1208,200,-.1,.05,blk,.02);n=22;w=1200/n
    for i in range(n): box(40+i*w+1,584,w-2,160,0,.28,key,.03)
    for i in range(n-1):
        if i%7 not in (2,6): box(40+(i+1)*w-15,580,30,84,.2,.52,kb,.04)
    S.render.image_settings.file_format='JPEG';S.render.image_settings.quality=95;S.render.filepath=O+'vst.jpg';bpy.ops.render.render(write_still=True)
