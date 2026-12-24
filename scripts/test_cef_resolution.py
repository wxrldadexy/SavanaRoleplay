"""Exercise every Savana CEF view in actual responsive Chromium viewports.

Game events are intentionally not mocked: the fixture tests rendered layout, not Pawn,
CEF input focus, or the real 3D preview camera.
"""
from pathlib import Path
import json
import os
import re
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
ui = root / "cef/savana"
pages = sorted(p.stem for p in ui.glob("*.html") if p.stem not in ("menu-idle", "radial"))
assert (ui / "menu-idle.html").is_file() and "menu-idle.js" in (ui / "menu-idle.html").read_text(encoding="utf-8")
expected = "admin anim bank beta binco buyback city document economy faction gallery help hospital house hud index lockpick market mdt news phone service vehicle".split()
assert pages == expected, (pages, expected)
matrix = [(640,480),(800,600),(1024,768),(1280,1024),(1280,720),
          (1366,768),(1600,900),(1920,1080),(1920,1200),(2560,1440),
          (3440,1440),(3840,2160),(5120,1440)]
fixtures = {}
for name in pages:
    html = (ui / f"{name}.html").read_text(encoding="utf-8")
    layout_name = 'vehicle' if name == 'buyback' else name
    assert f'data-cef-view="{layout_name}"' in html, name
    assert 'href="ui_resolution.css"' in html and 'src="ui_resolution.js"' in html
    html = re.sub(r'<link\s+rel="stylesheet"\s+href="([^"]+)"\s*/?>',
                  lambda m: '<style>' + (ui / m.group(1)).read_text(encoding="utf-8") + '</style>', html)
    html = re.sub(r'<script\b[^>]*>.*?</script>', '', html, flags=re.S|re.I)
    html = html.replace('</body>', '<script>' + (ui / "ui_resolution.js").read_text(encoding="utf-8") + '</script></body>')
    fixtures[name] = html
print(f"PASS: all {len(pages)} CEF pages include the shared stylesheet and responsive resize handler.")

candidates = [shutil.which(n) for n in ("chromium","google-chrome","chrome","msedge")]
for key in ("ProgramFiles","ProgramFiles(x86)","LOCALAPPDATA"):
    if os.environ.get(key):
        candidates += [str(Path(os.environ[key]) / vendor) for vendor in
                       ("Google/Chrome/Application/chrome.exe","Microsoft/Edge/Application/msedge.exe")]
browser = next((str(p) for p in candidates if p and Path(p).is_file()
                and not (p == "/usr/bin/chromium" and not Path("/usr/lib/chromium/chromium").exists())), None)
if not browser:
    print("SKIP: Chromium not installed; actual viewport geometry requires the browser test.")
    raise SystemExit(0)

harness = r"""
(async () => {
 const fixtures=FIXTURES, matrix=MATRIX, failures=[];
 let count=0, controls=0;
 const check=(ok,message)=>{if(!ok)throw Error(message)};
 const inside=(r,w,h)=>r.width>0&&r.height>0&&r.left>=-2&&r.top>=-2&&r.right<=w+2&&r.bottom<=h+2;
 function show(doc,id){const el=doc.getElementById(id);if(el)el.hidden=false;return el}
 function fill(doc,id,n,clazz){
   const el=doc.getElementById(id);if(!el)return;
   for(let i=0;i<n;i++){const b=doc.createElement('button');b.className=clazz||'';b.textContent='Öğe '+(i+1);el.append(b)}
 }
 function prepare(doc,name,variant){
   const main=doc.querySelector('main');if(main)main.hidden=false;
   if(name==='index'){
     fill(doc,'slots',20,'slot');fill(doc,'document-list',5,'slot');fill(doc,'key-list',5,'slot');
     if(variant==='storage'){main.classList.add('has-storage');show(doc,'storage-panel');fill(doc,'storage-slots',20,'slot')}
   }
   if(name==='market'){fill(doc,'categories',5);fill(doc,'products',12,'product');fill(doc,'cart',8)}
   if(name==='gallery'){fill(doc,'categories',4);fill(doc,'models',8,'model');fill(doc,'colors',6,'swatch')}
   if(name==='binco'){fill(doc,'list',20);show(doc,'controls');show(doc,'payment')}
   if(name==='anim'){fill(doc,'list',12)}
   if(name==='admin'){fill(doc,'players',12)}
   if(name==='document'){show(doc,'tabs');show(doc,'identity')}
   if(name==='economy'){show(doc,variant==='business'?'business':'jobs');if(variant==='business'){show(doc,'customer');show(doc,'purchase')}}
   if(name==='beta'){show(doc,'workshop')}
   if(name==='service'){show(doc,'weapon')}
   if(name==='hospital'){
     for(const id of variant==='duty'?['stop','depot']:['start']){const b=show(doc,id);b.disabled=false;}
     doc.getElementById('notice').hidden=true;
   }
   if(name==='phone'&&variant==='default'){
     show(doc,'home-line');doc.getElementById('home-number').textContent='5284106';
   }
   if(name==='phone'&&variant!=='default'){
     doc.getElementById('home').hidden=true;show(doc,'app');show(doc,variant==='messages-closed'?'messages':variant);
     main.classList.add('app-open');
     if(variant==='gps')show(doc,'gps-active');
     if(variant==='messages')doc.getElementById('message-new').open=true;
     if(variant==='messages-closed'){const form=doc.getElementById('new-thread');check(form.getClientRects().length===0,'closed composer remains in layout')}
   }
   if(name==='hud'){for(const id of ['hud','vehicle-hud','call-banner','taximeter'])show(doc,id)}
 }
 const variants={index:['default','storage'],phone:['default','settings','gps','messages','messages-closed','thread','bank','taxi'],economy:['default','business'],hospital:['default','duty']};
 for(const [w,h] of matrix){
   for(const name of Object.keys(fixtures)){
     for(const variant of variants[name]||['default']){
       const frame=document.createElement('iframe');
       frame.style.cssText='position:absolute;left:0;top:0;border:0;width:'+w+'px;height:'+h+'px';
       try{
         await new Promise((resolve,reject)=>{frame.onload=resolve;frame.onerror=reject;frame.srcdoc=fixtures[name];document.body.append(frame)});
         const win=frame.contentWindow,doc=frame.contentDocument;
         check(win.innerWidth===w&&win.innerHeight===h,'incorrect viewport');
         prepare(doc,name,variant);
         const density=parseFloat(doc.documentElement.style.getPropertyValue('--sv-density'));
         check(Math.abs(density-Math.max(1,Math.min(2.5,w/1920,h/1080)))<.001,'incorrect scale');
         check(win.innerWidth-doc.documentElement.clientWidth<=1,'visible root vertical scrollbar');
         for(const el of doc.querySelectorAll('*')){
           const st=win.getComputedStyle(el);
           if(st.display==='none')continue;
           const borderX=(parseFloat(st.borderLeftWidth)||0)+(parseFloat(st.borderRightWidth)||0);
           const borderY=(parseFloat(st.borderTopWidth)||0)+(parseFloat(st.borderBottomWidth)||0);
           if(['auto','scroll'].includes(st.overflowY)&&el.scrollHeight>el.clientHeight+1)
             check(el.offsetWidth-el.clientWidth-borderX<=1,'visible vertical scrollbar '+el.id+' '+(el.className||el.tagName));
           if(['auto','scroll'].includes(st.overflowX)&&el.scrollWidth>el.clientWidth+1)
             check(el.offsetHeight-el.clientHeight-borderY<=1,'visible horizontal scrollbar '+el.id+' '+(el.className||el.tagName));
         }
         const panels=name==='hud'?Array.from(doc.querySelectorAll('#hud,#vehicle-hud,#call-banner,#taximeter')):[doc.querySelector('main')];
         for(const panel of panels){
           const r=panel.getBoundingClientRect();
           check(inside(r,w,h),'panel outside viewport '+panel.id+' '+JSON.stringify({l:r.left,t:r.top,r:r.right,b:r.bottom}));
         }
         if(name==='gallery')check(doc.getElementById('orbit').getBoundingClientRect().width>=95,'3D preview too narrow');
         if(name==='binco')check(inside(doc.getElementById('orbit').getBoundingClientRect(),w,h),'orbit no longer fits viewport');
         if(name==='hud')check(win.getComputedStyle(doc.body).pointerEvents==='none','HUD captures input');
         // Static controls remain reachable by scrolling. Ignore dummy dynamic rows and hidden modes.
         const main=doc.querySelector('main');
         if(main){
           const targets=Array.from(main.querySelectorAll('button[id],button[data-app],input[id],select[id],textarea[id]')).filter(e=>!e.disabled&&e.getClientRects().length);
           for(const e of targets){
             e.scrollIntoView({block:'nearest',inline:'nearest'});
             const r=e.getBoundingClientRect(),x=(r.left+r.right)/2,y=(r.top+r.bottom)/2;
             check(r.width>0&&r.height>0&&x>=-1&&x<=w+1&&y>=-1&&y<=h+1,'unreachable control '+e.id);
             for(let a=e.parentElement;a&&a!==doc.body;a=a.parentElement){
               const style=win.getComputedStyle(a), ar=a.getBoundingClientRect();
               if (['hidden','clip','auto','scroll'].includes(style.overflowY))
                 check(y>=ar.top-3&&y<=ar.bottom+3,'clipped control '+e.id);
               if(['hidden','clip','auto','scroll'].includes(style.overflowX))
                 check(x>=ar.left-3&&x<=ar.right+3,'clipped control '+e.id);
             }
             controls++;
           }
         }
         count++;
       }catch(e){failures.push(name+'/'+variant+' '+w+'x'+h+': '+String(e.message||e))}
       finally{frame.remove()}
     }
   }
 }
 const result={count,controls,failures};
 document.body.innerHTML='';
 const output=document.createElement('pre');output.id='result';output.textContent=JSON.stringify(result);document.body.append(output);
})().catch(e=>{document.body.textContent='FATAL: '+e.message});
"""
harness = harness.replace("FIXTURES", json.dumps(fixtures,ensure_ascii=True).replace("<","\\u003c")).replace("MATRIX",json.dumps(matrix))
with tempfile.TemporaryDirectory(prefix="savana-resolution-") as directory:
    path = Path(directory) / "test.html"
    path.write_text('<!doctype html><meta charset="utf-8"><body><script>'+harness+'</script></body>',encoding="utf-8")
    cmd=[browser,"--headless=new","--disable-gpu","--disable-background-networking","--no-first-run",
         "--no-default-browser-check","--force-prefers-reduced-motion",
         f"--user-data-dir={Path(directory)/'profile'}","--window-size=1600,1000",
         "--virtual-time-budget=45000","--dump-dom",path.as_uri()]
    proc=subprocess.run(cmd,capture_output=True,encoding="utf-8",errors="replace",timeout=130)
    match=re.search(r'<pre id="result">(.*?)</pre>',proc.stdout,re.S)
    if not match:
        raise RuntimeError("No Chromium geometry result: "+proc.stdout[-500:]+" "+proc.stderr[-500:])
    import html as html_module
    report=json.loads(html_module.unescape(match.group(1)))
    for failure in report["failures"]: print("FAIL:",failure)
    assert not report["failures"], f'{len(report["failures"])} viewport failures'
    print(f'PASS: {report["count"]} real Chromium view/resolution cases, {report["controls"]} reachable controls.')
