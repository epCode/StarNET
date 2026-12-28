# reads a PCF bitmap font: returns dict encoding -> (width,rows as list of ints msb=left), ascent, descent, props
import struct
def read(path):
    d=open(path,'rb').read(); assert d[:4]==b'\x01fcp'
    n=struct.unpack('<I',d[4:8])[0]; T={}
    for i in range(n):
        t,f,s,o=struct.unpack('<4I',d[8+16*i:24+16*i]); T[t]=(f,s,o)
    def en(o): 
        f=struct.unpack('<I',d[o:o+4])[0]; return f,('>' if f&4 else '<')
    # properties
    props=[]
    if 1 in T:
        o=T[1][2]; f,e=en(o); np=struct.unpack(e+'I',d[o+4:o+8])[0]; p=o+8; L=[]
        for i in range(np): L.append(struct.unpack(e+'IBI',d[p:p+9])); p+=9
        p+= (4-np%4)%4; sl=struct.unpack(e+'I',d[p:p+4])[0]; p+=4; S=d[p:p+sl]
        g=lambda k:S[k:S.index(b'\0',k)].decode('latin1')
        props=[(g(a),g(v) if s else v) for a,s,v in L]
    # accelerators
    o=T[2][2] if 2 in T else T[256][2]; f,e=en(o); asc,desc=struct.unpack(e+'ii',d[o+12:o+20])
    # metrics
    o=T[4][2]; f,e=en(o); M=[]
    if f&0x100:
        c=struct.unpack(e+'H',d[o+4:o+6])[0]
        for i in range(c): M.append(tuple(x-128 for x in d[o+6+5*i:o+11+5*i]))
    else:
        c=struct.unpack(e+'I',d[o+4:o+8])[0]
        for i in range(c): M.append(struct.unpack(e+'hhhhhH',d[o+8+12*i:o+20+12*i])[:5])
    # bitmaps
    o=T[8][2]; f,e=en(o); c=struct.unpack(e+'I',d[o+4:o+8])[0]; off=struct.unpack(e+'%dI'%c,d[o+8:o+8+4*c])
    base=o+8+4*c+16; pad=1<<(f&3); bitmsb=bool(f&8); bytemsb=bool(f&4); unit=1<<((f>>4)&3)
    # encodings
    o=T[32][2]; f2,e2=en(o); a,b,r0,r1,dc=struct.unpack(e2+'5h',d[o+4:o+14]); E={}
    k=0
    for r in range(r0,r1+1):
        for q in range(a,b+1):
            g=struct.unpack(e2+'H',d[o+14+2*k:o+16+2*k])[0]; k+=1
            if g!=0xffff: E[r*256+q]=g
    out={}
    for enc,g in E.items():
        l,r,w,A,D=M[g]; bw=r-l; stride=((bw+7)//8+pad-1)//pad*pad; rows=[]
        for y in range(A+D):
            row=bytearray(d[base+off[g]+y*stride:base+off[g]+(y+1)*stride])
            if bitmsb!=bytemsb and unit>1: 
                for z in range(0,len(row),unit): row[z:z+unit]=row[z:z+unit][::-1]
            if not bitmsb: row=bytearray(int('{:08b}'.format(x)[::-1],2) for x in row)
            v=int.from_bytes(row,'big')>>(stride*8-bw) if bw else 0; rows.append(v)
        out[enc]=(w,l,r,A,D,rows)
    return out,asc,desc,props
def cell(g,W,H,asc):
    import numpy as np
    w,l,r,A,D,rows=g; a=np.zeros((H,W),np.uint8)
    for y,v in enumerate(rows):
        for x in range(r-l):
            if v>>(r-l-1-x)&1:
                yy=asc-A+y; xx=l+x
                if 0<=yy<H and 0<=xx<W: a[yy,xx]=1
    return a
