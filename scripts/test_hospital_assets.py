"""Offline integrity checks; not a GTA client/runtime test."""
import json, struct, sys, math, collections, zipfile
from pathlib import Path
import build_hospital as b
ROOT=Path(__file__).resolve().parents[1];assets=ROOT/'assets/savana-hospital'
M=json.loads((assets/'manifest.json').read_text());boxes=json.loads((assets/'model_boxes.json').read_text());layout=json.loads((assets/'layout.json').read_text())
U=struct.unpack_from
def model_bytes(name):
    if (assets/name).is_file(): return (assets/name).read_bytes()
    with zipfile.ZipFile(assets/'models.zip') as z: return z.read(name)

def chunks(data):
    offset=0
    while offset<len(data):
        assert len(data)-offset>=12
        typ,size,version=U('<III',data,offset);assert version==b.RW and offset+12+size<=len(data)
        yield typ,data[offset+12:offset+12+size];offset+=12+size
    assert offset==len(data)
def first(data,t):return next(x for k,x in chunks(data) if k==t)
texdata=first(model_bytes('svh_hospital.txd'),22);count,device=U('<HH',first(texdata,1));texs=set()
for t,n in chunks(texdata):
    if t!=21:continue
    tex=first(n,1);plat,fil,name,mask,fmt,d3d,w,h,depth,mips,rt,flags=U('<II32s32sIIHH4B',tex)
    assert plat==9 and d3d==21 and depth==32;texs.add(name.split(b'\0')[0].decode());off=88
    for i in range(mips):
        size,=U('<I',tex,off);assert size==max(1,w>>i)*max(1,h>>i)*4;off+=4+size
    assert off==len(tex)
assert len(texs)==count
assert len(M)==13 and len({m['id'] for m in M})==13
for m in M:
    raw=model_bytes(m['name']+'.dff');root=first(raw,16);gl=first(root,26);geo=first(gl,15);data=first(geo,1)
    flags,nf,nv,targets=U('<4I',data);assert (nf,nv,targets)==(m['triangles'],m['vertices'],1)
    mi=first(geo,8);mat_count,=U('<I',first(mi,1));actual=0
    for t,mat in chunks(mi):
        if t==7:
            txt=first(first(mat,6),2).split(b'\0')[0].decode();assert txt in texs;actual+=1
    assert actual==mat_count
    idx=16+nv*12
    allfaces=[U('<4H',data,idx+i*8) for i in range(nf)]
    assert all(max(a,b_,c)<nv and mat<mat_count for b_,a,mat,c in allfaces)
    assert len(data)==16+nv*12+nf*8+24+nv*24
    verts=struct.iter_unpack('<3f',data[-nv*24: -nv*12]);assert all(all(math.isfinite(k) for k in v) for v in verts)
    ext=next(x for t,x in chunks(root) if t==3 and x);col=first(ext,0x253f2ff)
    assert col[:4]==b'COL3' and U('<I',col,4)[0]==len(col)-8
    name,=U('<22s',col,8);assert name.split(b'\0')[0].decode()==m['name']
    sph,nb,nfaces,lines,pad,flags,offsph,offbox=U('<3H2B3I',col,72)
    assert (sph,nb,nfaces,flags,offbox)==(0,m['collisionBoxes'],0,2,116)
    assert len(col)==120+28*nb
    for i in range(nb):
        vals=U('<6f',col,120+i*28);assert all(vals[j]<vals[j+3] for j in range(3))
print('PASS: 13 RW clumps, %s TXD textures + mipmaps, triangle/material indices, COL3 collision box offsets.' % count)
# Conservative capsule walkability. Include physical furniture, door frames and walls.
obstacles=[p for bs in boxes.values() for p in bs if b.collidable(p) and p['y']<1.55 and p['y']+p['h']>.20 and p['kind']!='floor']
step=.25;radius=.24
nx,ny=int(52/step),int(28/step)
def cell(x,z):return (int(x/step),int(z/step))
def free(i,j):
    if not (0<=i<nx and 0<=j<ny):return False
    x,z=(i+.5)*step,(j+.5)*step
    return not any(p['x']-radius<x<p['x']+p['w']+radius and p['z']-radius<z<p['z']+p['d']+radius for p in obstacles)
start=cell(24,25.6);assert free(*start),'entry spawn blocked'
q=collections.deque([start]);seen={start}
while q:
    i,j=q.popleft()
    for n in [(i+1,j),(i-1,j),(i,j+1),(i,j-1)]:
        if n not in seen and free(*n):seen.add(n);q.append(n)
for room in layout['rooms']:
    x,z=room['p'][:2];target=cell(x,z)
    if target not in seen:
        assert any(abs(i-target[0])<=4 and abs(j-target[1])<=4 for i,j in seen),'unreachable room '+room['id']
    print('Reachable:',room['id'])
print('PASS: entry and all 11 areas connected by walkable passages.')
# Integration cross-check: all IDs and DFF names used in Pawn model list.
models=(ROOT/'src/savana_hospital_models.inc').read_text();paw=(ROOT/'src/savana_hospital.inc').read_text();gm=(ROOT/'gamemodes/savana.pwn').read_text()
assert all(m['name']+'.dff' in models for m in M)
assert gm.index('if(DispatchKey(playerid))')<gm.index('if(HospitalInteract(playerid))')<gm.index('if(MedicalInteract(playerid))')
assert 'AdminLevel(playerid)!=ADMIN_OWNER' in paw and 'gEmsEquipmentMax[kind-1]' in paw and 'HospitalNearPoint(playerid,HOSPITAL_FIRST_EQUIPMENT+kind-1)' in paw
assert 'INSERT INTO hospital_points' in paw and 'DELETE FROM hospital_points' in paw and 'gHospitalPointActive[HOSPITAL_DUTY]' in paw
print('PASS: model references, key priority, station persistence and authority guards present.')
