# StarNET item pictures: small drawing kit. Everything is drawn on a 12 x 22 grid ("design pixels") and then fitted to each font size.
import numpy as np, math
from PIL import Image, ImageDraw
DW,DH,S=12,22,16
class G:
    def __init__(s): s.im=Image.new('L',(DW*S,DH*S),0); s.d=ImageDraw.Draw(s.im)
    def R(s,x,y,w,h,c=1): s.d.rectangle((round(x*S),round(y*S),round((x+w)*S)-1,round((y+h)*S)-1),fill=255*c); return s
    def P(s,pts,c=1): s.d.polygon([(x*S,y*S) for x,y in pts],fill=255*c); return s
    def E(s,cx,cy,rx,ry,c=1): s.d.ellipse(((cx-rx)*S,(cy-ry)*S,(cx+rx)*S-1,(cy+ry)*S-1),fill=255*c); return s
    def O(s,cx,cy,rx,ry,w=1,c=1): # ring
        m=Image.new('L',s.im.size,0); d=ImageDraw.Draw(m)
        d.ellipse(((cx-rx)*S,(cy-ry)*S,(cx+rx)*S-1,(cy+ry)*S-1),fill=255); d.ellipse(((cx-rx+w)*S,(cy-ry+w)*S,(cx+rx-w)*S-1,(cy+ry-w)*S-1),fill=0)
        s.im.paste(255*c,(0,0),m); return s
    def L(s,x0,y0,x1,y1,w=1,c=1):
        dx,dy=x1-x0,y1-y0; n=math.hypot(dx,dy) or 1; a,b=-dy/n*w/2,dx/n*w/2
        return s.P([(x0+a,y0+b),(x1+a,y1+b),(x1-a,y1-b),(x0-a,y0-b)],c)
    def B(s,art,x=0,y=0,w=None,h=None,c=1,crisp=False): # stamp pixel art
        a=arr(art); H,W=a.shape; m=np.kron(a,np.ones((16,16),np.uint8)) if crisp else smooth(a); im=Image.fromarray((m*255).astype(np.uint8)).resize((round((w or W)*S),round((h or H)*S)),0)
        s.im.paste(255*c,(round(x*S),round(y*S)),im); return s
    def out(s,W,H):
        sy=H/DH if H<DH or H>DH+2 else 1.0
        sx=min(W/DW,sy*1.36) if W/DW>1 or sy<1 else W/DW
        w=max(1,round(DW*sx)); h=max(1,round(DH*sy)); 
        a=np.asarray(s.im,np.float32)/255; ox=(W-w)//2; oy=(H-h+1)//2
        A=np.zeros((H,W)); I=np.pad(a.cumsum(0).cumsum(1),((1,0),(1,0)))
        ys=[round(i*DH*S/h) for i in range(h+1)]; xs=[round(i*DW*S/w) for i in range(w+1)]
        for j in range(h):
            for i in range(w):
                y0,y1,x0,x1=ys[j],ys[j+1],xs[i],xs[i+1]
                A[oy+j,ox+i]=(I[y1,x1]-I[y0,x1]-I[y1,x0]+I[y0,x0])/((y1-y0)*(x1-x0))
        return (A>=(0.5 if sx>=1 and sy>=1 else 0.45)).astype(np.uint8)
def arr(t):
    if not isinstance(t,str): return np.asarray(t,np.uint8)
    L=[l.strip() for l in t.strip('\n').split('\n')]; L=[l for l in L if l]; w=max(map(len,L))
    return np.array([[1 if (l+'.'*w)[i] in '#@' else 0 for i in range(w)] for l in L],np.uint8)
def mir(t): a=arr(t); return np.concatenate([a,a[:,::-1]],1)
def s2(a): # scale2x: smooth enlargement of pixel art
    H,W=a.shape; p=np.pad(a,1,mode='edge'); E=p[1:-1,1:-1]; B=p[:-2,1:-1]; Hh=p[2:,1:-1]; D=p[1:-1,:-2]; F=p[1:-1,2:]
    o=np.zeros((2*H,2*W),np.uint8); k=(B!=Hh)&(D!=F)
    o[0::2,0::2]=np.where(k&(D==B),D,E); o[0::2,1::2]=np.where(k&(B==F),F,E); o[1::2,0::2]=np.where(k&(D==Hh),D,E); o[1::2,1::2]=np.where(k&(Hh==F),F,E)
    return o
def smooth(a):
    a=a.astype(np.uint8)
    if a.size>1200: return np.kron(a,np.ones((4,4),np.uint8))
    b=s2(a); c=np.kron(b,np.ones((8,8),np.uint8)); return c
ICON={}      # name -> drawing
def icon(name,g): assert name not in ICON,name; ICON[name]=g; return g
def art(name,t,y=None,half=False,x=None):
    a=mir(t) if half else arr(t); H,W=a.shape; assert W<=12 and H<=22,(name,W,H)
    return icon(name,G().B(a,(12-W)//2 if x is None else x,(22-H+1)//2 if y is None else y))
def half(name,t,y=None): return art(name,t,y,True)
def sheet(names,path,sizes=((12,24),(24,36)),cols=20,scale=3):
    rows=[]; from PIL import ImageFont
    cw=max(W for W,H in sizes)*scale//(1 if len(sizes)==1 else 1)
    blocks=[]
    for W,H in sizes:
        sc=max(1,round(36*scale/ W/1.5)) if len(sizes)>1 else scale
        n=len(names); R=(n+cols-1)//cols; cw=max(W*sc+6,56); im=Image.new('L',(cols*cw,R*(H*sc+14)),40); d=ImageDraw.Draw(im)
        for i,k in enumerate(names):
            x=i%cols*cw; y=i//cols*(H*sc+14); d.text((x,y),k[:9],fill=150); im.paste(Image.fromarray(ICON[k].out(W,H)*255).resize((W*sc,H*sc),0),(x,y+12))
        blocks.append(im)
    w=max(b.width for b in blocks); im=Image.new('L',(w,sum(b.height for b in blocks)),0); y=0
    for b in blocks: im.paste(b,(0,y)); y+=b.height
    im.save(path)
