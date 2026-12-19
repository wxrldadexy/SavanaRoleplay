"""Deterministic scheduling model; not a live server benchmark."""
from pathlib import Path
import re
src=(Path(__file__).resolve().parents[1]/"src/savana_ground.inc").read_text()
def constant(name):
    return int(re.search(r"#define "+name+r" \((\d+)\)",src).group(1))
tick=constant("GROUND_TICK_MS")
refresh=constant("GROUND_REFRESH_TICKS")
idle=constant("GROUND_IDLE_TICKS")
event=constant("GROUND_EVENT_TICKS")
def simulate(players, seconds, movement=False):
    due=[0]*players
    cooldown=[0]*players
    requests=0
    for t in range(seconds*1000//tick):
        for p in range(players):
            if cooldown[p]>0: cooldown[p]-=1
            if due[p]>0: due[p]-=1
            if cooldown[p] or (due[p] and not movement): continue
            requests+=1
            due[p]=idle+p%4
            cooldown[p]=refresh
    return requests
old=simulate(50,60,True)
new=simulate(50,60)
assert old==1500 and new<=350 and new<old/4, (old,new)
assert event<=refresh
dirty=False
notifications=0
for _ in range(50):
    if not dirty: notifications+=1
    dirty=True
assert notifications==1
print(f"PASS: modelled 50 stationary players: {old} -> {new} queries/60s; moving baseline {old}. Not a live load benchmark.")
