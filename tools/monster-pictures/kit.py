# StarNET monster pictures: the drawing kit. Everything is drawn once, on a 24 x 36 grid, and then fitted to each font size.
import math
import numpy as np
from PIL import Image, ImageDraw
W0,H0,S=24,36,8
class Pic:
    """Remembers what is drawn. c=1 paints, c=0 cuts out."""
    def __init__(s): s.ops=[]
    def P(s,*p,c=1): s.ops.append(('P',p,c)); return s                     # polygon
    def E(s,x,y,a,b=None,c=1): s.ops.append(('E',(x,y,a,b or a),c)); return s # ellipse: centre, radii
    def R(s,x,y,w,h,c=1): s.ops.append(('R',(x,y,w,h),c)); return s        # box that never gets thinner than a pixel
    def L(s,*p,w=1,c=1): s.ops.append(('L',(p,w),c)); return s             # line that never gets thinner than a pixel
    def M(s): s.ops.append(('M',0,0)); return s                            # mirror the left half to the right
    def F(s): s.ops.append(('F',0,0)); return s                            # flip everything so far
    def add(s,o,dx=0,dy=0,k=1,ky=None):                                    # put another drawing in, moved and scaled
        ky=ky or k
        for t,a,c in o.ops:
            if t=='P': a=tuple((x*k+dx,y*ky+dy) for x,y in a)
            elif t=='E': a=(a[0]*k+dx,a[1]*ky+dy,a[2]*k,a[3]*ky)
            elif t=='R': a=(a[0]*k+dx,a[1]*ky+dy,a[2]*k,a[3]*ky)
            elif t=='L': a=(tuple((x*k+dx,y*ky+dy) for x,y in a[0]),a[1]*k)
            else: raise ValueError('mirror and flip only work for a whole picture')
            s.ops.append((t,a,c))
        return s
    def out(s,W,H):
        sx,sy=W/W0,H/H0; im=Image.new('L',(W*S,H*S),0); d=ImageDraw.Draw(im)
        for t,a,c in s.ops:
            f=255*c
            if t=='P': d.polygon([(x*sx*S,y*sy*S) for x,y in a],fill=f)
            elif t=='E':
                x,y,rx,ry=a; rx=max(rx*sx,.6)*S; ry=max(ry*sy,.6)*S; x*=sx*S; y*=sy*S; d.ellipse((x-rx,y-ry,x+rx-1,y+ry-1),fill=f)
            elif t=='R':
                x,y,w,h=a; x0=math.floor(x*sx+.5); y0=math.floor(y*sy+.5); x1=max(x0+1,math.floor((x+w)*sx+.5)); y1=max(y0+1,math.floor((y+h)*sy+.5))
                d.rectangle((x0*S,y0*S,x1*S-1,y1*S-1),fill=f)
            elif t=='L':
                p,w=a; p=[(x*sx*S,y*sy*S) for x,y in p]; hw=max(w*min(sx,sy),1.05)*S/2
                for (x0,y0),(x1,y1) in zip(p,p[1:]):
                    n=math.hypot(x1-x0,y1-y0) or 1; u,v=-(y1-y0)/n*hw,(x1-x0)/n*hw
                    d.polygon([(x0+u,y0+v),(x1+u,y1+v),(x1-u,y1-v),(x0-u,y0-v)],fill=f)
                for x,y in p[1:-1]: d.ellipse((x-hw,y-hw,x+hw,y+hw),fill=f)
            else:
                m=np.array(im)
                if t=='M': h=m.shape[1]//2; m[:,m.shape[1]-h:]=m[:,:h][:,::-1]
                else: m=m[:,::-1]
                im=Image.fromarray(m.copy()); d=ImageDraw.Draw(im)
        return (np.asarray(im,float).reshape(H,S,W,S).mean((1,3))>=127).astype(np.uint8)
PICS={}
def new(n):
    assert n not in PICS,n
    PICS[n]=Pic(); return PICS[n]
def sheet(ids,path,names={},cols=14):
    s1,s2=3,3; cw,ch=24*s1+12*s2+18,36*s1+18; R=(len(ids)+cols-1)//cols
    im=Image.new('L',(cols*cw,R*ch),45); d=ImageDraw.Draw(im)
    for i,n in enumerate(ids):
        x,y=i%cols*cw+4,i//cols*ch; d.text((x,y+1),'%d %s'%(n,names.get(n,''))[:19],fill=200)
        for (w,h,sc,o) in((24,36,s1,0),(12,24,s2,24*s1+5)):
            im.paste(Image.fromarray(PICS[n].out(w,h)*255).resize((w*sc,h*sc),0),(x+o,y+14))
    im.save(path)
if __name__=='__main__':
    import os,re,sys
    here=os.path.dirname(os.path.abspath(__file__)); sys.modules['kit']=sys.modules['__main__']
    import beasts,people,machines
    r=open(here+'/../../lib/game/r_info.txt',encoding='latin1').read()
    sheet(sorted(PICS),sys.argv[1],{int(a):b for a,b in re.findall(r'(?m)^N:(\d+):(.*)',r)})
