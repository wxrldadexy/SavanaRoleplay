from pathlib import Path
import re
r=Path(__file__).resolve().parents[1]
m=(r/'src/savana_hospital_models.inc').read_text()
h=(r/'src/savana_hospital.inc').read_text()
i=(r/'src/savana_hospital_interactions.inc').read_text()
rows=re.findall(r'^    \{(\d+),[^\n]+\}',m,re.M)
assert len(rows)==715 and rows.count('1997')==13
assert m.count('SetPlayerObjectMaterial(')==636 and m.count('HospitalSign(playerid,')==17
for label in ['Bölüm A','Bölüm B','Bölüm C','Soyunma Odası','Ameliyathane','Yoğun Bakım']:
    assert label in m
assert 'RPChatTurkish(converted)' in m and '"Arial"' in m
assert 'HospitalDepotTransfer' in h and 'gEmsKit[playerid][item]' in h
assert 'hospital_doors' in i and 'HospitalDoorBarrier' in i and 'HospitalBedOwner' in i
assert '$installedSchema -gt 52' in (r/'local-test/LocalTest.ps1').read_text()
assert '1256.1700' in (r/'src/savana_medical.inc').read_text()
print('PASS: Pillbox props, localized signs, depot, door persistence and 13 beds.')
