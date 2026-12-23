"""Regression checks for the imported Pillbox map, not a GTA rendering test."""
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
m=(root/'src/savana_hospital_models.inc').read_text()
h=(root/'src/savana_hospital.inc').read_text()
gm=(root/'gamemodes/savana.pwn').read_text()
pos=(root/'src/savana_position.inc').read_text()
pack=(root/'scripts/pack_local.ps1').read_text()
local=(root/'local-test/LocalTest.ps1').read_text()
assert len(re.findall(r'^    \{\d+, [^\n]+\}',m,re.M))==715
assert m.count('SetPlayerObjectMaterial(')==636
assert m.count('SetPlayerObjectMaterialText(')==16
for label in ['A KOGUSU','B KOGUSU','D KOGUSU','ANA KORIDOR','Soyunma Odasi','Laboratuvar','Danisma','YOGUN BAKIM','Ameliyathane']:
    assert label in m, label
for old in ['WARD A','WARD B','WARD D','MAIN HALL','Locker Room','Laboratory','Reception','INTENSE CARE','Surgery','HOSPITAL_BASE_MODEL','svh_hospital.txd','AddSimpleModel(']:
    assert old not in m+h, old
assert 'HospitalBuildMap(playerid)' in h and 'HospitalEnsurePlayerMap(playerid)' in pos
assert 'HospitalResetMap(playerid,true)' in h
assert 'CreatePlayerObject(playerid' in m and 'DestroyPlayerObject(playerid' in m
assert 'hospital_map.enabled' in pack and 'assets/savana-hospital' not in pack
assert '$installedSchema -gt 51' in local
assert gm.index('if(DispatchKey(playerid))')<gm.index('if(HospitalInteract(playerid))')<gm.index('if(MedicalInteract(playerid))')
assert 'INSERT INTO hospital_points' in h and 'DELETE FROM hospital_points' in h
print('PASS: 715 props, 636 materials, 16 Turkish sign surfaces, player map lifecycle, schema 51 and EMS markers.')
