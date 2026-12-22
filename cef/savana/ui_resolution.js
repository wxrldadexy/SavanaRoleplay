/* The game may change the CEF viewport without reopening a browser.
   Never resize the browser itself or change its input/bridge lifecycle. */
(function () {
    'use strict';
    var root = document.documentElement, pending = false, lastW = 0, lastH = 0;
    function fit() {
        pending = false;
        var w = window.innerWidth || root.clientWidth;
        var h = window.innerHeight || root.clientHeight;
        if (!w || !h || (w === lastW && h === lastH)) return;
        lastW = w; lastH = h;
        var scale = Math.max(1, Math.min(2.5, w / 1920, h / 1080));
        root.style.setProperty('--sv-density', String(scale));
        root.style.setProperty('--sv-fit-height', Math.floor((h - 32 * scale) / scale) + 'px');
        root.classList.toggle('sv-large', scale > 1.01);
    }
    function schedule() {
        if (pending) return;
        pending = true;
        window.requestAnimationFrame(fit);
    }
    fit();
    window.addEventListener('resize', schedule);
}());
