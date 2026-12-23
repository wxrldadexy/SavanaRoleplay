(() => {
  "use strict";
  const $ = id => document.getElementById(id);
  const catalog = window.SAVANA_ANIMS;
  const categories = ["Günlük", "Jestler", "Dans", "Dinlenme"];
  const walks = ["Normal (GTA)", "Rahat", "Kendinden emin", "Sokak yürüyüşü", "Yavaş / yaşlı", "Ağır", "Dinamik"];
  const pairs = ["Tokalaş", "Sarıl", "El çak"];
  let bridge, data, tab = 0, cat = 0, page = 0, target = -1, closed = false, busy = false, timeout, searchTimer, readyTimer;
  const localSize = 8;
  const localFilter = () => {
    const q = $("search").value.trim().toLocaleLowerCase("tr-TR");
    return catalog.filter(r => !data.unavailable.includes(r.id) && (tab === 3 ? data.fav.includes(r.id) : r.cat === cat) &&
      (!q || (r.name.toLocaleLowerCase("tr-TR") + " " + r.lib.toLowerCase() + " " + r.clip.toLowerCase()).includes(q)));
  };
  function button(label, onClick, cls = "") {
    const b = document.createElement("button"); b.type = "button"; b.textContent = label; b.className = cls; b.onclick = onClick; return b;
  }
  function notice(message) { $("notice").textContent = String(message || ""); $("notice").hidden = !message; }
  function wait() { busy = true; clearTimeout(timeout); timeout = setTimeout(() => { busy = false; if (!closed) { notice("Yanıt bekleniyor, liste yenileniyor."); bridge.emit("savana:ready", 1); } }, 1200); }
  function action(a, id = 0, arg = 0) {
    if (!data || closed || busy) return;
    wait(); bridge.emit("savana:animaction", a, id, arg, data.rev);
  }
  function nativeSearch(n) {
    if (!data || !data.test || closed || busy) return;
    const q = $("search").value.trim().replace(/[^a-z0-9_]/ig, "").slice(0, 32);
    wait(); bridge.emit("savana:animsearch", n, data.rev, q);
  }
  function row(label, onPlay, fav, onFav) {
    const wrap = document.createElement("div"); wrap.className = "row";
    const b = button("", onPlay, "play");
    const arrow = document.createElement("span"); arrow.textContent = "▶";
    const title = document.createElement("span"); title.textContent = label;
    b.append(arrow, title); wrap.append(b);
    if (onFav) { const star = button(fav ? "★" : "☆", onFav, "star" + (fav ? " on" : "")); star.setAttribute("aria-label", fav ? "Favoriden çıkar" : "Favoriye ekle"); wrap.append(star); }
    $("list").append(wrap);
  }
  function render() {
    if (!data || closed) return;
    const tabs = ["Hareketler", "Yürüyüş", "Etkileşim", "Favoriler"]; if (data.test) tabs.push("Test");
    $("tabs").replaceChildren(...tabs.map((t, i) => button(t, () => { if (busy) return; tab = i; page = 0; $("search").value = ""; notice(""); render(); if (i === 2) action(6); if (i === 4) nativeSearch(0); }, tab === i ? "on" : "")));
    $("categories").replaceChildren(...(tab === 0 ? categories.map((c, i) => button(c, () => { cat = i; page = 0; render(); }, cat === i ? "on" : "")) : []));
    $("filters").hidden = tab === 1 || tab === 2;
    $("search").placeholder = tab === 4 ? "Kütüphane / klip ara..." : "Animasyon ara...";
    $("list").replaceChildren(); $("extra").replaceChildren(); $("extra").hidden = true;
    let total = 0, size = localSize;
    if (tab === 1) {
      $("extra").hidden = false; $("extra").textContent = "Seçilen stil karakterine kaydedilir. Yavaş yürüyüş tuşunu basılı tutarak ileri yürü.";
      walks.forEach((w, i) => row(w + (data.walk === i ? " ✓" : ""), () => action(3, i)));
    } else if (tab === 2) {
      $("extra").hidden = false;
      const label = document.createElement("div"); label.textContent = "Yakındaki bir oyuncuyu seç. Etkileşim yalnızca kabul ederse başlar.";
      const select = document.createElement("select"); select.setAttribute("aria-label","Yakındaki oyuncu");
      const placeholder = document.createElement("option"); placeholder.value = "-1"; placeholder.textContent = "Oyuncu seç"; select.append(placeholder);
      for (const [id, name] of data.near) { const o = document.createElement("option"); o.value = String(id); o.textContent = name.replace(/_/g, " ") + " (" + id + ")"; select.append(o); }
      if (!data.near.some(p => p[0] === target)) target = -1;
      select.value = String(target); select.onchange = () => { target = Number(select.value); render(); };
      $("extra").append(label, select, button("Yakındakileri yenile", () => action(6)));
      pairs.forEach((p, i) => row(p, () => { if (target < 0) return notice("Önce yakındaki bir oyuncuyu seç."); action(4, target, i); }));
    } else if (tab === 4 && data.test) {
      size = 16; total = data.total; page = data.page;
      data.native.forEach(([id, lib, clip]) => row(lib + " / " + clip, () => action(7, id)));
    } else {
      const list = localFilter(); total = list.length;
      page = Math.min(page, Math.max(0, Math.ceil(total / size) - 1));
      list.slice(page * size, (page + 1) * size).forEach(r => row(r.name, () => action(1, r.id), data.fav.includes(r.id), () => action(2, r.id)));
    }
    if (!$("list").children.length) { const e = document.createElement("div"); e.className = "empty"; e.textContent = tab === 3 ? "Henüz favori animasyon yok." : "Sonuç bulunamadı."; $("list").append(e); }
    const pages = Math.max(1, Math.ceil(total / size));
    $("pages").hidden = (tab === 1 || tab === 2 || pages === 1);
    $("page").textContent = (page + 1) + " / " + pages;
    $("prev").disabled = page <= 0; $("next").disabled = page + 1 >= pages;
  }
  function snapshot(raw) {
    if (closed) return;
    let incoming; try { incoming = JSON.parse(raw); } catch (_) { return; }
    if (!incoming || !Number.isInteger(incoming.rev) || !Array.isArray(incoming.fav) || !Array.isArray(incoming.unavailable) || !Array.isArray(incoming.near) || !Array.isArray(incoming.native)) return;
    if (data && incoming.rev < data.rev) return;
    const first = !data; data = incoming; busy = false; clearTimeout(timeout); clearInterval(readyTimer);
    if (first && data.test) { tab = 4; $("title").textContent = "Animasyon testi"; }
    $("panel").hidden = false; render();
  }
  function close() { if (closed || !bridge) return; closed = true; clearTimeout(timeout); clearTimeout(searchTimer); clearInterval(readyTimer); $("panel").hidden = true; bridge.emit("savana:close",1); }
  $("close").onclick = close; $("stop").onclick = () => action(5);
  $("search").oninput = () => { page = 0; if (tab === 4) { clearTimeout(searchTimer); searchTimer=setTimeout(() => nativeSearch(0), 350); } else render(); };
  $("prev").onclick = () => { if (busy || page <= 0) return; if (tab === 4) nativeSearch(page - 1); else { page--; render(); } };
  $("next").onclick = () => { if (busy || $("next").disabled) return; if (tab === 4) nativeSearch(page + 1); else { page++; render(); } };
  document.addEventListener("keydown", e => { if (e.key === "Escape") { e.preventDefault(); close(); } });
  document.addEventListener("contextmenu", e => e.preventDefault(), true);
  function ready() {
    if (closed || data || !window.cef || typeof window.cef.on !== "function" || typeof window.cef.emit !== "function") return;
    if (!bridge) { bridge=window.cef; bridge.on("savana:anim",snapshot); bridge.on("savana:animnotice", notice); bridge.on("cef:escape_menu", open => { if(open) close(); }); }
    bridge.emit("savana:ready",1);
  }
  readyTimer=setInterval(ready,1000); ready();
})();
