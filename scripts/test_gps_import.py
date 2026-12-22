from struct import pack
from import_gps_roads import build,parse_area
# Original two-node fixture, all fields in the documented little-endian PC format.
def node(x,y,start,n):
    return pack("<IIhhhhHHHBBI",0,0,x*8,y*8,0,0x7ffe,start,0,n,0,1,1)
a=pack("<5I",2,2,0,0,2)+node(0,0,0,0)+node(0,50,1,1)+pack("<HHHH",0,1,0,0)+bytes(768+4)
g=build({0:a})
assert g["nodes"]==[[0.,0.,0.,[1]],[0.,50.,0.,[0]]]
try:parse_area(b"bad",0)
except ValueError:pass
else:raise AssertionError("bad node file accepted")
print("PASS: local route importer layout, links, and malformed input rejection.")
