# Pictures that were drawn by hand (in the folder "drawn"), and monsters that borrow the picture of another one.
# A hand-drawn picture is <monster number>-24x36.png, white on black, and if there is one also <monster number>-12x24.png.
import glob,os
import numpy as np
from PIL import Image
from kit import PICS
import beasts,people,machines
HERE=os.path.join(os.path.dirname(os.path.abspath(__file__)),'drawn','')
class Drawn:
    """Used pixel by pixel in the two sizes it was drawn for, and fitted to the other font sizes."""
    def __init__(s,n):
        s.src={}
        for f in glob.glob(HERE+'%d-*.png'%n):
            w,h=map(int,f[:-4].rsplit('-',1)[1].split('x')); a=(np.asarray(Image.open(f).convert('L'))>127).astype(np.uint8)
            x=(a.shape[1]-w)//2; assert a.shape[0]==h and x>=0 and a[:,:x].sum()+a[:,x+w:].sum()==0,f; s.src[w,h]=a[:,x:x+w]   # wider than it should be: only empty edges are cut off
    def out(s,W,H):
        if (W,H) in s.src: return s.src[W,H]
        k=min(s.src,key=lambda k:abs(k[0]/W-1)+abs(k[1]/H-1)); a=s.src[k]; h,w=a.shape
        b=np.kron(a,np.ones((H,W))).reshape(H,h,W,w).mean((1,3))       # how much of each new pixel is painted
        return (b>=.42).astype(np.uint8)
for n in sorted({int(os.path.basename(f).split('-')[0]) for f in glob.glob(HERE+'*.png')}): PICS[n]=Drawn(n)
# monster = whose picture it gets
LIKE={952:695, 948:380, 947:1022, 946:180,                                      # Bossk, Greedo, Zuckuss, Salacious Crumb
 818:1312, 1166:830, 819:628, 1074:764, 935:765,                                # Maul, Grievous, Dooku, Mace Windu, Old Ben
 950:949, 1029:1081, 373:215, 137:825, 138:860, 39:684, 517:826, 832:953, 838:1311, 1034:827, 441:712, 505:392, # 4-LOM, Sebulba, A'Yark, Garindan, Jodo Kast, Gonk, Dianoga, Zillo Beast, Terentatek, Jerjer, Barnok, Groo
 839:1151, 1272:1036, 1274:843, 1273:651,                                       # Igar, Gorax, Tempest 1, Dyer
 1275:765, 1276:1098, 1277:695,                                                 # Ninth Sister, Tolruck, Garnac
 831:1097, 857:735, 1280:686, 1279:573,                                         # Grand Inquisitor, Momin, Black Bishop, Ziton Moj
 1290:771, 851:1151, 856:827, 1286:1097, 1287:953, 1288:954, 1289:1011, 1282:598, 1284:987, 1285:651, # Palpatine, Thrawn, Veers, Fifth Brother, cloned Zillo Beast, Mas Amedda, Sly Moore, Lom Pyke, Moralo Eval, Partagaz
 1302:972, 1301:1076, 1300:1075, 1299:1305, 1298:1081, 1297:951, 1296:380, 1295:383, 1294:835, 1293:962, 1292:982, 1291:63, # Cad Bane, Aurra Sing, Embo, Latts Razzi, Twazzi, Rako Hardeen, Shahan Alama, Robonino, Cato Parasitti, Ione Marcy, Cassie Cryar, Bannamu
 1307:875, 1308:797, 1306:796, 1304:200}                                        # MagnaGuard Duelist, Scythe, Bonebreaker, Fang
for n,m in LIKE.items():
    if n not in PICS: PICS[n]=PICS[m]      # a hand-drawn picture always wins
