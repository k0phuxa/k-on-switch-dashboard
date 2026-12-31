import os,sys
src=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'vst.py')).read();i=src.index("if 'strip' in sys.argv:");exec(src[:i])
S.cycles.samples=56
ch=M('ch',(.62,.58,.50),.34,.85,sc=(1.2,140,2),bump=.10);dk=M('dk',(.03,.03,.034),.4);cas=M('cas',(.10,.10,.12),.35);lab=M('lab',(.93,.89,.78),.7);pink=M('pink',(.86,.32,.36),.6);cream=M('cream',(.96,.88,.66),.55,emit=0);kn=M('kn',(.80,.78,.72),.3,.6);inkd=M('inkd',(.08,.06,.05),.6);tape=M('tape',(.09,.05,.035),.18);clr=M('clr',(.55,.55,.57),.25)
if 'hub' in sys.argv:
    import bmesh
    S.render.film_transparent=True;cam.data.ortho_scale=1.0;S.render.resolution_x=S.render.resolution_y=160;S.render.image_settings.color_mode='RGBA'
    cyl(640,360,44,0,.12,lab,64);cyl(640,360,27,.10,.121,dk,48)
    for k in range(6):
        t=k*math.pi/3;o=box(640-5,360-31,10,14,.1,.16,lab,.01);o.location=Matrix.Rotation(t,4,'Z')@(o.location-W(640,360))+W(640,360);o.rotation_euler=(0,0,t)
    S.render.filepath=O+'hub.png';bpy.ops.render.render(write_still=True)
else:
    box(-20,-20,1320,760,-.3,0,ch,.01);box(-30,-20,58,760,-.2,.55,wood,.08);box(1252,-20,58,760,-.2,.55,wood,.08)
    for x,y in((56,26),(1224,26),(56,694),(1224,694)): cyl(x,y,9,0,.05,al,24);box(x-7,y-1.5,14,3,.05,.056,dk,.001)
    txt('HTT',118,74,50,red,'DelaGothicOne-Regular.ttf');txt('AFTER SCHOOL TAPE DECK',186,62,22,inkd,al='LEFT');box(186,74,300,2,0,.01,inkd,.001);txt('STEREO',1190,70,20,inkd,al='RIGHT')
    # cassette window
    box(60,104,500,332,-.02,.20,dk,.06);box(84,126,452,288,.18,.21,kb,.02);box(98,138,424,264,.20,.34,cas,.06);box(116,154,388,164,.33,.36,lab,.02);box(116,170,388,16,.355,.365,pink,.001);box(116,190,388,6,.355,.365,gold,.001)
    box(178,232,264,64,.355,.37,dk,.03)
    for x in(222,398): cyl(x,264,38,.36,.375,tape,48)
    box(268,244,84,40,.37,.376,tape,.01);box(170,340,280,62,.33,.40,cas,.04)
    for x in(200,260,360,420): cyl(x,378,8,.40,.402,kb,24)
    for x,y in((112,150),(508,150),(112,390),(508,390)): cyl(x,y,6,.34,.36,al,16)
    txt('A',140,222,24,inkd);bpy.context.object;[setattr(o,'location',(o.location.x,o.location.y,.375)) for o in bpy.data.objects if o.type=='FONT' and o.data.body=='A']
    # level meters
    for n,x in enumerate((610,930)):
        box(x,104,290,166,-.02,.16,dk,.05);box(x+14,118,262,138,.14,.17,cream,.01);c=(x+145,262)
        for i in range(11):
            t=math.radians(-48+i*9.6);r=118;m=red if i>7 else inkd;o=box(c[0]-1.5,c[1]-r-(12 if i%2==0 else 7),3,(12 if i%2==0 else 7),.17,.176,m,.001);p=W(*c);o.location=Matrix.Rotation(-t,4,'Z')@(o.location-p)+p;o.rotation_euler=(0,0,-t)
        for q,s in((x+145,'VU'),): o=txt(s,q,232,22,inkd);o.location.z=.18
        for s,a in(('-20',-48),('-5',-9),('0',29),('+3',48)): t=math.radians(a);o=txt(s,c[0]+math.sin(t)*141,c[1]-math.cos(t)*141+5,13,red if a>20 else inkd);o.location.z=.18
        cyl(c[0],256,13,.17,.24,dk,32);txt('L' if n==0 else 'R',x+30,300-12,17,inkd) if 0 else None
    box(610,290,610,344,-.02,.14,dk,.05);box(626,306,578,312,.12,.15,kb,.015)
    # keys
    for i in range(5):
        x=60+i*101;box(x,462,95,92,-.02,.05,dk,.02);box(x+4,466,87,84,.04,.30,kn,.05);cx=x+47;cy=506;z0,z1=.30,.306
        def tri(px,d,w=11):
            me=bpy.data.meshes.new('t');v=[W(px-d*w/2,cy-12,z1),W(px-d*w/2,cy+12,z1),W(px+d*w,cy,z1)];me.from_pydata([tuple(q) for q in v],[],[(0,1,2) if d<0 else (0,1,2)]);o=bpy.data.objects.new('t',me);S.collection.objects.link(o);me.materials.append(inkd)
        if i==0: tri(cx+4,-1);box(cx-14,cy-12,4,24,z0,z1,inkd,.001)
        if i==1: tri(cx-6,-1);tri(cx+12,-1)
        if i==2: tri(cx-10,1);box(cx+8,cy-12,5,24,z0,z1,inkd,.001);box(cx+17,cy-12,5,24,z0,z1,inkd,.001)
        if i==3: tri(cx-12,1);tri(cx+6,1)
        if i==4: tri(cx-4,1);box(cx+10,cy-12,4,24,z0,z1,inkd,.001)
    for x,s in((130,'REPEAT'),(310,'SHUFFLE'),(490,'BACKGROUND')): box(x-30,592,60,26,0,.12,dk,.03);cyl(x,605,6,.11,.13,red if 0 else M('ld'+s,(.12,.03,.02),.3),24)   # labels are drawn by music.inc in the chosen language
    S.render.image_settings.file_format='JPEG';S.render.image_settings.quality=95;S.render.filepath=O+'tape.jpg';bpy.ops.render.render(write_still=True)
