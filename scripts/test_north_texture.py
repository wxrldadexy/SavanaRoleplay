import sys
from pathlib import Path
from struct import pack
from tempfile import TemporaryDirectory
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"client"))
from remove_north import hide_north,apply

def chunk(kind,data):
    return pack("<III",kind,len(data),0x1803ffff)+data

def tex(name,fmt,flags,pixels,depth=32):
    head=pack("<II32s32sIIHHBBBB",9,0,name,b"",0x500,fmt,4,4,depth,1,4,flags)
    return chunk(0x15,chunk(1,head+pack("<I",len(pixels))+pixels)+chunk(3,b""))

def dictionary(*textures):
    return chunk(0x16,chunk(1,pack("<HH",len(textures),2))+b"".join(textures)+chunk(3,b""))

other=tex(b"radar_centre",21,1,b"\xaa"*64)
for fmt,flags,old,new in [(21,1,b"\xaa"*64,bytes(64)),(int.from_bytes(b"DXT1","little"),9,b"\xaa"*8,b"\0"*4+b"\xff"*4),(int.from_bytes(b"DXT5","little"),9,b"\xdd"*16,bytes(16))]:
    original=dictionary(other,tex(b"radar_north",fmt,flags,old))
    expected=dictionary(other,tex(b"radar_north",fmt,flags,new))
    assert hide_north(original)==expected
    assert hide_north(expected)==expected
    with TemporaryDirectory() as tmp:
        p=Path(tmp)/"hud.txd"
        p.write_bytes(original)
        apply(p)
        assert p.read_bytes()==expected
        apply(p,True)
        assert p.read_bytes()==original
def palette_texture(palette):
    head=pack("<II32s32sIIHHBBBB",9,0,b"radar_north",b"",0x2500,41,4,4,8,1,4,1)
    return chunk(0x15,chunk(1,head+palette+pack("<I",16)+b"\x42"*16)+chunk(3,b""))
assert hide_north(dictionary(other,palette_texture(b"\xff"*1024)))==dictionary(other,palette_texture(bytes(1024)))
for invalid in [b"invalid",dictionary(other),dictionary(tex(b"radar_north",22,0,b"\xaa"*64)),dictionary(tex(b"radar_north",21,1,b"\xaa"*63))]:
    try:
        hide_north(invalid)
    except ValueError:
        pass
    else:
        raise AssertionError("invalid fixture accepted")
print("PASS: north-only texture edit, untouched neighbouring texture, backup/restore, unsupported format rejection.")
