import sys,os,zipfile,traceback
from pyodide.ffi import to_js
import knative
zipfile.ZipFile('/base.zip').extractall('/base');sys.path.insert(0,'/base/src')
import maker as M,lz4.block,json
J=lambda b:to_js(bytes(b))
class N:
    layla=staticmethod(lambda d,us:knative.layla(J(d),us).to_bytes())
    song=staticmethod(lambda a,b:knative.song(J(a),J(b)).to_bytes())
    bgm=staticmethod(lambda a,db:knative.bgm(J(a),db).to_bytes())
    _t={}
    @staticmethod
    def stick(b,t,g,n,y,p,r,z):
        o=knative.stick(J(b),J(t),g,n,y,p,r,z);return o.w,o.h,o.b.to_bytes()
def main():
    R='/base/romfs';knative.say('Opening the image',6);M.setup('/base/src',ISO,R,N)
    for (n,f),p in zip(M.STEPS,(8,18,28,36,42,45,51,54,57)):knative.say(n,p);f()
    knative.say('Concert songs',64);M.songs(N)
    for i,t in enumerate(M.TUNES):knative.say('Background music',72+i);M.tune(t)
    if os.path.exists(R+'/chibi/motstat.json'):os.remove(R+'/chibi/motstat.json')
    D=json.load(open('/base/src/need.json'));miss=[n for n in D['need'] if not os.path.exists(R+'/'+n)]
    if miss:raise M.Bad('Not found in the image: '+', '.join(miss[:5]))
    for d,_,F in os.walk(R):
        for f in F:
            r=os.path.relpath(d+'/'+f,R)
            if r not in D['all']:os.remove(d+'/'+f)
    knative.say('Putting the room together',84);c=lambda b:lz4.block.compress(b,mode='high_compression',compression=12,store_size=False)
    M.pak('/base/src/base.pak',D['order'],R,R+'/room.pak',c);os.makedirs('/base/sd/slaunch/keion',exist_ok=True);M.romfs(R,'/base/sd/slaunch/keion/room.romfs')
    knative.say('Packing',95)
    with zipfile.ZipFile('/out.zip','w',zipfile.ZIP_STORED) as z:
        for root in ['/base/sd']+(['/base/logo'] if LOGO else []):
            for d,_,F in os.walk(root):
                for f in sorted(F):z.write(d+'/'+f,os.path.relpath(d+'/'+f,root))
try:main();res=''
except M.Bad as e:res=str(e)
except MemoryError:res='The browser ran out of memory. Close other tabs and try again.'
except Exception as e:
    traceback.print_exc();res='The image opened, but its contents are not what was expected. Most likely the file is incomplete or it is another version of the game (the ordinary Japanese one is needed). Details: '+type(e).__name__+' '+str(e)[:120]
res
