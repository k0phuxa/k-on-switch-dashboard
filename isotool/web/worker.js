// Everything is computed here, in a browser worker. Nothing is sent anywhere.
const say=(t,p)=>postMessage({t:'step',s:t,p});
self.onmessage=async({data:q})=>{
  try{
    const url=(b,t='text/javascript')=>URL.createObjectURL(new Blob([b],{type:t}));
    const F=q.files,H='https://local.invalid/';
    self.fetch=async u=>{const n=String(u.url||u).split('/').pop();if(!F[n])throw new Error('missing part '+n);return new Response(F[n],{headers:{'Content-Type':n.endsWith('.wasm')?'application/wasm':'application/octet-stream'}});};
    self.importScripts=()=>{throw new TypeError('no');};   // Chrome does not start a module worker from file://, but import() inside a classic one works; Pyodide tells them apart by importScripts
    say('Getting the tools ready',2);
    const {loadPyodide}=await import(url(F['pyodide.mjs']));
    const mk=(await import(url(F['pyodide.asm.mjs']))).default;
    const codec=await (await import(url(F['codec.mjs']))).default();
    const py=await loadPyodide({indexURL:H,packageBaseUrl:H,lockFileContents:new TextDecoder().decode(F['lock.json']),createPyodideModule:mk,stdout:()=>{},stderr:s=>console.warn(s)});
    for(const n in F)if(n.endsWith('.whl'))py.unpackArchive(F[n],'whl');
    py.FS.mkdir('/iso');py.FS.mount(py.FS.filesystems.WORKERFS,{files:[q.iso]},'/iso');
    py.FS.writeFile('/base.zip',F['base.zip']);
    const buf=a=>{const p=codec._malloc(a.length);if(!p)throw new Error('out of memory');codec.HEAPU8.set(a,p);return p;};
    py.registerJsModule('knative',{
      layla(d,us){const a=buf(d),o=codec._malloc(us),r=codec._layla(a,d.length,o,us),b=codec.HEAPU8.slice(o,o+us);codec._free(a);codec._free(o);if(r)throw new Error('a file in the image is damaged');return b;},
      song(x,y){const a=buf(x),b=buf(y),n=codec._song(a,x.length,b,y.length);codec._free(a);codec._free(b);if(n<=0)throw new Error('a song cannot be read ('+n+')');const o=codec._song_out();return codec.HEAPU8.slice(o,o+n);},
      bgm(x,db){const a=buf(x),n=codec._bgm(a,x.length,db);codec._free(a);if(n<=0)throw new Error('a tune cannot be read ('+n+')');const o=codec._song_out();return codec.HEAPU8.slice(o,o+n);},
      stick(bin,tex,g,name,y,p,r,z){const n=buf(new TextEncoder().encode(name+'\0')),a=buf(bin),t=buf(tex),e=codec._stick(a,bin.length,t,tex.length,g,n,y,p,r,z);[a,t,n].forEach(q=>codec._free(q));if(e)throw new Error('sticker '+name+' '+e);const w=codec._stick_w(),h=codec._stick_h(),o=codec._stick_out();return{w,h,b:codec.HEAPU8.slice(o,o+w*h*4)};},
      say});
    py.globals.set('ISO','/iso/'+q.iso.name);py.globals.set('LOGO',!!q.logo);
    const r=await py.runPythonAsync(new TextDecoder().decode(F['run.py']));
    if(r)return postMessage({t:'bad',s:r});
    const z=py.FS.readFile('/out.zip');postMessage({t:'done',z:z.buffer},[z.buffer]);
  }catch(e){console.error(e);postMessage({t:'err',s:String(e&&e.message||e)});}
};
