"use strict";
(() => {
  const $ = id => document.getElementById(id);
  const groups = ["Kıyafetler", "Şapkalar", "Gözlükler", "Maskeler", "Saatler", "Çantalar"];
  const names = {
    18939: "Ters şapka", 18965: "Bere", 19006: "Klasik gözlük", 19007: "Spor gözlük",
    18911: "Yüz bandanası", 19036: "Hokey maskesi", 19039: "Altın saat",
    19040: "Kol saati", 3026: "Sırt çantası"
  };
  const categories = groups.map((_, i) => $("cat" + i));
  const formatter = new Intl.NumberFormat("tr-TR");
  const money = n => "$" + formatter.format(n);
  const flag = n => n === 0 || n === 1;
  let bridge, data, pending = false, closed = false, payment = "cash";
  let actionTimer, readyTimer;
  const enabled = () => !!data && !pending && !closed;
  const orbit = createGalleryOrbit($("orbit"), enabled, angle => {
    if(!data.home)bridge.emit("savana:bincoorbit", angle, data.rev);
  });
  orbit.sync(0);

  function notice(message) {
    $("notice").textContent = message;
    $("notice").hidden = !message;
    $("hint").hidden = !!message;
  }
  function busy(value) {
    pending = value;
    clearTimeout(actionTimer);
    $("panel").setAttribute("aria-busy", String(value));
    for (const tab of categories) tab.disabled = value;
    for (const row of $("list").children) row.disabled = value;
    for (const id of ["cash", "bank", "edit", "reset"]) $(id).disabled = value;
    if (value) $("primary").disabled = true;
    else renderControls();
  }
  function send(action, category, model) {
    if (!enabled()) return;
    orbit.cancel();
    busy(true);
    notice("İşleniyor…");
    // A stalled request may already have committed. Ask only for a new snapshot.
    actionTimer = setTimeout(() => {
      if (!pending || closed) return;
      notice("Yanıt bekleniyor. ESC ile kapatabilirsin.");
      bridge.emit("savana:ready", 1);
    }, 4500);
    bridge.emit("savana:bincoaction", action, category, model, data.rev);
  }
  function renderControls() {
    if (!data) return;
    const row = data.items.find(item => item[0] === data.selected);
    const accessory = data.category !== 0;
    $("controls").hidden = !row;
    $("payment").hidden = true;
    $("fit").hidden = true;
    const button = $("primary");
    button.disabled = true;
    if (!row) return;
    const [model, price, owned, equipped] = row;
    let action;
    if (equipped) {
      $("fit").hidden = !accessory;
      button.textContent = accessory ? "Çıkar" : "Üzerinde";
      if (accessory) action = 6;
    } else if (owned) {
      action = 5;
      button.textContent = accessory ? "Tak" : "Giy";
    } else if (!data.home) {
      $("payment").hidden = false;
      for (const account of ["cash", "bank"]) {
        $(account).setAttribute("aria-pressed", String(account === payment));
        $(account + "-amount").textContent = money(data[account]);
      }
      if (data[payment] >= price) {
        action = payment === "cash" ? 3 : 4;
        button.textContent = (accessory ? "Satın al ve tak" : "Satın al ve giy") + " · " + money(price);
      } else button.textContent = payment === "cash" ? "Nakit yetersiz" : "Bakiye yetersiz";
    }
    button.disabled = !action || pending;
    button.onclick = event => {
      if (action && !button.disabled && !(event?.detail > 1)) send(action, data.category, model);
    };
  }
  function renderList(previous) {
    const list = $("list");
    const {category, items, selected, home} = data;
    $("brand").textContent = home ? "GARDIROP" : "BINCO";
    $("orbit").hidden=!!home;
    $("category").textContent = groups[category];
    $("count").textContent = items.length + " parça";
    $("empty").hidden = !!items.length;
    $("empty").textContent = home ? "Bu kategoride henüz bir parçan yok." : "Bu kategoride uygun ürün yok.";
    categories.forEach((button, i) => button.setAttribute("aria-pressed", String(category === i)));

    const changed = !previous || previous.category !== category ||
      previous.items.length !== items.length || items.some(([id], i) => previous.items[i][0] !== id);
    if (changed) {
      list.textContent = "";
      list.scrollTop = 0;
    }
    let focus;
    items.forEach(([id, price, owned, equipped], index) => {
      let row = list.children[index];
      if (!row) {
        row = document.createElement("button");
        row.className = "item";
        row.textContent = names[id] || "Stil " + String(id).padStart(3, "0");
        row.appendChild(document.createElement("span"));
        row.onclick = () => {
          if (data.category === category && id !== data.selected) send(2, category, id);
        };
        list.appendChild(row);
      }
      row.setAttribute("aria-pressed", String(id === selected));
      const state = row.children[0];
      state.className = equipped ? "equipped" : owned ? "owned" : "";
      state.textContent = equipped ? "Üzerinde" : owned ? "Gardıropta" : money(price);
      if (selected === id) focus = row;
    });
    $("panel").hidden = false;
    busy(false);
    // Restrict scrolling to the product list. Never move the game viewport.
    if (focus) focus.scrollIntoView({block:"nearest"});
  }
  function snapshot(raw) {
    if (closed) return;
    let next;
    try { next = JSON.parse(raw); } catch { return; }
    if (next?.category === 0 && Array.isArray(next.items) && Number.isInteger(next.price) && Number.isInteger(next.worn)) {
      next.items = next.items.map(row => Array.isArray(row) && row.length === 2
        ? [row[0], next.price, row[1], Number(row[0] === next.worn)] : null);
    }
    if (!next || !Number.isInteger(next.rev) || (data && next.rev < data.rev) ||
        !flag(next.home) || !Number.isInteger(next.category) || !groups[next.category] ||
        !Number.isInteger(next.selected) || !Number.isInteger(next.cash) || !Number.isInteger(next.bank) ||
        !Array.isArray(next.items) || !next.items.every(item =>
          Array.isArray(item) && Number.isInteger(item[0]) && (next.category ? item[0] > 0 : item[0] >= 0 && item[0] <= 311 && item[0] !== 74) &&
          Number.isInteger(item[1]) && item[1] >= 0 && flag(item[2]) && flag(item[3]))) return;
    if (next.home) next.items = next.items.filter(item => item[2]);
    const previous = data;
    data = next;
    clearInterval(readyTimer);
    notice("");
    renderList(previous);
  }
  function close() {
    if (!bridge || closed) return;
    closed = true;
    orbit.cancel();
    clearInterval(readyTimer);
    clearTimeout(actionTimer);
    bridge.emit("savana:close", 1);
  }
  categories.forEach((button, i) => {
    button.onclick = () => { if (enabled() && data.category !== i) send(1, i, 0); };
  });
  for (const account of ["cash", "bank"]) {
    $(account).onclick = () => {
      if (!enabled() || $("payment").hidden) return;
      payment = account;
      renderControls();
    };
  }
  for (const [id, action] of [["edit", 7], ["reset", 8]]) {
    $(id).onclick = () => {
      if (enabled() && !$("fit").hidden) send(action, data.category, data.selected);
    };
  }
  $("close").onclick = close;
  document.addEventListener("contextmenu", e => e.preventDefault(), true);
  document.addEventListener("keydown", e => {
    if (e.key === "Escape") { e.preventDefault(); close(); }
  });
  function handshake() {
    const cef = window.cef;
    if (closed || data || !cef || typeof cef.on !== "function" || typeof cef.emit !== "function") return;
    if (!bridge) {
      bridge = cef;
      bridge.on("savana:binco", snapshot);
      bridge.on("savana:notice", message => {
        if (closed) return;
        busy(false);
        notice(String(message));
      });
      bridge.on("cef:escape_menu", open => { if (open) close(); });
    }
    bridge.emit("savana:ready", 1);
  }
  readyTimer = setInterval(handshake, 1000);
  handshake();
})();

