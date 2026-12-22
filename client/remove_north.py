"""Savana optional client asset patch; local GTA SA PC hud.txd only.

No process access, network calls, game files distributed, or changes to other textures.
RenderWare D3D9 chunk layout reference: https://github.com/Parik27/DragonFF/blob/master/gtaLib/txd.py
"""
import argparse
import os
from pathlib import Path
import struct
import tempfile


def chunks(data, start, end):
    while start < end:
        if end - start < 12:
            raise ValueError("Eksik RenderWare başlığı.")
        kind, length, _ = struct.unpack_from("<III", data, start)
        payload = start + 12
        finish = payload + length
        if finish > end:
            raise ValueError("Geçersiz RenderWare boyutu.")
        yield kind, payload, finish
        start = finish


def hide_north(data):
    # Only one dictionary root and one matching native texture allowed.
    roots = list(chunks(data, 0, len(data)))
    if len(roots) != 1 or roots[0][0] != 0x16:
        raise ValueError("PC TXD sözlüğü bekleniyor.")
    _, start, end = roots[0]
    matches = []
    for kind, lo, hi in chunks(data, start, end):
        if kind != 0x15:
            continue
        structs = [(a, b) for t, a, b in chunks(data, lo, hi) if t == 1]
        if len(structs) != 1:
            raise ValueError("Bilinmeyen doku yapısı.")
        a, b = structs[0]
        if b-a < 72:
            raise ValueError("Eksik doku.")
        if data[a+8:a+40].split(b"\0", 1)[0].lower() == b"radar_north":
            matches.append((a,b))
    if len(matches) != 1:
        raise ValueError("Tek bir radar_north dokusu bulunamadı.")
    a,b = matches[0]
    if b-a < 88 or struct.unpack_from("<I",data,a)[0] != 9:
        raise ValueError("Yalnızca klasik GTA SA PC D3D9 dokusu destekleniyor.")
    raster, fmt, w, h, depth, levels, raster_type, flags = struct.unpack_from("<IIHHBBBB",data,a+72)
    if not (flags & 1) or flags & 6 or not (1 <= levels <= 16 and 1 <= w <= 4096 and 1 <= h <= 4096):
        raise ValueError("Desteklenmeyen alfa veya doku düzeni.")
    out = bytearray(data)
    pos = a+88
    palette_type = (raster >> 13) & 3
    if palette_type:
        if flags & 8 or (palette_type == 1 and depth != 8) or (palette_type != 1 and depth not in (4,8)):
            raise ValueError("Desteklenmeyen palet.")
        palette_bytes = 1024 if palette_type == 1 else (64 if depth == 4 else 128)
        if pos+palette_bytes>b:
            raise ValueError("Eksik palet.")
        # All palette entries transparent; leave the index raster byte-for-byte unchanged.
        out[pos:pos+palette_bytes] = bytes(palette_bytes)
        pos += palette_bytes
    elif fmt in (int.from_bytes(b"DXT1","little"),int.from_bytes(b"DXT3","little"),int.from_bytes(b"DXT5","little")):
        if not flags & 8:
            raise ValueError("Geçersiz DXT işareti.")
    elif fmt not in (21,25,26,32,35) or flags & 8:
        raise ValueError("Alfa içeren destekli bir D3D9 formatı bekleniyor.")
    for level in range(levels):
        if pos+4>b:
            raise ValueError("Eksik mipmap.")
        length = struct.unpack_from("<I", data, pos)[0]
        pos+=4
        if not length or pos+length>b:
            raise ValueError("Geçersiz mipmap uzunluğu.")
        if palette_type:
            expected=(max(1,w>>level)*max(1,h>>level)*depth+7)//8
            if length!=expected:
                raise ValueError("Desteklenmeyen paletli mipmap boyutu.")
        elif fmt == int.from_bytes(b"DXT1","little"):
            expected=((max(1,w>>level)+3)//4)*((max(1,h>>level)+3)//4)*8
            if length!=expected:
                raise ValueError("Geçersiz DXT1 blokları.")
            out[pos:pos+length]=b"\0\0\0\0\xff\xff\xff\xff"*(length//8)
        else:
            if flags & 8:
                expected=((max(1,w>>level)+3)//4)*((max(1,h>>level)+3)//4)*16
            else:
                expected=max(1,w>>level)*max(1,h>>level)*(2 if fmt in (25,26) else 4)
            if length!=expected:
                raise ValueError("Desteklenmeyen mipmap boyutu.")
            out[pos:pos+length]=bytes(length)
        pos += length
    if pos!=b:
        raise ValueError("Bilinmeyen ek doku verisi. Dosya değiştirilmedi.")
    return bytes(out)


def atomic_write(path, data):
    with tempfile.NamedTemporaryFile(dir=path.parent,delete=False) as f:
        temp = Path(f.name)
        try:
            f.write(data)
            f.flush()
            os.fsync(f.fileno())
        except BaseException:
            f.close()
            temp.unlink(missing_ok=True)
            raise
    try:
        os.replace(temp,path)
    finally:
        temp.unlink(missing_ok=True)


def apply(path, restore=False):
    if path.name.lower() != "hud.txd" or not path.is_file() or path.is_symlink():
        raise ValueError("Oyun klasöründeki models/hud.txd dosyasını seç.")
    if path.stat().st_size > 64*1024*1024:
        raise ValueError("Beklenmeyen dosya boyutu.")
    backup = path.with_name(path.name+".savana-north.bak")
    current=path.read_bytes()
    if restore:
        if not backup.is_file() or backup.is_symlink():
            raise ValueError("Orijinal yedek yok.")
        original=backup.read_bytes()
        if current != hide_north(original):
            raise ValueError("Dosya yamadan sonra değişmiş; otomatik geri yükleme durduruldu.")
        atomic_write(path,original)
        backup.unlink()
        return "Orijinal HUD geri yüklendi."
    patched=hide_north(current)
    if patched==current:
        return "N dokusu zaten saydam; dosya değiştirilmedi."
    if backup.exists():
        raise ValueError("Eski yedek var; önce geri yükle.")
    with backup.open("xb") as f:
        f.write(current)
    if path.read_bytes()!=current:
        raise ValueError("Dosya işlem sırasında değişti. Yedek korundu.")
    atomic_write(path,patched)
    return "N dokusu saydamlaştırıldı. Yedek: "+str(backup)


if __name__ == "__main__":
    ap=argparse.ArgumentParser(description="Savana: yalnızca kuzey ikonunu gizleyen yerel HUD yaması. Oyun kapalı olmalı.")
    ap.add_argument("hud",type=Path)
    ap.add_argument("--restore",action="store_true")
    args=ap.parse_args()
    try:
        print(apply(args.hud,args.restore))
    except (ValueError,OSError,struct.error) as e:
        ap.exit(1,"İşlem durduruldu: "+str(e)+"\n")
