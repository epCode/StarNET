from core import *; from emblems import EM
CRISP=set('heal1 heal2 heal3 crate plus house battery note nil door lock wall exit dice hammer fast mug pistol gift'.split())
def put(g,e,x,y,w=8,h=8,c=0,top=None):
    if not e: return g
    e,_,st=e.partition(':'); k=e in CRISP
    if 'n' in st: g.R(x-1,y-1,w+2,h+2,0); return g.B(EM[e],x,y,w,h,1,k)
    if 'r' in st: g.R(x-1,y-2+(.0),w+2,1,0).R(x-1,y+h+1,w+2,1,0)
    if 'b' in st:
        for a,b in ((x-1,y-2),(x+w-1,y-2),(x-1,y+h),(x+w-1,y+h)): g.R(a,b,2,2,0)
    return g.B(EM[e],x,y,w,h,c,k)
def stim(e=None): # injector: plunger, canister with a label, needle
    g=G().R(3,0,6,2).R(5,2,2,1).R(1,3,10,1).R(0,4,12,12).R(2,16,8,1).R(4,17,4,2).R(5,19,2,3)
    if not e: g.R(2,6,8,8,0).R(3,9,6,4)
    return put(g,e,2,6)
def chip(e=None): # data card with a cut corner and contacts
    g=G().P([(0,3),(9,3),(12,6),(12,19),(0,19)])
    for x in (1,3,5,7,9): g.R(x+.0,16,1,2,0)
    if not e: g.R(2,6,5,1,0).R(2,8,8,1,0).R(2,10,8,1,0).R(2,12,6,1,0)
    return put(g,e,2,6)
def emitter(e=None): # hand-held emitter: prongs, square head, handle
    g=G().R(1,1,2,4).R(9,1,2,4).R(5,2,2,3).R(0,5,12,11).R(4,16,4,1).R(3,17,6,5).R(5,18,2,1,0).R(5,20,2,1,0)
    if not e: g.O(6,10.5,4,4,1,0).R(5,9.5,2,2,0)
    return put(g,e,2,6.5 if 0 else 7)
def module(e=None): # plug-in module: body with pins on both sides
    g=G().R(1,3,10,16)
    for y in (4,6,8,10,12,14,16): g.R(0,y,12,1)
    g.R(4,3,4,1,0)
    if not e: g.R(3,7,6,8,0).R(5,9,2,4)
    return put(g,e,2,7)
def gener(e=None): # field generator: round head on a pole with a foot
    g=G().E(6,6,6.2,6.2).R(5,12,2,8).R(3,14,6,1).R(1,20,10,2)
    if not e: g.O(6,6,4,4,1,0).R(5,5,2,2,0)
    return put(g,e,2,2)
def cuff(e=None): # wide bracelet, seen slightly from above
    g=G().E(6,6,6,3.1).R(0,6,12,10).E(6,16,6,3).E(6,6,4.6,1.8,0)
    if not e: g.R(5,11,2,4,0).R(4,12,4,2,0)
    return put(g,e,2,9)
def pend(e=None): # pendant on a chain
    g=G()
    for i,(x,y) in enumerate([(0,0),(1,2),(2,4),(3,6),(4,8)]): g.R(x,y,1,1).R(11-x,y,1,1)
    for (x,y) in [(0,1),(1,3),(2,5),(3,7)]: g.R(x+.0,y,1,1).R(11-x,y,1,1)
    g.E(6,15.5,6.2,6.2)
    if not e: g.O(6,15.5,4,4,1,0).R(5,14.5,2,2,0)
    return put(g,e,2,11.5 if 0 else 12)
def cube(e=None): # holocron cube
    g=G().R(1,4,10,14).R(0,5,12,12).R(5,4,2,1,0).R(5,17,2,1,0).R(0,10,1,2,0).R(11,10,1,2,0)
    if not e: g.P([(6,6),(10,11),(6,16),(2,11)],0).P([(6,9),(8,11),(6,13),(4,11)])
    return put(g,e,2,7)
def pyra(e=None): # holocron pyramid
    g=G().P([(6,0),(12,18),(0,18)]).R(0,19,12,2)
    return put(g,e,3,10,6,7)
def orb(e=None): # demolition charge: sphere with a switch
    g=G().R(4,2,4,1).R(5,3,2,2).E(6,12,6.2,7.4)
    if not e: g.R(0,11,12,1,0).R(5,8,2,2,0)
    return put(g,e,2,8)
def pack(e=None): # power pack
    g=G().R(2,1,2,2).R(8,1,2,2).R(1,3,10,16).R(1,5,10,1,0).R(3,20,6,1)
    return put(g,e,2,8)
def fruit(e=None): # cactus fruit
    g=G().R(5,1,2,3).R(3,2,2,1).R(7,2,2,1).E(6,12.5,6.1,8.6)
    if not e:
        for x,y in ((3,8),(8,8),(5,11),(2,13),(9,13),(5,15),(7,18),(3,17)): g.R(x,y,1,1,0)
    return put(g,e,2,9)
def suit(e=None): # full combat suit: helmet and chest plate
    g=G().B(mir("""
..####
.#####
.#####
.#....
.#####
..##.#
..####
......
######
######
######
######
######
#.####
#.####
#.####
#.####
#.####
..####
..####
.#####
.##..#"""),0,0)
    return put(g,e,2,9)
def dchip(e=None):
    g=G().P([(2,5),(10,5),(10,17),(2,17)])
    for i in range(3): g.R(3+2.5*i,3,1,2).R(3+2.5*i,17,1,2)
    for i in range(4): g.R(0,6+3*i,2,1).R(10,6+3*i,2,1)
    return put(g,e,2,7)
def brick(e=None): # blast charge: block with fuse wire and strap
    g=G().R(0,8,12,14).R(2,3,1,5).R(2,3,4,1).R(5,1,1,3).R(8,4,1,1).R(6,0,1,1).R(8,6,2,2)
    return put(g,e,2,11)
def jar(e=None): # jar with powder
    g=G().R(2,4,8,3).R(1,8,10,13).R(0,9,12,11).R(2,7,8,1,0)
    return put(g,e,2,11)
def bag(e=None): # satchel with a strap
    g=G().O(6,8,5.6,7,1).R(0,8,12,13).R(1,21,10,1).R(0,10,12,.99,0)
    return put(g,e,2,12)
def xtal(e=None): # force crystal
    g=G().P([(6,0),(12,6),(12,16),(6,22),(0,16),(0,6)])
    return put(g,e,2,7)
