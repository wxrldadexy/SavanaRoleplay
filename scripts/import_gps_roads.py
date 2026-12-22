"""Build the local Savana route graph from game path data you are allowed to use.
Read-only input; the generated graph is not bundled or committed. Format reference:
https://open.mp/docs/scripting/resources/path-nodes
"""
import argparse, json, re, struct
from pathlib import Path
def node_files(src):
    if src.is_dir():
        paths = {int(m.group(1)): p for p in src.iterdir() if (m := re.fullmatch(r"nodes(\d+)\.dat",p.name,re.I))}
        if paths:
            if set(paths)!=set(range(64)): raise ValueError("64 nodes*.dat dosyasının tamamı gerekli.")
            return {i:p.read_bytes() for i,p in paths.items()}
        src=src/"models"/"gta3.img"
    result={}
    with src.open("rb") as f:
        header=f.read(8)
        if len(header)!=8 or header[:4]!=b"VER2":raise ValueError("Klasik GTA SA IMG v2 arşivi gerekli.")
        count=struct.unpack_from("<I",header,4)[0]
        if not 0<count<100000:raise ValueError("IMG dizin boyutu geçersiz.")
        index=f.read(count*32)
        if len(index)!=count*32:raise ValueError("Eksik IMG dizini.")
        size=src.stat().st_size
        for offset,stream,archive,name in struct.iter_unpack("<IHH24s",index):
            match=re.fullmatch(rb"nodes(\d+)\.dat",name.split(b"\0",1)[0],re.I)
            if match:
                n=int(match.group(1));length=(archive or stream)*2048;start=offset*2048
                if n in result or not 0<length<=4_000_000 or start+length>size:raise ValueError("Geçersiz node arşiv kaydı.")
                f.seek(start);result[n]=f.read(length)
    if set(result)!=set(range(64)):raise ValueError("IMG içinde 64 yol dosyası bulunamadı.")
    return result
def parse_area(data,area):
    if len(data)<20:raise ValueError("Eksik header.")
    total,vehicles,peds,navis,links=struct.unpack_from("<5I",data)
    end_nodes=20+28*total;end_navis=end_nodes+14*navis;end_links=end_navis+4*links;start_navlinks=end_links+768
    if total!=vehicles+peds or total>65000 or navis>1024 or links>65535 or start_navlinks+2*links>len(data):raise ValueError("Yol dosyası biçimi desteklenmiyor.")
    nodes={};navi=[]
    for i in range(vehicles):
        off=20+28*i
        x,y,z,_,start,a,n,_,flood,flags=struct.unpack_from("<hhhhHHHBBI",data,off+8)
        length=flags&15
        if a!=area or n!=i or start+length>links:raise ValueError("Geçersiz düğüm veya bağlantı.")
        if flood!=1 or flags & (1<<7) or flags & (1<<8) or not length:continue
        neighbors=[]
        for k in range(start,start+length):
            to=struct.unpack_from("<HH",data,end_navis+4*k)
            nav=struct.unpack_from("<H",data,start_navlinks+2*k)[0]
            neighbors.append((to,(nav>>10,nav&1023)))
        nodes[(a,n)]=((x/8,y/8,z/8),neighbors)
    for i in range(navis):
        _,_,a,n,dx,dy,flags=struct.unpack_from("<hhHHbbI",data,end_nodes+i*14)
        navi.append(((a,n),dx,dy,(flags>>8)&7,(flags>>11)&7))
    return nodes,navi
def build(files):
    nodes={};navis={}
    for a,data in sorted(files.items()):
        n,nav=parse_area(data,a);nodes.update(n);navis[a]=nav
    keys=list(nodes);ids={k:i for i,k in enumerate(keys)};rows=[]
    for key in keys:
        pos,links=nodes[key];ar=[]
        for to,(na,ni) in links:
            if to not in ids or to==key:continue
            target=nodes[to][0]
            # Respect lane directions when the corresponding navigation record is usable.
            if na in navis and ni<len(navis[na]):
                ref,dx,dy,left,right=navis[na][ni]
                if ref in (key,to) and left+right and (dx or dy):
                    direction=(target[0]-pos[0])*dx+(target[1]-pos[1])*dy
                    if (direction>0 and not right) or (direction<0 and not left):continue
            if sum((x-y)**2 for x,y in zip(pos,target))>500**2:continue
            ar.append(ids[to])
        rows.append([*pos,sorted(set(ar))])
    if len(rows)<2 or not any(r[3] for r in rows):raise ValueError("Kullanılabilir yol ağı bulunamadı.")
    return {"version":1,"nodes":rows}
def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("source",type=Path,help="GTA klasörü, gta3.img veya nodes*.dat klasörü")
    ap.add_argument("output",type=Path,help="Yerel sunucudaki gps-roads.json")
    args=ap.parse_args()
    if args.output.name!="gps-roads.json" or not args.output.parent.is_dir():ap.error("Var olan CEF kaynak klasöründe gps-roads.json seçin.")
    try:
        graph=build(node_files(args.source))
        temp=args.output.with_suffix(".tmp");temp.write_text(json.dumps(graph,separators=(",",":")),encoding="utf-8");temp.replace(args.output)
        print(f"{len(graph['nodes'])} yol dugumu hazir. Sunucuyu yeniden baslatin.")
    except (OSError,ValueError,struct.error) as exc:ap.exit(1,str(exc)+"\n")
if __name__=="__main__":main()
