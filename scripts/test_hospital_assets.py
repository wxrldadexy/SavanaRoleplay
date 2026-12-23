from pathlib import Path
import re
r=Path(__file__).resolve().parents[1]
m=(r/'src/savana_hospital_models.inc').read_text(encoding='utf-8')
h=(r/'src/savana_hospital.inc').read_text(encoding='utf-8')
i=(r/'src/savana_hospital_interactions.inc').read_text(encoding='utf-8')
rows=re.findall(r'^    \{(\d+),[^\n]+\}',m,re.M)
assert len(rows)==715 and rows.count('1997')==13
assert m.count('SetPlayerObjectMaterial(')==636 and m.count('HospitalSign(playerid,')==17
for label in ['Bölüm A','Bölüm B','Bölüm C','Soyunma Odası','Ameliyathane','Yoğun Bakım']:
    assert label in m
assert 'RPChatTurkish(converted)' in m and '"Arial"' in m
assert 'HospitalDepotTransfer' in h and 'gEmsKit' not in h and 'INV_MEDBAG' in h and 'INV_PEPPER' in h
assert 'hospital_doors' in i and 'HospitalDoorBarrier' in i and 'HospitalBedOwner' in i
assert '$installedSchema -gt 54' in (r/'local-test/LocalTest.ps1').read_text()
assert '1256.1700' in (r/'src/savana_medical.inc').read_text()
assert '0xFFFFFFFF,0x00000000' in m and '0xFF24434B' not in m
assert 'HOSPITAL_POINT_COUNT (3)' in h and 'HOSPITAL_DEPOT' not in h
assert 'HOSPITAL_EXIT){pickup=0;label=0;return true;}' in h
assert all(c in h for c in ['1266.3938','-1291.5040','1061.1450','88.2589','/mdekle','/mdsil','-0.95'])
assert 'return PositionValid(x,y,z,a,0,0);' in h and '5-80 m' not in h
assert 'SavanaCefHospitalEvent' in h and 'HospitalMenuSnapshot' in h
game=(r/'gamemodes/savana.pwn').read_text()
assert 'KEY_CTRL_BACK)&&!(oldkeys & KEY_CTRL_BACK)&&HospitalKey' not in game
assert 'if(MedicalInteract(playerid))return 1;\n        if(HospitalKey(playerid))return 1;' in game
assert 'Yataktan kalkmak icin Y tusuna bas.' in i
dispatch=(r/'src/savana_dispatch.inc').read_text()
assert all(v in dispatch for v in ['/emstest','/pdtest','gDispatchTest[slot]','TEST - ','gDispatchPending[playerid][slot]=gDispatchNumber[slot]','!gDispatchTest[slot]'])
assert 'DELETE FROM hospital_points WHERE point_id IN (2,3)' in (r/'sql/053_hospital_unified.sql').read_text()
assert '053_hospital_unified.sql' in (r/'local-test/LocalTest.ps1').read_text()
assert 'savana:hospitalaction' in (r/'cef/savana/hospital.js').read_text()
assert 'sv_ems_depot.dff' not in (r/'scripts/build_hospital_markers.py').read_text()
print('PASS: Pillbox props, transparent Turkish signs, unified EMS point, Y beds/doors, safe test dispatch and migration.')
