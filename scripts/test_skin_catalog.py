"""Validate the Binco source tables independently of the CEF or a live server."""
from pathlib import Path
import re

src = Path(__file__).resolve().parents[1] / "src"
characters = (src / "savana_characters.inc").read_text(encoding="utf-8")
catalog = (src / "savana_skin_catalog.inc").read_text(encoding="utf-8")

# Stock model identifiers from https://open.mp/docs/scripting/resources/skins
# Cross-checked with https://wiki.multitheftauto.com/wiki/All_Skins_Page
# Non-standard aliases also checked by model name (not MTA numeric ID):
# https://github.com/multitheftauto/mtasa-resources/blob/master/%5Bgameplay%5D/freeroam/data/skins.xml
model_codes = """
0:CJ 1:TRUTH 2:MACCER 3:ANDRE 4:BBTHIN 5:BB 6:EMMET 7:MALE01 9:BFORI 10:BFOST 11:VBFYCRP
12:BFYRI 13:BFYST 14:BMORI 15:BMOST 16:BMYAP 17:BMYBU 18:BMYBE 19:BMYDJ 20:BMYRI 21:BMYCR
22:BMYST 23:WMYBMX 24:WBDYG1 25:WBDYG2 26:WMYBP 27:WMYCON 28:BMYDRUG 29:WMYDRUG 30:HMYDRUG
31:DWFOLC 32:DWMOLC1 33:DWMOLC2 34:DWMYLC1 36:WMYGOL1 37:WMYGOL2 38:HFORI 39:HFOST 40:HFYRI
41:HFYST 42:JETHRO 43:HMORI 44:HMOST 46:HMYRI 47:HMYCR 48:HMYST 50:WMYMECH 51:BMYMOUN
52:WMYMOUN 53:OFORI 54:OFOST 55:OFYRI 56:OFYST 57:OMORI 58:OMOST 59:OMYRI 60:OMYST
61:WMYPLT 62:WMOPJ 63:BFYPRO 64:HFYPRO 65:KENDL 66:BMYPOL1 67:BMYPOL2 68:WMOPREA 69:SBFYST
70:WMOSCI 71:WMYSGRD 72:SWMYHP1 73:SWMYHP2 75:SWFOPRO 76:WFYSTEW 77:SWMOTR1 78:WMOTR1
79:BMOTR1 80:VBMYBOX 81:VWMYBOX 83:VBMYELV 85:VWFYPRO 86:RYDER3 87:VWFYST1 88:WFORI
89:WFOST 90:WFYJG 91:WFYRI 92:WFYRO 93:WFYST 94:WMORI 95:WMOST 96:WMYJG 97:WMYLG 98:WMYRI
99:WMYRO 100:WMYCR 101:WMYST 102:BALLAS1 103:BALLAS2 104:BALLAS3 105:FAM1 106:FAM2 107:FAM3
111:MAFFA 112:MAFFB 113:MAFBOSS 119:SINDACO 121:DNB1 124:VMAFF1 125:VMAFF2 126:VMAFF3
127:VMAFF4 129:DNFOLC1 130:DNFOLC2 131:DNFYLC 134:SBMOTR2 135:SWMOTR2 136:SBMYTR3
137:SWMOTR3 138:WFYBE 139:BFYBE 141:SOFYBU 142:SBMYST 143:SBMYCR 144:BMYCG 145:WFYCRK
147:WMYBU 148:BFYBU 149:SMOKEV 150:WFYBU 151:DWFYLC1 152:WFYPRO 153:WMYCONB 154:WMYBE
155:WMYPIZZ 156:BMOBAR 157:CWFYHB 158:CWMOFR 159:CWMOHB1 160:CWMOHB2 161:CWMYFR 162:CWMYHB1
163:BMYBOUN 164:WMYBOUN 165:WMOMIB 166:BMYMIB 167:WMYBELL 168:BMOCHIL 169:SOFYRI 170:SOMYST
171:VWMYBJD 172:VWFYCRP 176:BMYBAR 177:WMYBAR 178:WFYSEX 179:WMYAMMO 180:BMYTATT 181:VWMYCR
182:VBMOCD 183:VBMYCR 184:VHMYCR 185:SBMYRI 186:SOMYRI 187:SOMYBU 188:SWMYST 189:WMYVA
190:COPGRL3 191:GUNGRL3 192:MECGRL3 193:NURGRL3 194:CROGRL3 195:GANGRL3 196:CWFOFR
197:CWFOHB 198:CWFYFR1 199:CWFYFR2 200:CWMYHB2 201:DWFYLC2 202:DWMYLC2 204:WMYKARA
205:WFYBURG 206:VWMYCD 211:WFYCLOT 212:VWMOTR1 213:VWMOTR2 214:VWFYWAI 215:SBFORI
216:SWFYRI 217:WMYCLOT 218:SBFOST 219:SBFYRI 220:SBMOCD 221:SBMORI 222:SBMOST 223:SHMYCR
226:SOFYST 230:SWMOTR5 231:SWFORI 232:SWFOST 233:SWFYST 234:SWMOCD 235:SWMORI 236:SWMOST
238:SBFYPRO 239:SWMOTR4 240:SWMYRI 241:SMYST 243:SFYPRO 244:VBFYST2 245:VBFYPRO 246:VHFYST3
247:BIKERA 248:BIKERB 249:BMYPIMP 250:SWMYCR 251:WFYLG 252:WMYVA2 253:BMOSEC 254:BIKDRUG
255:WMYCH 256:SBFYSTR 257:SWFYSTR 258:HECK1 259:HECK2 260:BMYCON 261:WMYCD1 262:BMOCD
263:VWFYWA2 264:WMOICE 265:TENPEN 266:PULASKI 268:DWAYNE 269:SMOKE 270:SWEET 271:RYDER
272:FORELLI 274:LAEMT1 277:LAFD1 278:LVFD1 279:SFFD1 280:LAPD1 281:SFPD1 282:LVPD1
283:CSHER 284:LAPDM1 285:SWAT 286:FBI 287:ARMY 288:DSHER 289:ZERO 290:ROSE 291:PAUL
293:OGLOC 295:TORINO 296:JIZZY 297:MADDOGG 299:CLAUDE 300:LAPDNA 301:SFPDNA 302:LVPDNA
303:LAPDPC 304:LAPDPD 305:LVPDPC 306:WFYCLPD 307:VBFYCPD 308:WFYCLEM 309:WFYCLLV
310:CSHERNA 311:DSHERNA
"""
# The stock aliases for named characters, gangs and uniforms do not always
# include a family. Retain MALE01 as an existing starter. SWMOTR1 is female
# per open.mp; WBDYG1/2 use the BBDYG1/2 records in data/peds.ide.
exceptions = {
    "BM": (
        "CJ BBTHIN BB EMMET WBDYG1 WBDYG2 RYDER3 BALLAS1 BALLAS2 BALLAS3 FAM1 FAM2 FAM3 "
        "SMOKEV SMYST TENPEN SMOKE SWEET RYDER LAEMT1 LVFD1 LAPDM1 OGLOC JIZZY MADDOGG"
    ),
    "WM": (
        "TRUTH MACCER ANDRE MALE01 JETHRO MAFFA MAFFB MAFBOSS SINDACO VMAFF1 VMAFF2 "
        "VMAFF3 VMAFF4 BIKERA BIKERB BIKDRUG HECK1 HECK2 PULASKI DWAYNE FORELLI LAFD1 "
        "SFFD1 LAPD1 SFPD1 LVPD1 CSHER SWAT FBI ARMY DSHER ZERO ROSE PAUL TORINO CLAUDE "
        "LAPDNA SFPDNA LVPDNA LAPDPC LAPDPD LVPDPC CSHERNA DSHERNA"
    ),
    "BF": (
        "KENDL COPGRL3 GANGRL3 SFYPRO"
    ),
    "WF": (
        "SWMOTR1 GUNGRL3 MECGRL3 CROGRL3"
    ),
    "OM": (
        "DNB1"
    ),
    "OF": (
        "NURGRL3"
    ),
}
special = {code: group for group, aliases in exceptions.items() for code in aliases.split()}


def family(code):
    if code in special:
        return special[code]
    return re.match(r"^[CDSV]?([BWHON][MF])", code)[1]


def numbers(value):
    return [int(n) for n in re.findall(r"\d+", re.sub(r"//[^\n]*", "", value))]


def array(source, name):
    return numbers(re.search(rf"\b{name}\[\]\s*=\s*\{{([^}}]*)\}};", source)[1])


expected = {int(n): family(code) for n, code in re.findall(r"(\d+):(\w+)", model_codes)}
models = array(catalog, "gBincoSkins")
groups = {}
for cases, value in re.findall(r"case\s+([\d,\s]+):\s*return\s+(\d+);", catalog):
    for model in numbers(cases):
        assert model not in groups, f"Ambiguous model {model}"
        groups[model] = int(value)
assert len(set(models)) == len(models)
assert set(models) == set(groups) == set(expected)
assert all(0 <= n <= 311 and n != 74 for n in models)
group_ids = {"BM": 1, "WM": 2, "HM": 3, "OM": 4, "BF": 11, "WF": 12, "HF": 13, "OF": 14, "NF": 15}
assert groups == {model: group_ids[code] for model, code in expected.items()}
assert groups[0] == 1  # CJ is a real model, never the empty selection.
assert {code: list(expected.values()).count(code) for code in group_ids} == {
    "BM": 62, "WM": 110, "HM": 8, "OM": 8, "BF": 21, "WF": 41, "HF": 6, "OF": 8, "NF": 3,
}
for gender, var in enumerate(("gMaleSkins", "gFemaleSkins")):
    starters = array(characters, var)
    assert len(starters) == len(set(starters)) == 27 and set(starters) <= set(models)
    for model in starters:
        assert expected[model][1] == "MF"[gender], (var, model)

# Keep the model of the Pawn predicate below in sync with the actual guard.
compact = "".join(catalog.split())
assert "return0;}" in compact
assert "if(gender!=0&&gender!=1)returnfalse;" in compact
assert "newgroup=SkinGroup(baseSkin);" in compact
assert "returngroup!=0&&group/10==gender&&SkinGroup(model)==group;" in compact


def allowed(gender, base, item):
    group = groups.get(base, 0)
    return gender in (0, 1) and group != 0 and group // 10 == gender and groups.get(item, 0) == group


# Every stock model, invalid IDs, custom IDs and mismatched genders. These
# checks also cover characters already wearing a purchased model.
candidates = [*range(-1, 313), 20001, 65535]
for gender in (0, 1):
    for base in candidates:
        eligible = {item for item in candidates if allowed(gender, base, item)}
        if base not in expected or expected[base][1] != "MF"[gender]:
            assert not eligible, (gender, base, eligible)
            continue
        assert len(eligible) > 1 and base in eligible
        assert eligible == {m for m in expected if expected[m] == expected[base]}, (base, eligible)
assert not any(allowed(g, m, m) for g in (-1, 2, 255) for m in models)
print(f"PASS: Binco {len(models)} stock skins, {len(set(expected.values()))} families, all starter and gender combinations.")
