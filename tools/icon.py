"""Encode the title screen's custom drawn two-fluke mark as a Windows icon."""
import struct, zlib
import numpy as np
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def png(w,h,p):
    def chunk(t,p):
        return struct.pack('>I',len(p))+t+p+struct.pack('>I',zlib.crc32(t+p)&0xffffffff)
    header=struct.pack('>2I5B',w,h,8,6,0,0,0)
    scan=b''.join(b'\0'+row.tobytes() for row in p)
    return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',header)+chunk(b'IDAT',zlib.compress(scan,9))+chunk(b'IEND',b'')
def draw(n):
    a=4
    y,x=np.mgrid[0:n*a,0:n*a].astype(float)
    x=(x+.5)*2/(n*a)-1
    y=(y+.5)*2/(n*a)-1
    d=np.sqrt(x*x+y*y)
    shape=np.maximum(np.abs(x)-.58,0)**2+np.maximum(np.abs(y)-.58,0)**2
    alpha=np.where(shape<=.37**2,255,0)
    factor=(.5-y*.36)+.45*np.exp(-d**2*4)
    rgb=np.stack([3+factor*5,10+factor*28,21+factor*42],axis=-1)
    def ink(c,opacity):
        s=opacity[:,:,None]
        rgb[:]=rgb*(1-s)+np.asarray(c)[None,None,:]*s
    xx=np.abs(x)
    arc=np.sqrt(xx**2+(y-.086)**2)
    for r,l in [(.69,.38),(.79,.49),(.843,.22)]:
        ink((134,214,242),l*(np.abs(arc-r)<.007)*(1-np.clip(1.73*(y+.19),0,1)))
    edge=.287*(1-xx/.785)**2-.24-.222*np.exp(-((xx-.77)/.21)**2)
    edge+=.3*np.exp(-((xx)/.145)**1.3)
    lower=.522-.63*xx-1.21*xx**2
    lower=np.where(xx<.091,.41+xx*.53,lower)
    cover=(y>=edge)&(y<=lower)&(xx<.788)&(xx>.021*np.maximum(0,-y))
    t=np.clip((y-edge)/np.maximum(.003,lower-edge),0,1)
    ink((255,215,148),cover*.97)
    ink((242,150,75),cover*np.clip(.75*t,0,1))
    if n>=32:
        stripes=3 if n<72 else 6
        ink((4,30,49),.89*cover*(np.mod((t+.013*np.sin(7*xx))*stripes,1)>.69)*(t<.98))
    ink((255,234,189),cover*(t<.08))
    ink((146,229,255),d*0+((x*x+(y-.614)**2)<(.048 if n>24 else .072)**2))
    rgba=np.concatenate([rgb,alpha[:,:,None]],axis=2)
    rgba=rgba.reshape(n,a,n,a,4).mean(axis=(1,3)).round().astype('uint8')
    return png(n,n,rgba)
sizes=[16,24,32,48,64,96,128,256]
ptr=6+16*len(sizes)
index=struct.pack('<HHH',0,1,len(sizes))
data=b''
for n in sizes:
    b=draw(n)
    index+=struct.pack('<4BHHII',n%256,n%256,0,0,1,32,len(b),ptr)
    data+=b
    ptr+=len(b)
(root/'build'/'blindsea.ico').write_bytes(index+data)
(root/'checks'/'insignia.png').write_bytes(b)
