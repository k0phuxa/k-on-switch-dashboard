import bpy,sys,os,json,struct,numpy as np,time
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))+'/');import light
from mathutils import Vector
D=light.D;O=light.D+'../romfs/';a=sys.argv[sys.argv.index('--')+1:]
bpy.ops.wm.open_mainfile(filepath=D+'room.blend');R=bpy.data.objects['ROOM'];me=R.data;S=bpy.context.scene
if 'mesh' in a:
    n=len(me.polygons);L=n*3;vi=np.empty(L,'i');me.loops.foreach_get('vertex_index',vi);co=np.empty(len(me.vertices)*3,'f');me.vertices.foreach_get('co',co);co=co.reshape(-1,3)[vi]
    no=np.empty(L*3,'f');me.corner_normals.foreach_get('vector',no);no=no.reshape(-1,3);uv=[]
    for k in ('UV','LM'): u=np.empty(L*2,'f');me.uv_layers[k].data.foreach_get('uv',u);uv.append(u.reshape(-1,2))
    mi=np.empty(n,'i');me.polygons.foreach_get('material_index',mi);oi=np.empty(n,'i');me.attributes['oid'].data.foreach_get('value',oi)
    V=np.concatenate([co,no,uv[0],uv[1]],1).astype('<f4');mats=[dict(name=m.name,tex=m['tex'],col=list(m['col']),rough=m['rough'],metal=m['metal'],emit=m['emit']) for m in me.materials];gr=[];vs=[];ix=[];vc=0;ic=0
    for m in range(len(mats)):
        for o in np.unique(oi[mi==m]):
            f=np.where((mi==m)&(oi==o))[0];t=V.reshape(-1,3,10)[f].reshape(-1,10);u,inv=np.unique(np.round(t,5),axis=0,return_inverse=True);inv=inv.reshape(-1);p=u[:,:3];vs.append(u);ix.append(inv+vc);gr.append((m,int(o),ic,len(inv),*p.min(0),*p.max(0)));vc+=len(u);ic+=len(inv)
    vs=np.concatenate(vs).astype('<f4');ix=np.concatenate(ix).astype('<u4')
    with open(O+'room.bin','wb') as h:
        h.write(struct.pack('<4sIIII',b'ROOM',len(mats),len(gr),len(vs),len(ix)))
        for m in mats: t=os.path.basename(m['tex']).encode();h.write(struct.pack('<64s6f',t,*m['col'],m['rough'],m['metal'],m['emit']))
        for g in gr: h.write(struct.pack('<IIII6f',*g))
        h.write(vs.tobytes());h.write(ix.tobytes())
    print('MESH',len(vs),len(ix)//3,len(gr));tl=sorted({m['tex'] for m in mats if m['tex']});open(D+'texlist.txt','w').write('\n'.join(tl))
S.render.engine='CYCLES';p=bpy.context.preferences.addons['cycles'].preferences;

S.cycles.device='CPU';S.cycles.max_bounces=6;S.cycles.diffuse_bounces=5
for t in [x for x in a if x in('day','eve','night')]:
    t0=time.time();light.setup(t);N=int(next((x[1:] for x in a if x[0]=='n' and x[1:].isdigit()),2048))
    if 'env' in a:
        c=bpy.data.cameras.new('e');c.type='PANO'
        try: c.panorama_type='EQUIRECTANGULAR'
        except Exception: c.cycles.panorama_type='EQUIRECTANGULAR'
        co=bpy.data.objects.new('e',c);S.collection.objects.link(co);co.location=(-.6,-.9,1.5);co.rotation_euler=(1.5707963,0,0);S.camera=co;S.cycles.samples=64;S.cycles.use_denoising=True;S.view_settings.view_transform='Standard';S.view_settings.exposure=-1;S.render.resolution_x=1024;S.render.resolution_y=512;S.render.resolution_percentage=100;S.render.image_settings.file_format='JPEG';S.render.filepath=O+f'env_{t}.jpg';bpy.ops.render.render(write_still=True);print('ENV',t,time.time()-t0,flush=True)
    if 'lm' in a:
        im=bpy.data.images.new('LM'+t,N,N,float_buffer=True)
        for m in me.materials:
            nt=m.node_tree;q=nt.nodes.get('BAKE') or nt.nodes.new('ShaderNodeTexImage');q.name='BAKE';q.image=im;nt.nodes.active=q
        bpy.ops.object.select_all(action='DESELECT');R.select_set(True);bpy.context.view_layer.objects.active=R;me.uv_layers['LM'].active=True;S.cycles.samples=int(next((x[1:] for x in a if x[0]=='s' and x[1:].isdigit()),256));S.cycles.use_denoising=False;S.render.bake.margin_type='EXTEND'
        S.cycles.device='CPU'
        bpy.ops.object.bake(type='DIFFUSE',pass_filter={'DIRECT','INDIRECT'},margin=max(3,N//205),margin_type='EXTEND',use_clear=True,uv_layer='LM')
        x=np.empty(N*N*4,'f');im.pixels.foreach_get(x);x=x.reshape(N,N,4);assert x[...,:3].max()>0;np.save(D+f'lm_{t}.npy',x[...,:3].astype('f2'));print('LM',t,x[...,:3].astype('f8').mean(),time.time()-t0,flush=True);S.cycles.device='CPU'
