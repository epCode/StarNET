#!/usr/bin/env python3
"""Draws StarNET's item pictures and puts them into the 23 "tg" fonts.

    python3 make.py            rebuild fonts and lib/user/font-custom-*tg.prf
    python3 make.py sheet.png  only make an overview picture of all drawings

Needs python3 with numpy and Pillow, and bdftopcf.
Drawings: guns.py, melee.py (blades, clubs, tools), wear.py, misc.py. Carrier shapes (stim, chip..): carriers.py.
Effect symbols: emblems.py. Which item gets which picture: table.py.
"""
import glob,os,re,subprocess,sys,tempfile
import pcf
from table import *
from PIL import Image
FONTS=ROOT+'lib/xtra/posix_extra_fonts/tangar/'
def sheet(path,W=12,H=24,sc=3,cols=40):
    R=(len(ORDER)+cols-1)//cols; im=Image.new('L',(cols*(W*sc+6),R*(H*sc+6)),70)
    for i,n in enumerate(ORDER): im.paste(Image.fromarray(ICON[n].out(W,H)*255).resize((W*sc,H*sc),0),(i%cols*(W*sc+6)+3,i//cols*(H*sc+6)+3))
    im.save(path)
def bdf(path,name,W,H,asc,desc,old,new,copy):
    L=['STARTFONT 2.1','COMMENT Letters, terrain and creatures: Tangar Igroglaz, http://tangar.info (public domain)','COMMENT Item pictures (256 and up): made for StarNET','FONT '+name,'SIZE %d 96 96'%H,'FONTBOUNDINGBOX %d %d 0 %d'%(W,H,-desc),
       'STARTPROPERTIES 4','FONT_ASCENT %d'%asc,'FONT_DESCENT %d'%desc,'COPYRIGHT "%s"'%copy,'DEFAULT_CHAR 0','ENDPROPERTIES','CHARS %d'%(len(old)+len(new))]
    def ch(e,w,bw,bh,l,y,rows):
        n=(bw+7)//8; L.extend(['STARTCHAR C%04x'%e,'ENCODING %d'%e,'SWIDTH %d 0'%round(w*72000/96/H),'DWIDTH %d 0'%w,'BBX %d %d %d %d'%(bw,bh,l,y),'BITMAP']); L.extend('%0*X'%(n*2,v<<(n*8-bw)) for v in rows); L.append('ENDCHAR')
    for e in sorted(old): w,l,r,A,D,rows=old[e]; ch(e,w,r-l,A+D,l,-D,rows)
    for e,a in new: ch(e,W,W,H,0,-desc,[int(''.join(map(str,r)),2) for r in a])
    L.append('ENDFONT'); open(path,'w',encoding='latin1').write('\n'.join(L)+'\n')
def fonts():
    tmp=tempfile.mkdtemp()
    for f in sorted(glob.glob(FONTS+'*.pcf')):
        n=os.path.basename(f)[:-4]; F,asc,desc,props=pcf.read(f); F={e:g for e,g in F.items() if e<256}; W=max(g[0] for g in F.values()); H=asc+desc
        # the effect symbols are unreadable in fonts less than 8 pixels wide: plain shapes there
        new=[(CODE[k],ICON[need(k if W>=8 or '/' not in k else k.split('/')[0]+'/')].out(W,H)) for k in ORDER]
        bdf(tmp+'/x.bdf',n,W,H,asc,desc,F,new,str(dict(props).get('COPYRIGHT','')).replace('"',''))
        subprocess.run(['bdftopcf','-o',f,tmp+'/x.bdf'],check=True); print(n)
def mapping():
    out=['### Items you do not know yet','']+['U:%d:/%d # %s'%(t,CODE[U[t]],U[t].strip('/')) for t in sorted(U)]+['','### Items','']
    out+=['K:%d:/%d # %s'%(i,CODE[KIND[i]],NAME[i].replace('& ','').replace('~','').strip()) for i in sorted(KIND,key=lambda i:(TV.get(i,0),i))]
    for f in glob.glob(ROOT+'lib/user/font-custom-*tg.prf')+glob.glob(FONTS+'font-custom-*tg.prf'):
        s=open(f,encoding='latin1').read(); s=s[:s.index('### Items you do not know yet')]
        s=re.sub(r'(?m)^R:(\d+):(\d*)/(\d{3,}) ',lambda m:m[0] if int(m[3])<256 else 'R:%s:%s/%d '%(m[1],m[2],CODE[POSE.get(int(m[1]),'fruit/')]),s)
        open(f,'w',encoding='latin1').write(s+'\n'.join(out)+'\n')
if len(sys.argv)>1: sheet(sys.argv[1])
else: fonts(); mapping()
