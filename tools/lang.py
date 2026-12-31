#!/usr/bin/env python3
"""Menu languages. The English strings in src/ are the keys, translations are flat JSON files in lang/.

  tools/lang.py check           compare every lang/*.json with the code (used by CI)
  tools/lang.py new de Deutsch  start a language: lang/de.json, every value still in English
  tools/lang.py todo de         list what is still missing or left in English
  tools/lang.py sync            add new keys to every language, drop the ones the code no longer uses
  tools/lang.py build           copy the languages to romfs/lang/ for the build
"""
import re,glob,sys,os,json,shutil
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SKIP={'plat_mac.cpp','plat_sys_mac.cpp','uitest.inc','dev.inc','sysdev.inc','prof.cpp','ser.h'}
# text that is not in tr() but is translated as a whole by text(): tables of names, hints and spoken lines
TOK=re.compile(r'//[^\n]*|/\*.*?\*/|"(?:[^"\\\n]|\\.)*"(?:\s*"(?:[^"\\\n]|\\.)*")*|\'(?:[^\'\\\n]|\\.)*\'',re.S)
def un(t):
    s=''.join(re.findall(r'"((?:[^"\\\n]|\\.)*)"',t));return re.sub(r'\\(x[0-9a-fA-F]+|.)',lambda m:{'n':'\n','"':'"','\\':'\\','t':'\t'}.get(m[1],m[0]),s)
def code():
    """all string literals of the menu, in the order of the files"""
    o={}
    for p in sorted(glob.glob(R+'/src/*')):
        f=os.path.basename(p)
        if f in SKIP or not f.endswith(('.cpp','.inc','.h')):continue
        s=open(p,encoding='utf8').read()
        for m in TOK.finditer(s):
            if m[0][0]=='"':o.setdefault(un(m[0]),[]).append((f,s[max(0,m.start()-3):m.start()]=='tr('))
    return o
def load(c):
    def pairs(L):
        d={}
        for k,v in L:
            if k in d:raise ValueError(f'{c}.json: the key {k!r} is there twice')
            d[k]=v
        return d
    return json.load(open(f'{R}/lang/{c}.json',encoding='utf8'),object_pairs_hook=pairs)
def save(c,d):
    with open(f'{R}/lang/{c}.json','w',encoding='utf8') as f:json.dump(d,f,ensure_ascii=False,indent=1);f.write('\n')
langs=lambda:sorted(os.path.basename(p)[:-5] for p in glob.glob(R+'/lang/*.json') if not p.endswith('keys.json'))
bare=lambda k:re.sub(r'##[a-z0-9]+$','',k)
def pct(s):return [m[1]+m[2] for m in re.finditer(r'%(?:%|[0-9.\-+ #]*([lhzjt]*)([a-zA-Z]))',s) if m[2]]
def keys():return json.load(open(R+'/lang/keys.json',encoding='utf8'))
def problems(c):
    d=load(c);K=keys();bad=[];warn=[]
    if not d.get('_language'):bad.append('no "_language" (the name shown in the menu)')
    if d.get('_plural') not in('two','three'):bad.append('"_plural" must be "two" (1 game, 2 games) or "three" (1, 2-4, 5+ as in Russian)')
    for k in K:
        v=d.get(k)
        if not v:warn.append(f'missing: {k!r}');continue
        if pct(k)!=pct(v):bad.append(f'different % placeholders: {k!r} -> {v!r}')
        if (bare(k)[:1]==' ',bare(k)[-1:]==' ')!=(v[:1]==' ',v[-1:]==' '):bad.append(f'spaces at the ends must match: {k!r} -> {v!r}')
        if '##' in v:bad.append(f'"##..." belongs only to the key: {k!r} -> {v!r}')
        if '\n' in v and '\n' not in k:bad.append(f'unexpected line break: {k!r}')
    bad+=[f'unknown key (typo or old): {k!r}' for k in d if k[0]!='_' and k not in K]
    return bad,warn
def main(a):
    if not a or a[0] not in('check','new','todo','sync','build'):print(__doc__);return 2
    if a[0]=='new':
        c,name=a[1],a[2]
        if os.path.exists(f'{R}/lang/{c}.json'):print('this language is there already');return 1
        save(c,{'_language':name,'_plural':'two',**{k:bare(k) for k in keys()}});print(f'lang/{c}.json: {len(keys())} strings to translate');return 0
    if a[0]=='todo':
        d=load(a[1]);t=[k for k in keys() if not d.get(k) or d[k]==bare(k)];[print(repr(k)) for k in t];print(len(t),'left',file=sys.stderr);return 0
    if a[0]=='sync':
        C=code();K=[k for k in keys() if k in C]
        K+=[k for k,u in C.items() if any(t for _,t in u) and k not in set(K)]
        with open(R+'/lang/keys.json','w',encoding='utf8') as f:json.dump(K,f,ensure_ascii=False,indent=1);f.write('\n')
        for c in langs():
            d=load(c);n={k:v for k,v in d.items() if k[0]=='_'};n.update({k:d[k] for k in K if k in d});save(c,n);print(c,len(n),'strings,',len([k for k in K if k not in d]),'to translate')
        return 0
    if a[0]=='build':
        o=R+'/romfs/lang';shutil.rmtree(o,ignore_errors=True);os.makedirs(o);I=[('en','English')]
        for c in langs():
            if problems(c)[0]:print(f'{c}: skipped, run tools/lang.py check');continue
            shutil.copy(f'{R}/lang/{c}.json',o);I.append((c,load(c)['_language']))
        open(o+'/index.txt','w',encoding='utf8').write(''.join(f'{c} {n}\n' for c,n in I));print('languages:',', '.join(c for c,_ in I));return 0
    r=0;C=code();old=[k for k in keys() if k not in C];new=[k for k,u in C.items() if any(t for _,t in u) and k not in set(keys())]
    if old or new:r=1;print('lang/keys.json is out of date, run tools/lang.py sync:',(old+new)[:10])
    for c in langs():
        b,w=problems(c);print(f'{c}: {len(b)} errors, {len(w)} missing');[print('  ',x) for x in b+w[:10]];r|=bool(b)
    return r
if __name__=='__main__':sys.exit(main(sys.argv[1:]))
