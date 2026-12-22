"""Validate the imported Savana phone editor layout and optional live Chromium geometry."""
from html.parser import HTMLParser
from pathlib import Path
import json
import os
import re
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
ui = root / "cef/savana"
layout = json.loads((root / "docs/savana-mobile-layout.json").read_text(encoding="utf-8"))
html = (ui / "phone.html").read_text(encoding="utf-8")
base_css = (ui / "phone.css").read_text(encoding="utf-8")
custom = (ui / "phone-custom.css").read_text(encoding="utf-8")
assert layout["schema"] == "savana-phone-layout" and layout["version"] == 1
assert html.index('href="phone.css"') < html.index('href="phone-custom.css"')
assert "overflow-y:auto" in base_css
assert "#phone #gps-active" in custom
assert "#phone #settings > div:nth-of-type" not in custom
css_files = re.findall(r'<link rel="stylesheet" href="([^"]+)">', html)
complete_css = "\n".join((ui / name).read_text(encoding="utf-8") for name in css_files)
assert 'html[data-cef-view="phone"] #phone{--np-action:#67cabb' in complete_css
assert 'html[data-cef-view="phone"] #phone.light{--np-action:#007d73' in complete_css
assert '#phone:not(.app-open):not(.phone-off) .screen{background:var(--np-wall)' in complete_css
assert 'url("wall-turkuaz.webp")' not in complete_css
assert 'id="performance-mode"' not in html

class DOM(HTMLParser):
    void = {"input", "meta", "link", "img", "hr", "br", "source", "area", "wbr"}
    def __init__(self):
        super().__init__()
        self.stack = []
        self.ids = {}
    def handle_starttag(self, tag, attrs):
        attrs = dict(attrs)
        item = {"tag": tag, "attrs": attrs, "children": []}
        if self.stack:
            self.stack[-1]["children"].append(item)
        if attrs.get("id"):
            assert attrs["id"] not in self.ids
            self.ids[attrs["id"]] = item
        if tag not in self.void:
            self.stack.append(item)
    def handle_startendtag(self, tag, attrs):
        self.handle_starttag(tag, attrs)
        if tag not in self.void:
            self.handle_endtag(tag)
    def handle_endtag(self, tag):
        for i in range(len(self.stack)-1, -1, -1):
            if self.stack[i]["tag"] == tag:
                del self.stack[i:]
                break

dom = DOM()
dom.feed(html)
settings = dom.ids["settings"]
rows = [node for node in settings["children"] if node["tag"] == "div" and node["attrs"].get("class") == "setting"]
assert any(row["attrs"].get("id")=="settings-identity" for row in rows)
assert "settings-performance" not in dom.ids
for item in ["settings-avatar","settings-line","airplane","silent","theme","wall-open","wall-0","wall-1","wall-2","power-off"]:
    assert item in dom.ids, item
bank = dom.ids["bank"]
stage = next(c for c in bank["children"] if c["attrs"].get("class") == "bank-stage")
assert any(c["attrs"].get("id")=="bills" for c in stage["children"])
nav = next(c for c in bank["children"] if c["attrs"].get("class") == "bank-tabs")
assert [c["attrs"].get("for") for c in nav["children"]] == ["bank-view-home","bank-view-transfer","bank-view-history","bank-view-bills"]
assert "bank-view-bills" in dom.ids
print("PASS: settings with a separate wallpaper page, embedded continuous wallpapers, teal light/dark palette, stable four-tab banking.")

# Run real desktop/compact viewport geometry if Chromium is installed on the build host.
candidates = [shutil.which("chromium"), shutil.which("google-chrome"), shutil.which("chrome"), shutil.which("msedge")]
for key in ("ProgramFiles", "ProgramFiles(x86)", "LOCALAPPDATA"):
    if os.environ.get(key):
        candidates.extend([str(Path(os.environ[key]) / vendor) for vendor in ("Google/Chrome/Application/chrome.exe", "Microsoft/Edge/Application/msedge.exe")])
browser = next((str(p) for p in candidates if p and Path(p).is_file() and not (p == "/usr/bin/chromium" and not Path("/usr/lib/chromium/chromium").exists())), None)
if browser is None:
    print("SKIP: Chromium not installed; layout geometry still requires a browser/game test.")
    raise SystemExit(0)

script = """
(() => {
 const el=id=>document.getElementById(id);
 const check=(ok,message)=>{if(!ok)throw Error(message)};
 const view=id=>{
   el('phone').classList.add('app-open');el('home').hidden=true;el('app').hidden=false;el('off').hidden=true;
   for(const node of document.querySelectorAll('.sub'))node.hidden=node.id!==id;
 };
 const accessible=(pane,button)=>{
   pane.scrollTop=0;pane.scrollLeft=0;button.scrollIntoView({block:'center',inline:'nearest'});
   const a=pane.getBoundingClientRect(),b=button.getBoundingClientRect();
   check(b.top>=a.top-2&&b.bottom<=a.bottom+2,'unreachable control '+button.id);
   const hit=document.elementFromPoint((b.left+b.right)/2,(b.top+b.bottom)/2);
   check(hit===button||button.contains(hit),'obscured '+button.id);
 };
 try {
   for(const id of ['calls','contacts','messages','bank','settings','taxi','gps','vehicles','sales','twitter','photos','thread']){
     view(id);el('phone').classList.toggle('thread-open',id==='thread');el('thread-call').hidden=id!=='thread';el('title').textContent='Savana Bank';
     const header=el('title').parentElement.getBoundingClientRect(),title=el('title').getBoundingClientRect();
     check(Math.abs((header.left+header.right-title.left-title.right)/2)<1.5,'title not centered '+id);
   }
   el('phone').classList.remove('thread-open');el('thread-call').hidden=true;
   view('settings');el('number').textContent='5284106';el('active-line').textContent='Aktif';
   el('silent').textContent='Kapalı';el('theme').textContent='Koyu';el('wall').textContent='Gece';
   for(const id of ['settings-avatar','wall-open','power-off'])accessible(el('settings'),el(id));
   el('settings').classList.add('wallpaper-detail-open');el('settings-wall').hidden=false;el('wall-open').hidden=true;
   for(const id of ['wall-0','wall-1','wall-2'])accessible(el('settings'),el(id));
   for(const id of ['wall-0','wall-1','wall-2'])check(getComputedStyle(el(id).querySelector('i')).backgroundImage.startsWith('url("data:image/webp;base64,'),'wallpaper missing '+id);
   el('settings').classList.remove('wallpaper-detail-open');el('settings-wall').hidden=true;el('wall-open').hidden=false;
   accessible(el('settings'),el('power-off'));
   view('bank');el('bank-view-bills').checked=true;const bankNav=el('bank').querySelector('.bank-tabs');check(getComputedStyle(el('bills')).display!=='none','bills absent');check(bankNav.getBoundingClientRect().height>0,'bank nav hidden');
   view('gps');el('gps-active').hidden=false;el('gps-active-label').textContent='Aktif hedef #2344';
   accessible(el('gps'),el('gps-stop'));
   document.body.setAttribute('data-layout-result','PASS');
 } catch(error){document.body.setAttribute('data-layout-result','FAIL');document.body.setAttribute('data-layout-error',error.message)}
})();
"""
fixture = re.sub(r'<link rel="stylesheet" href="[^"]+">', '', html)
fixture = re.sub(r'<script src="[^"]+"(?: defer)?>\s*</script>', '', fixture)
fixture = fixture.replace('</head>', '<style>' + complete_css + '\n#phone{animation:none!important;transform:none!important} *{transition:none!important}</style></head>')
fixture = fixture.replace('</body>', '<script>' + script + '</script></body>')
with tempfile.TemporaryDirectory(prefix="savana-layout-") as directory:
    target = Path(directory) / "layout.html"
    target.write_text(fixture, encoding="utf-8")
    for w,h in [(1920,1080),(1024,600)]:
        profile = str(Path(directory) / f"profile-{w}")
        cmd = [browser, "--headless=new", "--disable-gpu", "--disable-background-networking",
               "--no-first-run", "--no-default-browser-check", f"--user-data-dir={profile}",
               f"--window-size={w},{h}", "--virtual-time-budget=1000", "--dump-dom", target.as_uri()]
        run = subprocess.run(cmd, capture_output=True, timeout=35, encoding="utf-8", errors="replace")
        match = re.search(r'<body[^>]*data-layout-result="([^"]+)"', run.stdout)
        if not match:
            raise RuntimeError("Chromium did not return geometry result: " + run.stderr[-1000:])
        assert match.group(1) == "PASS", re.search(r'data-layout-error="([^"]*)"',run.stdout).group(1)
        print(f"PASS: real Chromium {w}x{h}, settings power and GPS cancellation reachable.")
