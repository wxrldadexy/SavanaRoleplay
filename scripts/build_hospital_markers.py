"""Original thin, non-solid 1.2m EMS rings. RenderWare PC stream, generated without network."""
from pathlib import Path
from struct import pack as P
from math import sin,cos,pi
import sys
RW=0x1803ffff
def chunk(t,*p):
 b=b''.join(p);return P('<III',t,len(b),RW)+b
def block(fmt,*v):return chunk(1,P('<'+fmt,*v))
def st(s):
 b=s.encode()+b'\0';return chunk(2,b+b'\0'*((-len(b))%4))
def dff(name,tex):
 vs=[];uv=[];tri=[];n=64
 for i in range(n):
  a=2*pi*i/n
  for r in (.545,.6):vs.append((r*cos(a),r*sin(a),0.0));uv.append((.5,.5))
 for i in range(n):
  a=2*i;b=2*((i+1)%n)
  tri.extend([(a,a+1,b+1),(a,b+1,b)])
 g=chunk(1,P('<4I',0x1007e,len(tri),len(vs),1),bytes((255,255,255,255))*len(vs),b''.join(P('<2f',*u) for u in uv),b''.join(P('<4H',b,a,0,c) for a,b,c in tri),P('<4fII',0,0,0,.61,1,1),b''.join(P('<3f',*v) for v in vs+[(0.,0.,1.)]*len(vs)))
 t=chunk(6,block('I',0x3302),st(tex),st(''),chunk(3));m=chunk(7,block('4I3f',0,0xffffffff,1,1,1.,0.,1.),t,chunk(3))
 ms=chunk(8,block('Ii',1,-1),m);bins=chunk(0x50e,P('<5I',0,1,len(tri)*3,len(tri)*3,0),b''.join(P('<3I',*t) for t in tri));geo=chunk(0x1a,block('I',1),chunk(15,g,ms,chunk(3,bins)))
 frame=chunk(14,block('I12fiI',1,1,0,0,0,1,0,0,0,1,0,0,0,-1,0),chunk(3,chunk(0x253f2fe,name.encode())))
 # Empty collision bounds: visual only, no solid primitives.
 head=P('<22sH10f3H2BI6I3I',name.encode(),0,-.6,-.6,0,.6,.6,.01,0,0,0,.61,*([0]*15))
 col=b'COL3'+P('<I',len(head))+head
 return chunk(16,block('3I',1,0,0),frame,geo,chunk(20,block('4I',0,0,5,0),chunk(3)),chunk(3,chunk(0x253f2ff,col)),chunk(3))
def txd():
 entries=[]
 for name,(r,g,b,a) in [('sv_duty',(76,220,135,222)),('sv_depot',(74,156,248,222))]:
  px=bytes((b,g,r,a))*64
  h=P('<II32s32sIIHH4B',9,0x3302,name.encode(),b'',0x0500,21,8,8,32,1,4,1)
  entries.append(chunk(0x15,chunk(1,h,P('<I',len(px)),px),chunk(3)))
 return chunk(0x16,block('HH',len(entries),2),*entries,chunk(3))
if __name__=='__main__':
 p=Path(sys.argv[1]);p.mkdir(parents=True,exist_ok=True)
 (p/'sv_ems_duty.dff').write_bytes(dff('sv_ems_duty','sv_duty'))
 (p/'sv_ems_depot.dff').write_bytes(dff('sv_ems_depot','sv_depot'))
 (p/'sv_ems_markers.txd').write_bytes(txd())
 print('Generated two original non-solid EMS rings (1.2m).')
