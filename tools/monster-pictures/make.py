#!/usr/bin/env python3
"""Puts the pictures of StarNET's named monsters into the "tg" fonts.

    python3 make.py            add them to the fonts and to lib/user/font-custom-*tg.prf
    python3 make.py sheet.png  only make an overview picture of all of them

Needs python3 with numpy and Pillow, and bdftopcf.
Drawings: beasts.py, people.py, machines.py. Hand-drawn PNG files and borrowed pictures: drawn.py. new(860) starts the picture of monster 860 in r_info.txt.
Everything that is already in the fonts stays as it is. The monsters come after the last item picture, so
run this again after new item pictures were added. Fonts less than 8 pixels wide keep their simple pictures.
"""
import glob,os,re,subprocess,sys,tempfile
HERE=os.path.dirname(os.path.abspath(__file__)); ROOT=os.path.join(HERE,'..','..','')
sys.path.append(os.path.join(HERE,'..','item-pictures'))
import pcf
from kit import PICS,sheet
import beasts,people,machines,drawn
FONTS=ROOT+'lib/xtra/posix_extra_fonts/tangar/'
NAME={int(a):b for a,b in re.findall(r'(?m)^N:(\d+):(.*)$',open(ROOT+'lib/game/r_info.txt',encoding='latin1').read())}
def last_item(prf): return max(int(c) for c in re.findall(r'(?m)^[KUF]:\d+:\d*/(\d+)',prf))
def codes(first):
    return {n:first+k for k,n in enumerate(sorted(PICS))} # one each, also for borrowed pictures: the game finds the monster's letter by it
def bdf(path,name,W,H,asc,desc,old,new,copy):
    L=['STARTFONT 2.1','COMMENT Letters, terrain and creatures: Tangar Igroglaz, http://tangar.info (public domain)','COMMENT Item and monster pictures (256 and up): made for StarNET','FONT '+name,'SIZE %d 96 96'%H,'FONTBOUNDINGBOX %d %d 0 %d'%(W,H,-desc),
       'STARTPROPERTIES 4','FONT_ASCENT %d'%asc,'FONT_DESCENT %d'%desc,'COPYRIGHT "%s"'%copy,'DEFAULT_CHAR 0','ENDPROPERTIES','CHARS %d'%(len(old)+len(new))]
    def ch(e,w,bw,bh,l,y,rows):
        n=(bw+7)//8; L.extend(['STARTCHAR C%04x'%e,'ENCODING %d'%e,'SWIDTH %d 0'%round(w*72000/96/H),'DWIDTH %d 0'%w,'BBX %d %d %d %d'%(bw,bh,l,y),'BITMAP']); L.extend('%0*X'%(n*2,v<<(n*8-bw)) for v in rows); L.append('ENDCHAR')
    for e in sorted(old): w,l,r,A,D,rows=old[e]; ch(e,w,r-l,A+D,l,-D,rows)
    for e,a in new: ch(e,W,W,H,0,-desc,[int(''.join(map(str,r)),2) for r in a])
    L.append('ENDFONT'); open(path,'w',encoding='latin1').write('\n'.join(L)+'\n')
def main():
    tmp=tempfile.mkdtemp()
    for f in sorted(glob.glob(FONTS+'*.pcf')):
        n=os.path.basename(f)[:-4]; F,asc,desc,props=pcf.read(f); W=max(g[0] for g in F.values()); H=asc+desc
        if W<8: continue
        prfs=[ROOT+'lib/user/font-custom-%s.prf'%n,FONTS+'font-custom-%s.prf'%n]
        first=last_item(open(prfs[0],encoding='latin1').read())+1; C=codes(first); F={e:g for e,g in F.items() if e<first}
        bdf(tmp+'/x.bdf',n,W,H,asc,desc,F,[(c,PICS[m].out(W,H)) for m,c in C.items()],str(dict(props).get('COPYRIGHT','')).replace('"',''))
        subprocess.run(['bdftopcf','-o',f,tmp+'/x.bdf'],check=True)
        for p in prfs:
            s=open(p,encoding='latin1').read()
            for m in sorted(C):
                l='R:%d:/%d # %s'%(m,C[m],NAME[m]); s,k=re.subn(r'(?m)^R:%d:.*$'%m,lambda _:l,s)
                if not k: s=s.replace('\n\n### Strong creatures','\n'+l+'\n\n### Strong creatures',1)
            open(p,'w',encoding='latin1').write(s)
        print(n)
if len(sys.argv)>1: sheet(sorted(PICS),sys.argv[1],NAME)
else: main()
