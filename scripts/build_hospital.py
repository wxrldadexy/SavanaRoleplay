"""Original Savana hospital artwork: RW 3.6 / SA-MP DL clumps, COL3 and TXD.
Run from repository: python scripts/build_hospital.py assets/savana-hospital
Requires Pillow for original procedural textures. Prebuilt assets are supplied.
Format references: GTAMods Collision_File; DragonFF SAMP Collision Model.
"""
import json, math, random, struct, sys
from pathlib import Path
from collections import defaultdict
from PIL import Image, ImageDraw, ImageFont
P=struct.pack; RW=0x1803ffff
ROOT=Path(__file__).resolve().parents[1]
LAYOUT=ROOT/'assets/savana-hospital/layout.json'
ORIGIN=(-2850.,-2800.,1200.)

def chunk(t,*parts):
    b=b''.join(parts);return P('<III',t,len(b),RW)+b

def block(f,*args):return chunk(1,P('<'+f,*args))
def st(s):
    b=s.encode('ascii')+b'\0';return chunk(2,b+b'\0'*((-len(b))%4))

def rgb(s):return tuple(int(s[i:i+2],16) for i in (1,3,5))
def box(x,z,w,d,y,h,c,kind='prop',tex=None):return dict(x=x,z=z,w=w,d=d,y=y,h=h,c=c,kind=kind,tex=tex)
def coords(b,ox,oz):return (b['x']-ox,oz-b['z']-b['d'],b['y']), (b['x']+b['w']-ox,oz-b['z'],b['y']+b['h'])

SIGN_TEXT={'emergency':'ACİL SERVİS','exam':'MUAYENE','surgery':'AMELİYATHANE','chief':'BAŞHEKİMLİK','garage':'AMBULANS GARAJI','stock':'EKİPMAN DEPOSU','reception':'RESEPSİYON','staff':'PERSONEL','break':'DİNLENME','cafe':'KAFETERYA','garden':'AÇIK BAHÇE','exit':'ÇIKIŞ','brand':'ALL SAINTS HASTANESİ'}

def textures():
    rng=random.Random(56); result={}
    for name in ['plain','paint','tile','vinyl','oak','metal','grass','paver','glass','linen','ceiling','shutter']:
        im=Image.new('RGB',(128,128)); pix=im.load()
        for y in range(128):
            for x in range(128):
                n=rng.randint(-5,5);v=245+n
                if name=='paint':v=246+n//2
                elif name=='tile':v=211 if x%64<=1 or y%64<=1 else 247+n//2
                elif name=='vinyl':v=239+n+(3 if (x+y)%7==0 else 0)
                elif name=='oak':v=225+int(13*math.sin(x/5+1.2*math.sin(y/25)))+n-(32 if x%32<2 else 0)
                elif name=='metal':v=226+n//2+int(9*math.sin(y/16))
                elif name=='grass':v=210+rng.randint(-24,24)
                elif name=='paver':v=191 if y%32<=1 or (x+(16 if y//32%2 else 0))%32<=1 else 238+n
                elif name=='glass':v=205+int(24*math.sin((x+y)/48))
                elif name=='linen':v=246-((x+y)%2)*5+n//3
                elif name=='ceiling':v=222 if x%64<=1 or y%64<=1 else 250+n//3
                elif name=='shutter':v=197 if y%12<2 else 240+n//2
                v=max(0,min(255,v));pix[x,y]=(v,v,v)
        result['svh_'+name]=im
    fonts=['/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf','C:/Windows/Fonts/arialbd.ttf']
    font_path=next((p for p in fonts if Path(p).is_file()),None)
    if not font_path:raise RuntimeError('DejaVu Sans Bold or Arial Bold required for Turkish signs')
    for key,label in SIGN_TEXT.items():
        im=Image.new('RGB',(256,64),'#164b59');d=ImageDraw.Draw(im)
        d.rectangle((0,0,7,63),fill='#69c5bd');d.rectangle((8,61,255,63),fill='#3ea79d')
        if key=='emergency':d.rectangle((0,0,7,63),fill='#e47d77')
        size=24
        while size>11:
            f=ImageFont.truetype(font_path,size)
            if d.textlength(label,font=f)<=230:break
            size-=1
        d.text((134,32),label,font=f,anchor='mm',fill='#f5fbfb')
        result['svh_s_'+key]=im
    return result

def txd(tex):
    native=[]
    for name,im in sorted(tex.items()):
        # D3D9 A8R8G8B8, opaque, generate mipmaps to avoid shimmering.
        levels=[];cur=im
        while True:
            p=cur.convert('RGBA').tobytes('raw','BGRA');levels.append(P('<I',len(p))+p)
            if min(cur.size)==1:break
            cur=cur.resize((max(1,cur.width//2),max(1,cur.height//2)),Image.Resampling.LANCZOS)
        filtering=0x1106 if '_s_' not in name else 0x3306
        hdr=P('<II32s32sIIHH4B',9,filtering,name.encode(),b'',0x8500,21,im.width,im.height,32,len(levels),4,1)
        native.append(chunk(0x15,chunk(1,hdr,*levels),chunk(3)))
    return chunk(0x16,block('HH',len(native),2),*native,chunk(3))

def material(name):
    filt=0x3306 if '_s_' in name else 0x1106
    tex=chunk(6,block('I',filt),st(name),st(''),chunk(3))
    return chunk(7,block('4I3f',0,0xffffffff,1,1,0.8,0.,0.65),tex,chunk(3))

def choose_tex(b):
    if b.get('tex'):return b['tex']
    k,c=b['kind'],b['c']
    if k=='floor':return 'grass' if c=='#98ba80' else 'paver' if c in ('#d2cec1','#d5d0c5') else 'oak' if c=='#e4d9c8' else 'tile'
    if k=='wall':return 'paint'
    if k=='plant':return 'grass'
    if k=='frame':return 'metal'
    if k=='canopy':return 'linen'
    if k=='ceiling':return 'ceiling'
    if c in ('#d9c7ad','#d9c7ad','#e4d9c8'):return 'oak'
    if c in ('#93c6d8','#4b7585','#a5c7ce','#a4cbd3','#a3c5d3'):return 'glass'
    if c in ('#78909c','#9fb8c5','#8da5b0','#cbdbe0'):return 'metal'
    return 'plain'

def mesh(boxes,ox,oz):
    vs=[]; ns=[]; uvs=[]; cols=[]; tris=[]; mats=[]
    # face winding is outward in GTA's right-handed Z-up coordinates.
    faces=[((0,3,2,1),(0,0,-1),.80),((4,5,6,7),(0,0,1),1.),((0,1,5,4),(0,-1,0),.91),((1,2,6,5),(1,0,0),.86),((2,3,7,6),(0,1,0),.91),((3,0,4,7),(-1,0,0),.86)]
    for b in boxes:
        (x0,y0,z0),(x1,y1,z1)=coords(b,ox,oz)
        pts=[(x0,y0,z0),(x1,y0,z0),(x1,y1,z0),(x0,y1,z0),(x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1)]
        tex=choose_tex(b);name='svh_'+tex
        if name not in mats:mats.append(name)
        mi=mats.index(name);c=rgb(b['c'])
        for (a,f,g,h),normal,shade in faces:
            points=[pts[i] for i in (a,f,g,h)]
            if tex.startswith('s_'):
                # left-to-right from the outward viewing direction; sign artwork on both long faces.
                uv=[(0,1),(1,1),(1,0),(0,0)] if normal[1] else [(.05,.05)]*4
                shade=1.0
            else:
                s=0.65 if tex in ('tile','paver') else 1.0
                u=math.dist(points[0],points[1])/s;v=math.dist(points[1],points[2])/s
                uv=[(0,v),(u,v),(u,0),(0,0)]
            k=len(vs);vs.extend(points);ns.extend([normal]*4);uvs.extend(uv)
            cols.extend([tuple(int(min(255,i*shade)) for i in c)+(255,)]*4)
            tris.extend([(k,k+1,k+2,mi),(k,k+2,k+3,mi)])
    return vs,ns,uvs,cols,tris,mats

def bounds(vertices):
    lo=tuple(min(p[i] for p in vertices) for i in range(3));hi=tuple(max(p[i] for p in vertices) for i in range(3));center=tuple((a+b)/2 for a,b in zip(lo,hi));radius=max(math.dist(center,p) for p in vertices)+.02
    return lo,hi,center,radius

def collidable(b):
    k=b['kind']
    if k in ('decor','sign','canopy'):return False
    if k=='plant':return b['y']<.15 and b['w']>=.35 and b['d']>=.35
    if k=='floor':return b['h']>=.08
    if k=='ceiling':return b['h']>=.12
    if k in ('wall','frame','divider'):return min(b['w'],b['d'])>=.07
    return min(b['w'],b['d'])>=.12 and b['h']>=.12

def collision(name,boxes,ox,oz):
    data=[];points=[]
    for b in boxes:
        if not collidable(b):continue
        lo,hi=coords(b,ox,oz);points.extend([lo,hi]);data.append(P('<6f4B',*lo,*hi,1 if b['kind']=='floor' else 0,0,0,0xff))
    assert data and len(data)<256,(name,len(data))
    lo,hi,center,radius=bounds(points)
    radius=math.dist(lo,hi)*.5+.02
    # COL3 header: 120 bytes. File offsets relative to byte 4.
    header=P('<22sH10f3H2BI6I3I',name.encode(),0,*lo,*hi,*center,radius,0,len(data),0,0,0,2,0,116,0,0,0,0,0,0,0)
    assert len(header)==112
    return b'COL3'+P('<I',len(header)+28*len(data))+header+b''.join(data)

def clump(name,boxes,ox,oz):
    vs,ns,uvs,cols,tris,mats=mesh(boxes,ox,oz);lo,hi,center,radius=bounds(vs)
    assert len(vs)<65536 and len(tris)<65536
    geo=chunk(1,P('<4I',0x1007e,len(tris),len(vs),1),b''.join(bytes(c) for c in cols),b''.join(P('<2f',*v) for v in uvs),b''.join(P('<4H',b,a,m,c) for a,b,c,m in tris),P('<4fII',*center,radius,1,1),b''.join(P('<3f',*v) for v in vs+ns))
    ms=chunk(8,chunk(1,P('<I',len(mats))+P('<i',-1)*len(mats)),*(material(m) for m in mats))
    bins=[]
    for i in range(len(mats)):
        sub=[(a,b,c) for a,b,c,m in tris if m==i];bins.append(P('<2I',len(sub)*3,i)+b''.join(P('<3I',*t) for t in sub))
    binmesh=chunk(0x50e,P('<3I',0,len(mats),len(tris)*3),*bins)
    night=chunk(0x253f2f9,P('<I',1),b''.join(bytes(c) for c in cols))
    geometries=chunk(0x1a,block('I',1),chunk(15,geo,ms,chunk(3,binmesh,night)))
    frame=chunk(14,block('I12fiI',1,1,0,0,0,1,0,0,0,1,0,0,0,-1,0),chunk(3,chunk(0x253f2fe,name.encode())))
    atomic=chunk(20,block('4I',0,0,5,0),chunk(3))
    col=collision(name,boxes,ox,oz)
    return chunk(16,block('3I',1,0,0),frame,geometries,atomic,chunk(3,chunk(0x253f2ff,col)),chunk(3)),len(vs),len(tris),len(col)

def sections():
    j=json.loads(LAYOUT.read_text(encoding='utf8'))
    rooms=j['rooms']+[dict(id='hall_w',x=0,z=12,w=20,d=4),dict(id='hall_e',x=20,z=12,w=20,d=4)]
    groups={r['id']:[] for r in rooms}
    def group(b):
        x=b['x']+b['w']/2;z=b['z']+b['d']/2
        return min(rooms,key=lambda r:(max(r['x']-x,0,x-r['x']-r['w'])**2+max(r['z']-z,0,z-r['z']-r['d'])**2, math.dist((x,z),(r['x']+r['w']/2,r['z']+r['d']/2))))['id']
    def add(b,room=None):groups[room or group(b)].append(b)
    for b in j['walls']:
        b=b.copy()
        # Prevent walking or jumping off the high-altitude standalone model.
        if b['x']>=40 and b['h']<1:b['h']=2.4;b['c']='#b1c6b3'
        add(b)
        if b['h']>=3:
            # continuous sanitary wall rail, no collision and no door blockage
            add(box(b['x']-.014,b['z']-.014,b['w']+.028,b['d']+.028,.16,.11,'#4e8c99','decor','metal'))
            add(box(b['x']-.011,b['z']-.011,b['w']+.022,b['d']+.022,1.02,.08,'#7cb9b9','decor','metal'))
    for b in j['props']:
        if b['kind']=='floor' and b['w']>45:continue
        # No fake ambulance models; actual fleet remains outside at existing spawn.
        if b['kind']=='prop' and b['x']<10.5 and 20.8<b['z']<26.1:continue
        # Replace the preview racks crossing the entrance with two side rows.
        if b['kind'] in ('prop','decor') and 11.2<b['x']<17.8 and 16.5<b['z']<27.9:continue
        add(b.copy())
    for side in (11.30,16.97):
        for zz in (18.2,21.0,23.8):
            add(box(side,zz,.72,2.35,0,2.02,'#bacdd0','prop','metal'),'stock')
            for offset in (.15,1.15):
                for h in (.36,1.14):
                    add(box(side+.035,zz+offset,.65,.90,h,.42,'#84a5af' if offset<1 else '#e0ece9','decor','plain'),'stock')
            add(box(side-.03,zz-.02,.78,2.39,1.00,.09,'#516f78','decor','metal'),'stock')
    add(box(13.1,26.7,2.8,.7,0,.92,'#c3d5d7','prop','metal'),'stock')
    # Fully tiled foundations and ceilings, separated per room instead of large world models.
    for r in rooms:
        k=r['id'];x,z,w,d=(r[i] for i in ('x','z','w','d'))
        floor=r.get('c','#d4e4e7');tex='oak' if k=='cafe' else 'grass' if k=='garden' else 'vinyl' if k.startswith('hall') else 'tile'
        add(box(x,z,w,d,-.18,.18,floor,'floor',tex),k)
        if k=='garden':continue
        add(box(x,z,w,d,3.30,.25,'#edf2ee','ceiling','ceiling'),k)
        for xx in range(1,int(w),4):
            for zz in range(2,int(d),5):
                add(box(x+xx,z+zz,.25,1.35,3.19,.08,'#fafde9','decor','plain'),k)
        if k in SIGN_TEXT and 'door' in r:
            dx,dz,dw=r['door'];sw=min(2.75,max(dw,1.56));add(box(dx-sw/2,dz-.14,sw,.28,2.38,.54,'#ffffff','sign','s_'+k),k)
    # Actual doors are interaction portals, not open edges of an elevated map.
    add(box(.94,27.89,9.12,.21,0,3.3,'#879caa','wall','shutter'),'garage')
    add(box(22.20,27.89,3.60,.21,0,3.3,'#84acb5','wall','glass'),'reception')
    add(box(22.55,27.70,2.90,.08,2.42,.50,'#ffffff','sign','s_exit'),'reception')
    add(box(20.5,17.98,5.3,.17,2.40,.64,'#ffffff','sign','s_brand'),'reception')
    # Extra garden privacy wall on the outer rim and planters with benches.
    # All portal openings inside the building are unchanged.
    return rooms,groups

def main():
    out=Path(sys.argv[1]) if len(sys.argv)>1 else ROOT/'assets/savana-hospital';out.mkdir(exist_ok=True,parents=True)
    tex=textures();(out/'svh_hospital.txd').write_bytes(txd(tex));rooms,groups=sections()
    manifest=[]
    for i,r in enumerate(rooms):
        k=r['id'];name='svh_'+k;ox=r['x']+r['w']/2;oz=r['z']+r['d']/2
        data,nv,nf,col=clump(name,groups[k],ox,oz);(out/(name+'.dff')).write_bytes(data)
        manifest.append(dict(name=name,id=-20300-i,position=[ORIGIN[0]+ox,ORIGIN[1]-oz,ORIGIN[2]],vertices=nv,triangles=nf,collisionBytes=col,boxes=len(groups[k]),collisionBoxes=sum(map(collidable,groups[k]))))
    (out/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n');(out/'model_boxes.json').write_text(json.dumps(groups,separators=(',',':'))+'\n')
    print('Models:',len(manifest),'triangles:',sum(r['triangles'] for r in manifest),'collision boxes:',sum(r['collisionBoxes'] for r in manifest))
if __name__=='__main__':main()
