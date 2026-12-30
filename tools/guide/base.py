#!/usr/bin/env python3
"""Writes the first sections of each chapter of StarNET-Guide.txt out of the game's
own files, and lib/scpt/guide.lua, the names that the search in the game knows.

    python3 tools/guide/base.py && python3 tools/guide/build.py

build.py puts the other sections behind them, so always run both.
"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
def rd(f): return (ROOT / f).read_text(encoding='latin1')
def wr(f, s): (ROOT / f).write_text(s, encoding='latin1')
# gun_info[] of the game: sval -> voltage, drain, rate, range, handling, spread
_src = rd('src/server/tables.c')
_src = _src[_src.index('gun_type gun_info[] = {'):]
GUN = {int(r[0]): list(map(int, r[1:])) for r in re.findall(r'^\t\{(\d+), (\d+), (\d+), (\d+), (\d+), (\d+), (\d+)(?:, \d+)?\}', _src[:_src.index('\n};')], re.M)}
def parse(f):
    out=[];cur=None
    for l in rd(f).split('\n'):
        l=re.sub(r'^\$[A-Z_]+\$','',l)
        m=re.match(r'^N:(\d+):(.*)',l)
        if m: cur={'i':int(m[1]),'n':m[2],'D':[]}; out.append(cur); continue
        if cur is None or ':' not in l: continue
        k,v=l.split(':',1)
        if k=='D': cur['D'].append(v)
        elif len(k)==1: cur.setdefault(k,v)
    return out
clean=lambda n: re.sub(r'\s+',' ',n.replace('& ','').replace('~','')).strip()
def unc(s): return re.sub(r'\\255.','',s)
def diz(f,var):
    s=rd(f); s=s[s.index(var):]
    r=[]
    for m in re.finditer(r'\n"([^"]+)",\s*\n\s*\{(.*?)\},',s,re.S):
        L=[unc(x) for x in re.findall(r'"((?:[^"\\]|\\.)*)"',m[2])]
        r.append((m[1],[x for x in L if x]))
    return r
import textwrap
G=[];C=[]
def ch(no,title): C.append((no,title)); G.extend(['','='*79,f'({no}) {title}' if len(no)==1 else f'({no}) {title}','='*79 if len(no)==1 else '-'*79,''])
def sub(no,title): C.append((no,title)); G.extend(['',f'({no}) {title}','-'*79,''])
def p(t,ind=0):
    for para in t.strip().split('\n\n'):
        G.extend(textwrap.wrap(' '.join(para.split()),78,initial_indent=' '*ind,subsequent_indent=' '*ind)); G.append('')
def bl(items):
    for t in items: G.extend(textwrap.wrap(' '.join(t.split()),78,initial_indent='  * ',subsequent_indent='    '))
    G.append('')
def ent(n,L): G.append('- '+n); G.extend(textwrap.wrap(' '.join(L),74,initial_indent='    ',subsequent_indent='    ')); G.append('')

ch('0','Quickstart')
p("Everything you need for the first hour. The rest of the guide is for looking things up.")
sub('0.1','Getting into the game')
bl(["Start the server and the client with './play.sh' in the StarNET folder. It starts both for you.",
"Type an account name and a password of your choice. The first time, this creates your account.",
"In the character list press 'n' (or 'N' if it says so) for a new character. Pick a sex, a species and a class. A Human Soldier is the easiest start; a Gunslinger is the easiest start with a blaster.",
"You also pick a mode. 'Normal' gives you five lives and is the one to start with. 'One life' is what it says. 'Soloist' cannot trade with or team up with other players. 'Everlasting' can always come back, but never gets into the high scores. Once you have a character, 'Hellish' is offered too: one life, and everything is a lot harder."])
sub('0.2','The most important keys')
G.extend("""  number pad / arrows   move, and hit what stands in the way
  SHIFT + direction     run
  > and <               take a staircase down or up
  g                     pick something up
  i   e                 look at your backpack / your equipment
  w   t                 put something on / take it off
  F1                    fire your blaster at the nearest enemy
  F2                    use the Force on the nearest enemy (Jedi and Sith)
  F3                    use the stim marked @q1 (your first bacta)
  F6                    read the chip that is marked @r1 (your Short Hop)
  f                     fire: then a direction, or * and t to aim, or - for the
                        enemy you aimed at before
  v                     throw something
  q   r   E             use a stim / read a datachip or a holocron / eat
  a   u   z   A         use an emitter / field generator / module / other
  m                     use an ability (the Force, charges, traps)
  b                     look into a holocron
  G                     spend skill points
  I                     look at an item closely
  l   *                 look around / aim at an enemy (* next one, t take it)
  {                     mark an item for the F keys, for example with @q1
  M   L                 map
  C                     your character
  ~                     what you know: monsters, items, towns, dungeons
  R                     rest until you are better (R, then Enter)
  _                     drink or refill at a fountain
  T                     tunnel through rock, rubble
  :                     chat (only needed with other players)
  =                     options
  ?                     key list; press ? again for this guide
  CTRL+S or CTRL+Q      save and leave. The game also saves by itself.""".split('\n')); G.append('')
sub('0.3','The first hour')
bl(["You start in Anchorhead, a small and safe town. The numbers are shops: 1 General Store, 2 Armour Shop, 3 Weapon Shop, 4 Med Clinic, 5 Pharmacy, 6 Gadget Shop, 7 Black Market, 8 Cantina, 9 Holocron Dealer.",
"Put on everything you have ('w'), the glow rod too, and load a power pack: packs are worn, just like the blaster.",
"Buy two or three stims of Light Bacta and a few datachips of Short Hop. If you have credits left, buy a datachip of Speeder Recall. It brings you from a dungeon to town and back.",
"The farm cellars below Anchorhead are the first dungeon. Look for the '>' and press '>' on it.",
"See an enemy? Press F1 to shoot. If it comes too close, walk into it to hit it, or read a Short Hop with F6.",
"After each level press 'G' and spend your skill points. Pick two or three skills and stay with them.",
"Go back to town when your backpack is full. Selling is worth it.",
"When level 8 or 10 feels easy, go to the Womp Rat Dens or to Mos Eisley."])
sub('0.4','Tips that keep you alive')
bl(["Never fight at less than half of your health if you can leave.",
"A datachip of Short Hop jumps you a few steps, one of Escape Route takes you far away. Always carry both.",
"Do not go down faster than your own level at the beginning.",
"Droids do not feel pain, do not sleep and do not bleed. Ion weapons and ion packs hurt them most.",
"Krayt dragons spit acid, fire and worse. Bring the right protection or stay away.",
"If something invisible hits you, leave. Come back with something that lets you see it.",
"Look at an enemy with 'l' and at your knowledge about it with '~'."])
sub('0.5','Playing with friends')
p("StarNET is made for several players. One of you runs the server, the others start the client with the address: './starnet 192.168.1.20'. The server listens on port 18348. For people outside of your home, your router has to forward that port. SHIFT+P makes a party that shares experience.")
sub('0.6','The Dungeonmaster')
p("The account named 'Dungeonmaster' is the administrator. Create it first if you run a server for others, so nobody else gets it. It has commands like /help admin.")
sub('0.7','Where this game comes from')
p("StarNET is made out of TomeNET 4.9.3 (www.tomenet.eu), which was made by C. Blue, Mikael, Kurzel, the_sandman, Evileye, Jir, DarkGod and many others, and goes back to MAngband, PernAngband, Angband, Moria and Umoria. The old licence of those games still applies: you may copy and change it, but not make money with it. See the file COPYING.")
p("This is a fan project. Star Wars belongs to Lucasfilm. Nobody involved is connected to them.")
ch('1','The story')
p("Tatooine is a desert with two suns, and everything on it belongs to Jabba the Hutt: the water, the shops, the races, the people who owe him, and the people who hunt those who owe him. You are nobody, you have a cheap weapon, and you have had enough.")
sub('1.1','How to win')
p("You win by killing Jabba the Hutt. He sits at the bottom of his palace, 100 levels below the Dune Sea. The way to him is guarded by Boba Fett on level 99, and Jabba's door stays shut as long as Fett is alive.")
p("Whoever kills Jabba gets the title Crime Lord, because now everything on Tatooine belongs to you. Only his hammer and his crown are for Crime Lords alone. Everything else is for everybody.")
sub('1.2',"Jabba's Palace and the people in it")
p("The palace begins at dungeon level 40, so do not come here early. Each of Jabba's eight henchmen waits on a floor of his own. You do not have to beat all of them, but all of them are in your way.")
R={m['i']:m for m in parse('lib/game/r_info.txt')}
def lev(m): return int(m['W'].split(':')[0])
for i in (946,947,948,949,951,952,953,954,860,862):
    m=R[i]; G.append('  %-22s level %3d'%(clean(m['n']).split(',')[0],lev(m)))
G.append('')
sub('1.3','After the victory')
p("SPOILER: Stop reading here if you want to be surprised.")
p("When Jabba is dead, Docking Bay 94 in Mos Eisley is worth a visit. A ship stands there, and nobody else has a claim on it. With it you can fly to four planets: Endor, Kashyyyk, Mustafar and Coruscant. Each of them is a whole world of its own, with towns, stores, dungeons, bosses, enemies and items that exist nowhere else. The hardest place of all is the Death Star, and its shield is still up. The strongest enemy in the game is not Jabba. He lives on Coruscant, in a palace that is a lot bigger. Chapter 9 has everything about it.")
D={d['i']:d for d in parse('lib/game/d_info.txt')}
A={a['i']:a for a in parse('lib/game/a_info.txt')}
def boss(d):
    t=' '.join(v for k,v in d.items() if k=='F' )
    return t
draw=rd('lib/game/d_info.txt'); araw=rd('lib/game/a_info.txt')
def field(i):
    s=draw[re.search(r'^N:%d:'%i,draw,re.M).start():]; s=s[:s.index('\nN:')] if '\nN:' in s else s
    g=re.search(r'FINAL_GUARDIAN_(\d+)',s); w=re.search(r'\nW:(\d+):(\d+)',s)
    return clean(D[i]['n']),int(w[1]),int(w[2]),(R[int(g[1])]['n'] if g else '')
def dtab(L):
    for i in L:
        n,a,b,g=field(i); G.append('  %-26s levels %3d - %3d   %s'%(n,a,b,clean(g).split(',')[0]))
    G.append('')
sub('1.4','Losing')
p("When you die, you become a med drone: you can fly through walls but you cannot touch anything. Fly to a town and into the med clinic (4) and they put you back together, minus some experience. Your things stay where you died. You can come back five times, then it is over. If you have an extra-life item or a friend with a datachip of Life, that is much cheaper.")
ch('2','Species')
p("Your species decides your starting attributes and gives you a talent or two. Strong species need more experience for each level.")
RT=diz('lib/scpt/races.lua','__races_diz = {')
for n,L in RT: ent(n,L)
ch('3','Classes')
CT=diz('lib/scpt/classes.lua','__classes_diz = {')
for n,L in CT: ent(n,L)
sub('3.1','Jedi Masters and Sith Masters')
p("A Jedi who kills a Sith before reaching level 20 becomes a Jedi Master at level 20. A Sith who kills a Jedi before level 20 becomes a Sith Master. If you reach level 20 without it, you stay what you are for the rest of your life, also if you lose levels and reach level 20 again. Masters are a bit stronger in the Force, and there are holocrons that only Masters can learn from.")
p("Look for them on dungeon levels 12 to 20: the Sith acolyte (for a Jedi) and the fugitive Jedi (for a Sith). They only show up for those who need them. Both of them can fight, so do not go before level 14 or so.")
ch('4','Skills')
p("Every level gives you points to spend with 'G'. A skill can go up to 50, but never more than 1 or 2 above your own level. The factor behind a skill says how much one point is worth to you: a Jedi gets far less out of rifles than a Soldier. Some skills raise related skills a little.")
S=parse('lib/game/s_info.txt'); seen=set(); SK=[]
raw=rd('lib/game/s_info.txt')
for s in S:
    if s['i'] in seen or 'HIDDEN' in s.get('F','') or s['i'] in (13,32,33): continue
    seen.add(s['i']); SK.append(s['n']); G.append('.'+s['n']); G.extend(textwrap.wrap(' '.join(s['D']),74,initial_indent='    ',subsequent_indent='    ')); G.append('')
ch('5','The Force')
p("Jedi, Sith and Jedi Temple Guards use the Force, and Adventurers a little. You learn its techniques from holocrons. What you have learned stays with you, and you do not have to carry the holocron around.")
sub('5.1','Learning from a holocron')
bl(["Press 'b' to look into a holocron. It shows what the technique does, what it would do for you, and what it costs.",
"Press 'r' to learn from it. That takes skill points: 1 for the simplest techniques and up to 6 for the hardest. (It is 1 plus a twentieth of the base level. A Temple Guard pays one and a half times as much, an Adventurer twice as much.) What you learn in a temple costs none. Afterwards the holocron is dark and gone.",
"Every technique has a base level. It may be up to twice as high as your own level: at level 10 you can learn techniques of base level 20, at level 20 those of base level 40.",
"Jedi cannot learn what is for Sith, and the other way around. Temple Guards learn what Jedi learn, but no mind tricks. Adventurers learn what is for everybody, and also Healing, Protection and Lightning."])
sub('5.2','How strong is it?')
p("You do not put points into a technique. It grows with you. At the level where you can learn it first, it has power 1. Then it gets better quickly, but after about 20 levels it grows slower and slower. The simple techniques slow down the most, the highest ones hardly at all. So look for better ones: they overtake the old ones. No power is higher than 50. The skill Potency makes everything stronger, up to 40 percent. The skill The Force gives you more energy.")
p("The power of a technique, by its base level and your level:")
_d=rd('src/common/defines.h'); _first,_last=(int(re.search(r'#define FORCE_CURVE_%s\s+(\d+)'%n,_d)[1]) for n in ('FIRST','LAST'))
def force_curve(lev,base): # the same as in src/common/common.c
    x=max(100,lev*100-base*50); first=10000+_first*(100-base); fade=((50*(100+_first)-100*_last)//25)*(100-base)
    if fade>0: x=min(x,(first//2)*10000//fade)
    return max(100,min(5000,x*first//10000-(x*x//1000)*fade//100000))
_L=(1,10,20,30,40,50,75,99)
G.append('    your level   '+''.join('%5d'%l for l in _L))
for b in (1,20,40,60,80): G.append('    base %-8d'%b+''.join('%5s'%('-' if 2*l<b else force_curve(l,b)//100) for l in _L))
G.append('')
sub('5.3','Using the Force')
bl(["Press 'm' and choose 'Use the Force'. Press the letter of a technique to use it, or its CAPITAL letter to read about it.",
"F2 uses your basic attack on the nearest enemy: Shock for a Sith, Force Push for everybody else.",
"Force Push is there to keep enemies away. It throws one back by 2 to 7 squares, and up to four who stand behind him. Bosses fly half as far. Whoever is much stronger than you stands firm, and so does everything that never moves. A wall stops them. It hurts a little, too, but Force Blast and Force Hammer hurt far more.",
"/arf Force Push makes you use Force Push by yourself when an enemy is next to you, instead of your weapon. Every attack works. /arf - stops it. You can also press 'o' while you read about a technique.",
"Thick gloves get in the way, and nobody can use the Force while training Force Resistance.",
"Heavy armour gets in the way very soon: a Jedi or Sith can wear 10 lb, a Temple Guard 20 lb. Every pound more takes away a tenth of your energy and of your passive powers. No training helps against that."])
sub('5.4','Where to find holocrons')
bl(["The Holocron Dealer (9) sells simple ones, up to base level 10. What he has changes all the time.",
"Dungeons: they lie around or are dropped like other loot, but rarely.",
"Temples: long ago the Jedi and the Sith built temples in many places. About every fifth dungeon floor from level 5 on has one. Some are small, some have many rooms. Statues stand in them, guards still live there, and holocrons float above the altars. Step on an altar to see what its holocron holds.",
"In a temple of their own side, nobody attacks you: Jedi and Temple Guards are safe among the Jedi, and Sith among the Sith. They step aside when you walk into them, and you know their traps. Everybody else has to fight, also a Jedi in a temple of the Sith. Outside of a temple they are enemies as always, and other enemies can follow you in.",
"If you attack one of your own people there ('+' and a direction), all of them turn against you, for as long as this floor exists. A fight for a lightsaber form is something else: then only the one who steps out of the dark fights you, see 5.7.",
"Some temples have a champion. In a temple of your own side you can challenge him: walk into him and say yes, or just attack him. Then only he fights you, and the others watch. It is worth it.",
"Stasis chambers: tiny sealed rooms with one holocron and no guards. There is a way in, but you have to find it.",
"What you learn from an altar is free, and it is always something that you can use and don't know yet. The deeper the floor, the higher the technique. But a holocron teaches only one person. Then it falls to dust. In a party, decide who gets it.",
"Most of the techniques in the list below are only found in dungeons and temples. No shop has them.",
"Great Holocrons hold two or three techniques. They are very rare. You can learn from one again and again until everything in it is learned."])
sub('5.5','Passive powers')
p("A passive power is never switched on and costs no energy. Once you have it, it is a part of you, for good. This is what a Jedi or Sith has instead of heavy equipment. You can have each one only once, but it adds up with what you wear.")
bl(["They are only found on altars in temples and in stasis chambers, never in shops or in loot. Most altars hold a technique, few a passive power.",
"Each one costs a kyber crystal that you carry. Without one you can't open the holocron and have to leave it behind.",
"A passive power is found on dungeon levels around its own base level. The low ones are in low temples, the high ones far below. Two of them are much rarer than the others.",
"Heavy armour makes all of them weaker, see 5.3.",
"Press 'm' and choose 'Show passive powers' to see yours and what they do.",
"Adventurers can only have five, and only those that are not for Jedi or Sith alone."])
sub('5.6','Kyber crystals')
p("You can carry three of them. They stay with you when you die. Nobody sells them, but some shops pay a lot for one. One opens a passive power, and one goes into a lightsaber that you build, see 6.6. There are several ways to get one, and all of them are hard. People talk about them: listen to the rumours in the cantina, and read datachips of Rumours.")
sub('5.7','Lightsaber forms')
p("Forms are ways to fight with a lightsaber. They have nothing to do with the Force: everybody who trains Lightsaber Combat can use them. With a lightsaber in your hands they take the place of the stances.")
bl(["Nobody knows a form at the beginning. Look for drawings of a lightsaber fight in temples. Some teach you right away, and then they are gone. Others are guarded: you have to win a fight against an old Temple Guard or a Force ghost first. Those stay, and others can try, too.",
"Press 'm' and choose 'Change lightsaber form'. One form is on at a time. It costs nothing, but changing takes a turn.",
"You get better at a form by fighting in it. There are five ranks."])
FO=re.findall(r'__forms\[\d+\] = \{ "([^"]*)", "([^"]*)" \}',rd('lib/scpt/forms.lua'))
for n,d in FO: G.extend(textwrap.wrap(f'{n}: {d}',76,initial_indent='  * ',subsequent_indent='    '))
G.append('')
sub('5.8','All techniques')
p("In brackets: base level, the level you need to learn it, the skill points for a Jedi or a Sith if you learn it from a holocron that you carry, and the energy.")
F=[('Telekinesis','f_telekinesis','everybody'),('Force Speed','f_speed','everybody'),('Mind Tricks','f_mind','everybody but Temple Guards'),('Force Sense','f_sense','everybody'),('Lightsaber','f_saber','everybody'),('Healing','f_healing','Jedi, Temple Guards, Adventurers'),('Protection','f_protection','Jedi, Temple Guards, Adventurers'),('Lightning','f_lightning','Sith, Adventurers'),('Choke','f_choke','Sith'),('Rage','f_rage','Sith'),('Jedi Mastery','f_jedimaster','Jedi Masters'),('Sith Mastery','f_sithmaster','Sith Masters')]
SP=[]
SCH={'f_telekinesis':'TELEKINESIS','f_speed':'FORCE_SPEED','f_mind':'MIND_TRICKS','f_sense':'FORCE_SENSE','f_saber':'SABER','f_healing':'HEALING','f_protection':'PROTECTION','f_lightning':'LIGHTNING','f_choke':'CHOKE','f_rage':'RAGE','f_jedimaster':'JEDI_MASTERY','f_sithmaster':'SITH_MASTERY'}
TECH=[]
for f in list(SCH)+['f_found']:
    for m in re.finditer(r'add_spell \{(.*?)\n\}',rd(f'lib/scpt/{f}.lua'),re.S):
        b=m[1]; nm=re.search(r'\["name"\] = *\t*"([^"]*)"',b)[1]
        if nm=='Release Minds' or '["gone"]' in b: continue
        d=re.search(r'\["desc"\] = *\t*\{(.*?)\}',b,re.S)[1]
        TECH.append((re.search(r'\["school"\] = *\t*\{SCHOOL_(\w+)',b)[1],int(re.search(r'\["level"\] = *\t*(\d+)',b)[1]),nm,re.search(r'\["mana"\] = *\t*(\d+)',b)[1],' '.join(x.strip() for x in re.findall(r'"([^"]*)"',d)),'["passive"]' in b))
for m in re.finditer(r'^add_passive\("([^"]*)", SCHOOL_(\w+), (\d+), \{(.*?)\}\)',rd('lib/scpt/f_passive.lua'),re.M):
    TECH.append((m[2],int(m[3]),m[1],'0',' '.join(x.strip() for x in re.findall(r'"([^"]*)"',m[4])),True))
for n,f,who in F:
    G.append(f'- {n}: for {who}'); G.append('')
    for sch,lv,nm,mn,d,pas in sorted((t for t in TECH if t[0]==SCH[f]),key=lambda t:(t[5],t[1],t[2])):
        SP.append(nm); G.append(f'    {nm}  ('+(f'passive, base {lv}, from level {(lv+1)//2})' if pas else f'base {lv}, from level {(lv+1)//2}, {1+lv//20} point{"s" if lv>19 else ""}, energy {mn})')); G.extend(textwrap.wrap(d,72,initial_indent='      ',subsequent_indent='      '))
    G.append('')
ch('6','Weapons')
sub('6.1','Blasters')
p("A blaster needs a power pack. Both are worn ('w'). Fire with 'f'. Everybody can use a blaster, and every blaster hurts, no matter who fires it. But hitting something is hard, and gets harder with every square between you and the enemy. The skill Marksmanship and the skill Pistols or Rifles make you hit, and so does every +1 to hit. That is what to look for first. A fast blaster is great, too, but only for somebody who hits.")
p("There are only two kinds: pistols and rifles. Whatever is not a pistol is a rifle, from the carbine to the rocket launcher. Some rifles are special. Those marked 'heavy' slow you down until you are good with rifles. Those marked 'scope' are clumsy, but hardly care about distance, do twice the damage to somebody who sleeps, and half of it to somebody next to you. Bowcasters take a lot of strength to load.")
p("The blaster multiplies the damage of the pack, and big weapons drain more charges per shot. Cheap blasters are weak: the first ones have half the multiplier of later ones, or less. A legendary blaster is never weak, even if it is built on a cheap model.")
p("An ordinary blaster can be upgraded to +6 and no further. Only excellent ones, those with a name like 'of Accuracy', can get better than that.")
p("The table shows the dungeon level where a blaster starts to show up, the damage multiplier, hit and damage bonus, the charges for one shot, and the rate of fire. The rate of fire multiplies the shots per turn that you have from training: 3 shots per turn with a x1.5 gun make 4.5. Handling is how hard it is to aim at all, spread is how much accuracy each square of distance costs. With both, less is better. 'Accuracy' further down in this chapter tells you more. Press 'I' to inspect a blaster and see how often you would hit with it.")
K=parse('lib/game/k_info.txt')
bl_=[k for k in K if k.get('I','').startswith('19:')]
def pistol(k): sv=int(k['I'].split(':')[1]); return sv<20 or sv==84
def note(sv): return 'heavy' if 40<=sv<60 or sv==83 else 'scope' if 60<=sv<80 else ''
for t,w_ in (('Pistols',True),('Rifles',False)):
    G.append('  '+t); G.append('   %-26s %5s %4s %3s %3s %5s %5s %5s %6s'%('','level','mult','hit','dam','drain','rate','handl','spread'))
    for k in sorted([k for k in bl_ if pistol(k)==w_],key=lambda k:int(k['W'].split(':')[0])):
        P=k['P'].split(':'); I=k['I'].split(':'); d=' '.join(k['D']); sv=int(I[1]); g=GUN[sv]
        G.append(('   %-27s %4s %4s %3s %3s %5s %5s %5s %6s %s'%(clean(k['n']),k['W'].split(':')[0],'x%d'%g[0],('+' if int(P[2])>=0 else '')+P[2],('+' if int(P[3])>=0 else '')+P[3],g[1],'x%.1f'%(g[2]/10),g[4],g[5],note(sv))).rstrip())
    G.append('')
p("The blasters from level 90 up do not exist on Tatooine: "+', '.join(clean(k['n']) for k in sorted(bl_,key=lambda k:int(k['W'].split(':')[0])) if 90<=int(k['W'].split(':')[0])<127)+'.')
sub('6.2','Power packs')
for k in K:
    if k.get('I','').startswith('16:'):
        d=' '.join(k['D']); G.extend(textwrap.wrap(clean(k['n'])+' ('+k['P'].split(':')[1]+'): '+d,76,initial_indent='  * ',subsequent_indent='    '))
G.append('')
p("Packs show up about as often as arrows do in other games of this kind. An empty pack is gone.")
sub('6.3','Making power packs')
p("Smugglers and Gunslingers with Marksmanship 10 or more can make power packs out of rubble, and out of bones and skeletons. Press 'm' and choose the ability, then choose the material or a direction with rubble next to you. The better your skill, the better the packs.")
sub('6.4','Demolition charges')
p("A Demolitionist mixes two components into a charge, then chooses how big it is and how it goes off ('m'). Every pair of components makes something different: flash and plasma burn, radiation and smoke freeze, pulse and plasma make noise that stuns. Pure thermal is the strongest and the most expensive. Your lower skill of the two counts.")
sub('6.5','Close combat')
bl(["Vibroblades are light and fast and good for critical hits and backstabbing.","Polearms (gaffi sticks, force pikes, vibro-axes) hit hard but slowly.","Batons and clubs are in between, and some of them stun.","Lightsabers are the best weapons in the game in trained hands. Jedi, Sith and Temple Guards can bat blaster bolts away with them, and build their own, see 6.6.","Unarmed Combat needs empty hands and no heavy armour, and gets better with your level."])
sub('6.6','Your own lightsaber')
p("Jedi, Sith and Jedi Temple Guards can build a lightsaber of their own. It grows with you, so you never have to throw it away. Lightsabers that you find don't grow, but some of them can do things that yours can't. The legendary ones are the best of these.")
p("You need six things:")
bl(["A kyber crystal. You have to look for it, see 5.6. It uses up one of your three.",
"An emitter. About 1 in 100 things that you find in the Imperial Garrison, the Buried Shipwreck and the Old Mines is one. Or you buy one from the Jawas for 25,000 credits.",
"A lens (4,000 credits), a grip (1,500) and a power cell (3,000). Every Gadget Shop has them.",
"An old lightsaber. You take it apart, and yours gets its shape. Any one is good enough, even your Training Lightsaber, but not a legendary one. The Jawas always have some used ones."])
p("Then find an old forge. About one temple in three has one, and that makes about one dungeon floor in 18. You smell it when you walk in. Step on it and choose 'Build a lightsaber'. Jedi and Temple Guards pick the color of the blade: blue, green, yellow or purple. The blade of a Sith is always red.")
bl(["Its damage and its to-hit go up with your level, all by themselves. It keeps growing after level 50. Upgrades do nothing on it.",
"Nobody else can use it. You can't drop it, sell it or lose it, no thief takes it, nobody knocks it out of your hand, and you keep it when you die. A lieutenant can't break it and doesn't shrug it off.",
"You can change its shape later. Bring another old lightsaber to a forge, for example a double-bladed one, and choose 'Change its shape'. The old one is used up, and it costs 5,000 credits. Everything else about yours stays the same.",
"If you want to get rid of it, destroy it ('k'). It asks you once more. Then you can build a new one.",
"From level 30 on you can build a second, short one for your other hand, if you have the skill Dual-wield. It costs another crystal and all the other parts."])
G.append('  Shapes'); G.append('')
for a,b in [('Normal','for one hand or two, and with a second weapon.'),('Curved','hits more easily (+3) and has a few more critical hits (+2).'),('Crossguard','hits a bit harder, and you parry 3% more.'),('Short (shoto)','weaker, but light. The only one for the second hand.'),('Pike','for two hands. Hits harder, and you parry 5% more.'),('Double-bladed','for two hands. Hits hardest, but is heavy.')]:
    G.extend(textwrap.wrap(f'{a}: {b}',76,initial_indent='  * ',subsequent_indent='    '))
G.append('')
def own_strength(l,dd=0,ds=0): # the same as saber_grow() in src/server/ownsaber.c
    d,plus=(1+l*6//50,l*17//50) if l<=50 else (7+(l-50)//12,17+(l-50)//4)
    return max(1,d+dd)*(8+ds+1)+plus
p("The average damage of one hit against most enemies, without what your other gear adds:")
_L=(10,20,30,40,50,75,99)
G.append('    your level      '+''.join('%5d'%l for l in _L))
for n,a,b in (('normal, curved',0,0),('crossguard',0,1),('short',-1,0),('pike',1,0),('double-bladed',2,0)): G.append('    %-16s'%n+''.join('%5d'%own_strength(l,a,b) for l in _L))
G.append('')
p("Special parts: a lightsaber has a crystal, an emitter, a lens, a grip and a power cell. On level 10 you can replace one plain part with a special one, on level 20 a second one, and so on until all five are special on level 50. (The short one for your other hand can have two.) Special parts are in the shop of the Jawas in their trading camp, Salvaged Sabers. It always has about six of them, and they change. Some also lie around in dungeons, but rarely.")
p("At any forge, in the shop of the Jawas and at the Master Mechanic in Tosche Station you can install a part. That costs 5,000 credits, and you get the old part back. Only the first, plain crystal stays inside.")
OP={int(k['I'].split(':')[1]):k for k in K if k.get('I','').startswith('11:')}
OW={38:'Darth Maul, 1 in 3 the first time you beat him',46:'only in dungeons, very rare',47:'Count Dooku, 1 in 3 the first time you beat him',51:'General Grievous, 1 in 3 the first time you beat him',52:'costs one more kyber crystal',53:'costs one more kyber crystal',54:'costs one more kyber crystal',55:'costs one more kyber crystal'}
for i in range(35,56):
    k=OP[i]; d=' '.join(k['D']).replace(' It goes into a lightsaber that you built yourself.','')
    ent(clean(k['n']),[d+' ('+(OW.get(i) or '{:,} credits'.format(int(k['W'].split(':')[3])))+')'])
ent('Kyber Heart',['All of it: fire, ice, lightning and poison, and three more dice. Only after you have won, from the lightsaber smith on Coruscant, for 150,000 credits.'])
p("In the same places you can break down an excellent lightsaber that you don't need. It is gone then, but you get a part that holds its power, and you can install it in yours. If it has two powers, you get two parts. This works with nearly all of them. Fiery ones can't be moved, because every lightsaber burns already, and neither can those that are cursed. Nobody breaks down a legendary lightsaber.")
p("Which part holds which power:")
for a,b in [('Lens','Sharp, of Slay ..., of *Slay ...*'),('Crystal','Frozen, Shocking, Venomous, Acidic, Elemental, Chaotic. These cost no kyber crystal.'),('Grip','of Extra Attacks, of Spinning, (Defender), (*Defender*), Ugnaught'),('Power cell','of Life, Well-tuned, of Fury'),('Emitter','of Slaying, Phasing, of the Republic, of the Admiral, of the Krayt Riders, of Tosche Station')]:
    G.extend(textwrap.wrap(f'{a}: {b}',76,initial_indent='  * ',subsequent_indent='    '))
G.append('')
ch('7','Items')
names=[('Stims','you inject them. Bacta heals, others protect, speed you up or make you stronger.'),('Datachips','you read them. They map, teleport, identify, upgrade or explode.'),('Emitters','you point them at something.'),('Field generators','they work on everything around you.'),('Modules','like both of the above, but they recharge by themselves.'),('Cuffs and pendants','you wear two cuffs and one pendant.'),('Cactus fruit','you never know until you eat it.'),('Holocrons','you learn techniques of the Force from them, see 5.1.'),('Schematics','plans for custom droids that fight for you.'),('Glow rods and lamps','without light you cannot read, and you will not see it coming.')]
for a,b in names: G.extend(textwrap.wrap(f'{a}: {b}',76,initial_indent='  * ',subsequent_indent='    '))
G.append('')
p("Unknown items show what they look like (a 'humming field generator') until you try them or identify them. Items have levels: if the level is higher than yours, you cannot use it yet. Items that you find are yours.")
p("Better items have a name after them, for example a blaster 'of Accuracy'. Legendary items exist only once, and the best ones are guarded by bosses.")
p("Sabotaged items are worse than they look. A datachip of Bug Removal can help.")
ch('8','The world')
sub('8.1','Towns')
p("Five towns, from safe to dangerous. The more dangerous the surroundings, the better the shops.")
for n,t in [("Anchorhead","Where you start. Quiet, dusty, friendly. The farm cellars are below it."),("Tosche Station","A repair station with bored people and good power converters. The Smugglers' Tunnels start here."),("Mos Eisley","A big port town full of people you should not trust. The sewers are below it."),("Jawa Trading Camp","The Jawas sell everything they found, and some of it before you lost it. A shipwreck is buried nearby."),("Mos Espa","Podraces, gamblers and a big arena, with tunnels below.")]: ent(n,[t])
p("Datachips of Speeder Recall bring you between towns and dungeons that you have seen. You can also write where to go: /rec Mos Eisley, or /rec 14 10 with the numbers of a place on the map (~, then 0).")
sub('8.2','Dungeons')
p("Now and then a floor has an old temple of the Jedi or of the Sith on it, see 5.4.")
p("Dungeons outside of the towns are found somewhere in the desert. Ask around, read signs, or walk. The names on the right are their masters; most of them guard something special.")
dtab([4,27,24,16,1,19,29,26,18,22,17,7,10,25,2,23,20,9,3])
sub('8.3','The desert')
p("Leave a town by walking off the edge of the map. The desert gets more dangerous the farther you go. Nights are dark and there are more things around. Sandstorms make it hard to see and to shoot.")
sub('8.4','Useful places')
bl(["Med Clinic: heals, cures, repairs sabotage and brings back the dead.","Mayor's office: rewards for bounties. Type /xo for a contract.","Cantina: food, a bed, rumours, gambling.","Docking Bay 94 in Mos Eisley: an old hangar. Nothing to see."])
# --- Chapter 9 is written once and kept in a file, because hardly anything in it changes
_nine=(Path(__file__).resolve().parent / 'chapter9.txt').read_text().split('\n')
for _a,_b in zip(_nine,_nine[1:]):
    _m=re.match(r'^\((9(?:\.\d+)?)\) (.*)$',_a)
    if _m and set(_b) in ({'='},{'-'}): C.append((_m[1],_m[2]))
G.extend(_nine)
head=["","                               S t a r N E T","                             The complete guide","",'  Press / to search for a word, c to jump to a topic, for example "c Wookiee"',"  or \"c 6.1\". ESC leaves the guide.","","Contents",""]
con=['    (%s) %s'%(a,b) if len(a)>1 else '(%s) %s'%(a,b) for a,b in C]
head=head[:-1]
wr('StarNET-Guide.txt','\n'.join(head+con+['']+G)+'\n')
for i,l in enumerate(G):
    if len(l)>79: print('long',l)
q=lambda x:'"'+x.replace('\\','\\\\').replace('"','\\"')+'"'
def T(n,var,L): return f'{n} = {len(L)}\n{var} = {{\n'+''.join('    %s,\n'%q(x) for x in L)+'}\n\n'
from collections import OrderedDict
SP=list(OrderedDict.fromkeys(SP))
wr('lib/scpt/guide.lua','-- Names that the guide search (? then c) knows. Made from the game data.\n\n'+T('guide_races','guide_race',[n for n,_ in RT])+T('guide_classes','guide_class',[n for n,_ in CT])+T('guide_skills','guide_skill',['.'+x for x in SK])+T('guide_schools','guide_school',[n for n,_,_ in F])+T('guide_spells','guide_spell',SP))
print(len(G),len(SK),len(SP),len(RT),len(CT))
