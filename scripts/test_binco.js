"use strict";
const assert = require("node:assert/strict"), fs = require("node:fs"), vm = require("node:vm");
const read = file => fs.readFileSync("cef/savana/" + file, "utf8");
const html = read("binco.html");
assert.match(html, /ui_guard\.css/);
assert.match(html, /ui_guard\.js/);
assert.match(html, /gallery-orbit\.js/);
assert.doesNotMatch(html, /https?:\/\//);

function ui() {
  const nodes = new Map(), events = {}, hooks = {}, sent = [], timers = new Map();
  let index = 0;
  function element() {
    const attributes = {};
    return {
      children: [], disabled: false, hidden: false, listeners: {},
      addEventListener(k, fn) { this.listeners[k] = fn; },
      setAttribute(k, v) { attributes[k] = v; },
      getAttribute(k) { return attributes[k]; },
      appendChild(el) { this.children.push(el); },
      set textContent(value) { this.children.length = 0; this.text = value; },
      get textContent() { return this.text; },
      scrollIntoView() {},
      click() { if (!this.disabled) this.onclick({detail:1}); },
      classList: { add() {}, remove() {} },
      setPointerCapture(id) { this.pointer = id; },
      hasPointerCapture(id) { return this.pointer === id; },
      releasePointerCapture() { this.pointer = null; }
    };
  }
  for (const match of html.matchAll(/<[^>]*\bid="([^"]+)"[^>]*>/g)) {
    const el = element();
    el.hidden = /\bhidden\b/.test(match[0]);
    nodes.set(match[1], el);
  }
  const get = id => nodes.get(id);
  const cef = {on: (key, fn) => {events[key] = fn;}, emit: (...args) => sent.push(args)};
  const timeout = (fn, delay) => {timers.set(++index, {fn, delay}); return index;};
  const clear = id => timers.delete(id);
  const context = vm.createContext({
    document:{getElementById:get, createElement:element, addEventListener:(k, fn) => { hooks[k] = fn; }},
    window:{cef}, setInterval:timeout, setTimeout:timeout, clearTimeout:clear, clearInterval:clear
  });
  for (const file of ["gallery-orbit.js", "binco.js"]) vm.runInContext(read(file), context);
  const flush = delay => {
    for (const [key, t] of [...timers]) if (t.delay === delay) { timers.delete(key); t.fn(); }
  };
  const snapshot = patch => events["savana:binco"](JSON.stringify({
    rev:1, home:0, cash:300, bank:9000, category:0, selected:20, items:[[20,250,1,1],[21,250,0,0]], ...patch
  }));
  return {sent, get, events, hooks, flush, snapshot};
}
{
  const session = ui();
  const catalog = Array.from({length:110}, (_, i) => [i+100, 0]);
  session.snapshot({items:catalog, price:250, worn:100, selected:100});
  assert.equal(session.get("list").children.length, 110);
  session.get("list").children[109].click();
  assert.deepEqual(session.sent.at(-1), ["savana:bincoaction",2,0,209,1]);
  session.snapshot({rev:2, items:[[0,0],[21,1]], price:250, worn:21, selected:0});
  session.get("primary").click();
  assert.deepEqual(session.sent.at(-1), ["savana:bincoaction",3,0,0,2]);
  session.snapshot({rev:3, home:1, items:[[0,1],[21,1],[25,0]], price:250, worn:0, selected:0});
  assert.equal(session.get("list").children.length, 2);
  assert(session.get("primary").disabled);
}
const {sent, get, events, hooks, flush, snapshot} = ui();
const row = i => get("list").children[i];
const last = (...args) => assert.deepEqual(sent.at(-1), args);
assert.deepEqual(sent, [["savana:ready",1]]);
for (const bad of ["{", "null", '{"items":[]}']) events["savana:binco"](bad);
assert.equal(get("panel").hidden, true);
snapshot();
assert.equal(get("panel").hidden, false);
assert.equal(row(0).getAttribute("aria-pressed"), "true");
assert(get("primary").disabled && get("payment").hidden);
const orbit = get("orbit").listeners;
const pointer = x => ({pointerId:3,isPrimary:true,button:0,buttons:1,clientX:x,preventDefault(){}});
orbit.pointerdown(pointer(50)); orbit.pointermove(pointer(150)); orbit.pointermove(pointer(250));
assert.equal(sent.length, 1);
flush(48); last("savana:bincoorbit",295,1);
orbit.pointerup(pointer(250));

row(1).click();
get("cat3").click();
last("savana:bincoaction",2,0,21,1);
snapshot({rev:2,selected:21});
assert.equal(get("payment").hidden, false);
get("primary").click(); get("primary").click();
last("savana:bincoaction",3,0,21,2);
assert.equal(sent.filter(a => a[1] === 3 && a[0] === "savana:bincoaction").length, 1);
flush(4500); last("savana:ready",1); // Never repeat payment on timeout.
snapshot({rev:3,cash:100,selected:21});
assert(get("primary").disabled);
get("bank").click();
get("primary").click();
last("savana:bincoaction",4,0,21,3);
events["savana:notice"]("İşlem başarısız");
assert.equal(get("notice").textContent, "İşlem başarısız");
get("cat1").click(); last("savana:bincoaction",1,1,0,3);

const hat = {category:1,selected:18939,items:[[18939,100,1,0]]};
snapshot({...hat,rev:4}); snapshot({rev:2}); // Late response must not revert the selection.
assert.equal(get("payment").hidden, true);
get("primary").click(); last("savana:bincoaction",5,1,18939,4);
hat.items[0][3] = 1;
for (const [id, action] of [["reset",8],["primary",6],["edit",7]]) {
  const rev = 15 + sent.length;
  snapshot({...hat,rev});
  assert.equal(get("fit").hidden, false);
  get(id).click(); last("savana:bincoaction",action,1,18939,rev);
}
let suppressed = false;
hooks.contextmenu({preventDefault(){suppressed = true;}});
assert(suppressed);
hooks.keydown({key:"Escape",preventDefault(){}});
events["cef:escape_menu"](1); get("close").click(); flush(4500);
last("savana:close",1);
assert.equal(sent.filter(a => a[0] === "savana:close").length, 1);

const wardrobe = ui();
wardrobe.snapshot({home:1});
assert.equal(wardrobe.get("list").children.length, 1);
assert(wardrobe.get("payment").hidden);
wardrobe.snapshot({home:1,rev:2,category:4,selected:0,items:[]});
assert(wardrobe.get("controls").hidden && !wardrobe.get("empty").hidden);
wardrobe.get("cat5").click();
assert.deepEqual(wardrobe.sent.at(-1), ["savana:bincoaction",1,5,0,2]);
console.log("PASS: Binco preview, orbit, cash/bank purchase, retry without double payment, wardrobe, accessories and ESC.");

// Exercise the actual stylesheet in Chrome/Edge without a driver, a web server or a CEF client.
function browserLayout(page) {
  try {
    for (const [w, h] of [[640,480], [800,600], [1280,720], [1920,1080]]) {
      const frame = document.createElement("iframe");
      frame.width = w;
      frame.height = h;
      document.body.appendChild(frame);
      const doc = frame.contentDocument;
      doc.open();
      doc.write(page);
      doc.close();
      const el = id => doc.getElementById(id);
      const check = (ok, description) => { if (!ok) throw Error(w + "x" + h + " " + description); };
      const render = state => {
        frame.contentWindow.events["savana:binco"](JSON.stringify({cash:2147483647,bank:2147483647,...state}));
        const bounds = el("panel").getBoundingClientRect();
        check(bounds.left > w / 2 && bounds.right <= w && bounds.top >= 0 && bounds.bottom <= h, "panel");
        check(state.home ? el("orbit").hidden : (!el("orbit").hidden && doc.elementFromPoint(w / 2,h / 2) === el("orbit")), "orbit visibility");
        for (const n of doc.querySelectorAll("main,button,section,header,footer")) {
          check(n.scrollWidth <= n.clientWidth + 1 && n.scrollHeight <= n.clientHeight + 1,
            "overflow " + (n.id || n.textContent.trim()));
        }
        for (const n of doc.querySelectorAll("nav button")) check(n.clientHeight > 30, "category");
      };
      const items = Array.from({length:30}, (_,i) => [i+1,450,0,0]);
      render({rev:1,home:0,category:0,selected:30,items});
      check(el("list").clientHeight >= 90 && el("list").scrollTop > 0 && !el("payment").hidden, "shop");
      render({rev:2,home:1,category:3,selected:18911,items:[[18911,300,1,1],[19036,400,1,0]]});
      check(!el("fit").hidden && el("payment").hidden, "fit");
      render({rev:3,home:1,category:4,selected:0,items:[]});
      check(!el("empty").hidden && el("controls").hidden, "wardrobe");
      frame.remove();
    }
    document.body.textContent = "BINCO_LAYOUT_PASS";
  } catch (error) {
    document.body.textContent = String(error);
  }
}

if (process.argv.includes("--layout")) {
  const os = require("node:os"), path = require("node:path"), {pathToFileURL} = require("node:url");
  const {spawnSync} = require("node:child_process");
  const browser = [process.env.CHROME_BIN,
    ...[process.env.ProgramFiles, process.env["ProgramFiles(x86)"]].filter(Boolean).flatMap(dir =>
      [path.join(dir,"Google/Chrome/Application/chrome.exe"), path.join(dir,"Microsoft/Edge/Application/msedge.exe")]),
    "/usr/bin/google-chrome", "/usr/bin/chromium"
  ].find(file => file && fs.existsSync(file));
  assert(browser, "Set CHROME_BIN to an installed Chrome or Edge executable.");
  const page = html.replace(/<link rel="stylesheet" href="([^"]+)">/g, (_,file) => "<style>" + read(file) + "</style>")
    .replace(/<script src="([^"]+)"><\/script>/g, (_,file) => "<script>" + read(file) + "</script>")
    .replace("<body>", '<body><script>window.events={};window.cef={on:(k,f)=>events[k]=f,emit:()=>{}}</script>');
  const fixture = `<!doctype html><meta charset="utf-8"><meta http-equiv="Content-Security-Policy"
    content="default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; frame-src 'self'">
    <body><script>(${browserLayout})(${JSON.stringify(page).replace(/</g,"\\u003c")})</script>`;
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), "binco-"));
  try {
    const file = path.join(dir, "layout.html");
    fs.writeFileSync(file, fixture);
    const result = spawnSync(browser, ["--headless","--disable-gpu","--disable-background-networking",
      "--no-first-run","--no-default-browser-check","--user-data-dir=" + path.join(dir,"profile"),
      "--dump-dom",pathToFileURL(file).href], {encoding:"utf8",timeout:30000});
    if (result.error) throw result.error;
    assert.equal(result.status, 0, result.stderr);
    assert.match(result.stdout, /<body>BINCO_LAYOUT_PASS<\/body>/);
    console.log("PASS: Binco shop, accessories and empty wardrobe at 640x480 through 1920x1080.");
  } finally {
    fs.rmSync(dir, {recursive:true,force:true,maxRetries:3});
  }
}

