"use strict";
// Empty document acknowledges navigation; no player data or background timers.
(function ready(){if(window.cef&&typeof window.cef.emit==="function"){window.cef.emit("savana:poolready",1);return}setTimeout(ready,100)})();
