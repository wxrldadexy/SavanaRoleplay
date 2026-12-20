"""Validate the Binco source tables independently of the CEF or a live server."""
from pathlib import Path
import re

src = Path(__file__).resolve().parents[1] / "src"
characters = (src / "savana_characters.inc").read_text(encoding="utf-8")
catalog = (src / "savana_skin_catalog.inc").read_text(encoding="utf-8")

# Stock model identifiers from https://open.mp/docs/scripting/resources/skins
# Cross-checked with https://wiki.multitheftauto.com/wiki/All_Skins_Page
model_codes = """
7:MALE01 9:BFORI 10:BFOST 12:BFYRI 13:BFYST 14:BMORI 15:BMOST
17:BMYBU 19:BMYDJ 20:BMYRI 21:BMYCR 22:BMYST 23:WMYBMX 24:WBDYG1
25:WBDYG2 28:BMYDRUG 29:WMYDRUG 30:HMYDRUG 31:DWFOLC 38:HFORI 39:HFOST
40:HFYRI 41:HFYST 43:HMORI 44:HMOST 46:HMYRI 47:HMYCR 48:HMYST
53:OFORI 54:OFOST 55:OFYRI 56:OFYST 57:OMORI 58:OMOST 59:OMYRI
60:OMYST 63:BFYPRO 64:HFYPRO 69:SBFYST 72:SWMYHP1 76:WFYSTEW 78:WMOTR1
79:BMOTR1 85:VWFYPRO 90:WFYJG 91:WFYRI 93:WFYST 98:WMYRI 101:WMYST
121:DNB1 129:DNFOLC1 130:DNFOLC2 131:DNFYLC 141:SOFYBU 142:SBMYST 143:SBMYCR
147:WMYBU 148:BFYBU 150:WFYBU 169:SOFYRI 170:SOMYST 172:VWFYCRP 183:VBMYCR
184:VHMYCR 186:SOMYRI 187:SOMYBU 188:SWMYST 193:NURGRL3 211:WFYCLOT 215:SBFORI
216:SWFYRI 217:WMYCLOT 218:SBFOST 219:SBFYRI 223:SHMYCR 226:SOFYST 233:SWFYST
244:VBFYST2 246:VHFYST3 250:SWMYCR 258:HECK1 259:HECK2 290:ROSE
"""
# Explicit exceptions to the standard region/family/gender code pattern.
# The game pairs 24 and 25 with BBDYG1/2 in data/peds.ide.
special = {"MALE01": "WM", "WBDYG1": "BM", "WBDYG2": "BM", "DNB1": "OM",
           "NURGRL3": "OF", "HECK1": "WM", "HECK2": "WM", "ROSE": "WM"}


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
assert all(1 <= n <= 311 and n != 74 for n in models)
for gender, var in enumerate(("gMaleSkins", "gFemaleSkins")):
    starters = array(characters, var)
    assert starters and set(starters) <= set(models)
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
