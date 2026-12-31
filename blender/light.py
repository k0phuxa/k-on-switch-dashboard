import bpy,math,sys,os
from mathutils import Vector
D=os.path.dirname(os.path.abspath(__file__))+'/'
def setup(tod):
    S=bpy.context.scene
    for o in list(bpy.data.objects):
        if o.type=='LIGHT': bpy.data.objects.remove(o)
    w=bpy.data.worlds.get('W') or bpy.data.worlds.new('W');S.world=w;w.use_nodes=True
    bg=[n for n in w.node_tree.nodes if n.type=='BACKGROUND'][0];sky={'day':((.62,.78,1),2.6),'eve':((1,.62,.42),1.15),'night':((.10,.16,.38),.35)}[tod];bg.inputs[0].default_value=(*sky[0],1);bg.inputs[1].default_value=sky[1]
    def L(t,n,loc,rot,en,col,**k):
        d=bpy.data.lights.new(n,t);d.energy=en;d.color=col
        for a,b in k.items(): setattr(d,a,b)
        o=bpy.data.objects.new(n,d);o.location=loc;o.rotation_euler=rot;S.collection.objects.link(o);return o
    if tod!='night':
        v=Vector((1,.22,-.62) if tod=='day' else (1,.42,-.30));L('SUN','sun',(0,0,9),v.to_track_quat('-Z','Y').to_euler(),7 if tod=='day' else 6.5,(1,.95,.86) if tod=='day' else (1,.52,.22),angle=.02)
        for y in (-2.3,0,2.3): L('AREA','win',(-4.35,y,1.9),(0,-math.pi/2,0),100 if tod=='day' else 38,(.97,.96,.93) if tod=='day' else (1,.66,.45),shape='RECTANGLE',size=2.2,size_y=1.5)
    k={'day':20,'eve':44,'night':84}[tod]
    for x,y in ((-2.4,-1.2),(1.6,-1.2),(-2.4,1.4),(1.6,1.4)): L('POINT','lamp',(x,y,2.62),(0,0,0),k,(1,.78,.52),shadow_soft_size=.12)
    L('POINT','hall',(5.3,-2.54,2.1),(0,0,0),30,(1,.75,.45),shadow_soft_size=.1)
    if tod=='night': L('POINT','tank',(3.98,1.65,1.28),(0,0,0),7,(.45,.9,1),shadow_soft_size=.1)
    L('AREA','fill',(0,-2.5,3.3),(.5,0,0),{'day':85,'eve':34,'night':20}[tod],(1,.94,.84),size=4)
if __name__=='__main__':
    a=sys.argv[sys.argv.index('--')+1:]
    bpy.ops.wm.open_mainfile(filepath=D+'room.blend');S=bpy.context.scene;S.render.engine='CYCLES';p=bpy.context.preferences.addons['cycles'].preferences;p.compute_device_type='METAL';p.get_devices()
    for d in p.devices: d.use=d.type=='METAL'
    S.cycles.device='GPU';S.cycles.samples=40;S.cycles.use_denoising=True;S.render.resolution_x=960;S.render.resolution_y=540;S.view_settings.view_transform='AgX';setup(a[0])
    c=bpy.data.cameras.new('c');co=bpy.data.objects.new('c',c);S.collection.objects.link(co);S.camera=co
    for n,pos,tgt,f in [('table',(.6,-1.75,1.62),(.55,1.6,1.02),26),('stage',(-1.6,-1.1,1.6),(-2.55,2.6,.85),24),('sofa',(1.25,.55,1.55),(4.2,1.25,1.08),22),('door',(1.25,-1.95,1.5),(4.4,-1.80,1.22),24),('cup',(3.3,1.55,1.15),(3.35,3.5,.82),26),('wall',(-1,1.4,1.5),(-4.4,1.9,1.1),22),('all',(3.9,-3.7,2.5),(-1,1.2,.9),19)]:
        if len(a)>1 and n not in a[1:]: continue
        co.location=pos;co.rotation_euler=(Vector(tgt)-Vector(pos)).to_track_quat('-Z','Y').to_euler();c.lens=f;S.render.filepath=os.environ.get('RT','/tmp')+f'/rm_{a[0]}_{n}.jpg';S.render.image_settings.file_format='JPEG';bpy.ops.render.render(write_still=True)
