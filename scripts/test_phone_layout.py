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
assert layout["base"] == "savana-mobile-graphite-v0.40.5-preview"
assert layout["reference"] == {"width": 290, "height": 555, "unit": "px"}
assert len(layout["rules"]) == 7
assert html.index('href="phone.css"') < html.index('href="phone-custom.css"')
assert '#phone #settings::after' in custom and 'height: 140px;' in custom
assert 'overflow-y:auto' in base_css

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
rows = [node for node in settings["children"] if node["tag"] == "div"]
assert len(rows) == 6 and all(node["attrs"].get("class") == "setting" for node in rows)
for selector, props in layout["rules"].items():
    simple = re.fullmatch(r"#phone #([a-z-]+)", selector)
    multiple = re.fullmatch(r"#phone #settings > div:nth-of-type\(([1-5])\)", selector)
    assert simple or multiple, selector
    assert simple.group(1) in dom.ids if simple else int(multiple.group(1)) <= len(rows)
    match = re.search(re.escape(selector) + r"\s*\{([^}]+)\}", custom)
    assert match, selector
    assert f'translate: {props["x"]}px {props["y"]}px !important;' in match.group(1)
    assert f'transform: translate({props["x"]}px,{props["y"]}px) !important;' in custom
    if "height" in props:
        assert f'height: {props["height"]}px !important;' in match.group(1)
print("PASS: 7 editor-selected layers exist, exact positions and height preserved, legacy CEF fallback and stylesheet order.")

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
 const rules=RULES;
 const el=id=>document.getElementById(id);
 const check=(ok,message)=>{if(!ok)throw Error(message)};
 const view=id=>{
   el('home').hidden=true;el('app').hidden=false;el('off').hidden=true;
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
   view('settings');el('number').textContent='5284106';el('active-line').textContent='Aktif';
   el('silent').textContent='Kapalı';el('theme').textContent='Koyu';el('wall').textContent='Gece';
   for(const [selector,p] of Object.entries(rules)){
     const target=document.querySelector(selector);check(!!target,'missing '+selector);
     const t=getComputedStyle(target).translate.split(' ').map(parseFloat);
     check(t[0]===p.x&&(t[1]||0)===p.y,'position mismatch '+selector);
   }
   const row=document.querySelector('#phone #settings > div:nth-of-type(3)');
   check(Math.abs(row.getBoundingClientRect().height-46)<1,'height mismatch');
   accessible(el('settings'),el('power-off'));
   view('gps');el('gps-active').hidden=false;el('gps-active-label').textContent='Aktif hedef #2344';
   accessible(el('gps'),el('gps-stop'));
   document.body.setAttribute('data-layout-result','PASS');
 } catch(error){document.body.setAttribute('data-layout-result','FAIL');document.body.setAttribute('data-layout-error',error.message)}
})();
""".replace("RULES", json.dumps(layout["rules"], ensure_ascii=True))
fixture = re.sub(r'<link rel="stylesheet" href="[^"]+">', '', html)
fixture = re.sub(r'<script src="[^"]+"></script>', '', fixture)
fixture = fixture.replace('</head>', '<style>' + base_css + '\n' + custom + '</style></head>')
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
