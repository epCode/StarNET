# Which item gets which picture: <item number in k_info.txt>=<drawing> or =<effect symbol>[:n|r|b]
#   n = harmful (dark label), r = lines above and below, b = marks in the corners
import re,os
ROOT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','')
from core import *
import guns,melee,wear,misc; from carriers import *
CAR=dict(stim=stim,chip=chip,emit=emitter,mod=module,gen=gener,cuff=cuff,pend=pend,cube=cube,pyra=pyra,orb=orb,pack=pack,fruit=fruit,suit=suit,dchip=dchip,brick=brick,jar=jar,bag=bag,xtal=xtal)
KIND={}; U={}
def many(car,txt):
    for t in txt.split():
        i,e=t.split('='); assert int(i) not in KIND,i; KIND[int(i)]=e if e in ICON else car+'/'+e if car else e
stimT='''222=mug 223=mug:r 224=water 225=muscle 226=muscle:n 227=muscle:r 228=brain 229=brain:n 230=brain:r 231=scales 232=scales:n 233=scales:r 234=person 235=person:n 236=person:r 237=heal3
238=shield 240=heal2 241=heal3:r 242=heal2:r 419=heal2:b 420=sun 437=heal1 243=heart 253=heart:r 439=heart:n 244=up2 245=sleep:n 246=blind:n 247=mug:n 248=drop:n 415=skull:n 416=bomb:n 417=bomb
249=fast 250=slow:n 251=hand 252=hand:r 438=hand:n 254=quest:n 255=water:n 256=map 422=map:r 421=lens 257=sword 258=arms 259=crown 260=up2:r 261=flame 262=flake 263=eye 264=drop 265=drop:r 266=energy 921=energy:r
267=moon 268=shield:r 418=up 583=mask 1029=blood 909=note 892=dots 893=dots:r 894=spiral 895=spiral:r 901=wing'''
many('stim',stimT)
many('emit','''269=sun 271=flake 272=flame 273=wall 274=snake 275=heal2:n 276=fast:n 277=slow 278=spiral 279=stun 280=heart 281=door 282=dart 283=clone:n 284=fear 285=gust 286=trap 287=bolt:r 288=flake:r 289=flame:r 290=cloud
291=acid:r 292=quest 294=acid 295=flame:b 296=flake:b 297=atom 298=skull 299=rocket 566=nil 728=wall:r 813=bolt 913=beam''')
many('mod','''350=atom 351=exit 352=trap 353=lens 354=speeder 355=sun:r 356=sun 357=bolt 358=flake 359=flame 360=snake 361=slow 362=stun 363=heart 364=gust 365=key 366=bolt:r 367=flake:r 368=flame:r 369=acid:r 370=acid 371=map
372=note 373=heal3 374=heal2 375=dish 376=up2 377=fast 569=nil''')
many('gen','''300=trap 301=coin 303=exit:r 304=quake 305=paw:n 306=sun 307=bomb 308=star 309=fast:n 310=slow 311=stun 312=heal1 313=eye 314=fast 315=slow:n 316=exit 317=nobug 318=skull 319=heal3 320=ban 321=lens 322=moon:n 323=arms
324=burst 325=energy 326=note 327=shield 328=map 329=heal2 568=nil 902=note:r''')
many('cuff','''132=muscle 133=brain 134=heart 135=sword 136=fast 137=lens 138=jump:n 139=food 140=flame 141=flake 142=wing 143=drop 144=foot 145=muscle:n 146=flame:r 147=acid 148=flake:r 149=fear:n 150=brain:n 151=up 152=target
153=armor 154=sound:n 155=eye 156=lock 157=chain 158=gear 159=crown 160=lock:r 161=brain:r 162=arms 425=fear 426=moon 427=rad 428=energy 429=sound 430=spiral 431=wall 432=atom 433=sun 434=eye:r 435=star 436=arms:r
479=cu_gem 506=cu_plain 507=cu_spiral 508=cu_stud 509=cu_twin 510=cu_open 511=cu_runed 582=globe 770=water 567=gem 578=bolt 586=mask 755=up2 785=burst 809=target:r 810=person 890=moon:r''')
many('pend','''29=am_milk 163=brain 164=person 165=lens 166=jump:n 167=food 168=acid 169=gem 171=note 172=skull:n 467=bolt 468=scales 469=heal2 470=moon 471=sun 472=sword 473=hand 474=eye 475=food:r 477=am_shard 478=am_jewel
503=am_drop 504=star 505=am_beads 516=heart 521=ban 522=lock 523=shield 572=nil 779=snake 885=paw 887=fast 888=arms 889=sun:r 891=beam 896=flame 897=heal3 920=crown 927=moon:r 934=am_talis 935=drop 975=shield:r 979=arms:r''')
many('chip','''173=target 174=up 175=armor 176=lens 177=lens:r 178=talk 179=burst:n 180=nobug 181=star 182=flame 183=flake 184=paw:n 185=jump 186=exit:r 188=spiral 189=map 190=shield 191=nobug:r 192=coin 194=trap 197=exit 198=crate
199=crate:r 200=skull 201=eye 202=sound:n 203=trap:n 204=door 205=crown 206=battery 207=arms 208=moon:n 209=ban 210=food 211=droid 212=sword 213=sword:n 214=armor:r 215=armor:n 216=droid:n 217=note 218=note:r 219=note:b
220=speeder 221=bomb 446=rocket 564=nil 812=heart 814=blood 863=gear 881=house 898=dice 899=lens:b 900=bug 912=ban:n 914=globe 1031=coin:r''')
many('fruit','''1=blind:n 2=fear:n 3=spiral:n 4=star:n 5=drop 6=eye 7=fear 8=spiral 9=muscle:n 10=heart:n 11=heart 12=up2 13=brain:n 14=scales:n 15=drop:n 16=skull:n 17=lock:n 18=muscle 19=bug:n 20=heal2 815=ban''')
many('cube','330=hand 331=fast 332=spiral 333=eye 334=sword 335=heal2 336=shield 515=burst 738=star 848=talk 922=crown 957=armor 958=arms 959=globe 960=scales')
many('pyra','337=bolt 756=skull 763=flame 849=target 923=crown 956=star')
many('orb','''679=sun 680=cloud 681=energy 682=rad 683=star 684=burst 685=stun 686=drop 687=atom 688=flame 689=hammer 690=gravity 691=flake 692=acid 693=skull 694=slow 695=sound 696=dots 697=bomb 698=gust 699=beam''')
many('pack','1190=quake 1192=battery 1193=bolt 1194=target 1195=atom 1196=stun 1197=flame 1198=flake 1199=burst'); KIND[1191]='pack/'
many('suit','400=ban 401=bolt 402=flake 403=flame 404=drop 405=star 918=su_khide 406=mask 407=bomb 408=shield 409=sound 410=atom 411=scales 412=skull 929=su_crystal 930=su_kbone 931=rad 932=rocket 978=flake:r')
many('dchip','860=arms 861=foot 862=shield')
many('','''0=pile 577=focus 653=monster 1000=sp_seal 1028=sp_custom 1040=sp_quest 743=gi_a 744=gi_b 745=gi_c 746=gi_d 747=gi_e 748=gi_f
395=sk_human 396=sk_ugnaught 397=sk_togruta 398=sk_sullustan 459=sk_jawa 460=sk_ewok 461=sk_tusken 462=sk_gungan 463=sk_rodian 464=sk_trando 349=stimcase 389=crystal 390=crystal_s 345=spike
338=box_crate1 339=box_crate2 340=box_iron1 341=box_iron2 342=box_dura1 343=box_dura2 344=box_broken 787=pa_book 907=pa_dark 908=pa_news 976=pa_deed 977=pa_deed 992=pa_deed 993=pa_deed 994=pa_deed 995=pa_deed 1038=pa_deed 1039=pa_sign
383=ju_wood 517=ju_cell 534=ju_glass 655=ju_wrap 656=ju_wrap 657=ju_wrap 658=ju_wrap 659=ju_wrap 660=ju_wrap 726=ju_pot 727=ju_stick 786=to_climb 903=to_pick 905=to_lock 906=to_tarp 911=to_flint 916=to_wrap
381=ga_snow 879=ga_dame 880=ga_dame 926=ga_ball 936=ga_stone 937=ga_stone 938=ch_pawn 939=ch_king 940=ch_queen 941=ch_rook 942=ch_knight 943=ch_bishop 944=ch_pawn 945=ch_king 946=ch_queen 947=ch_rook 948=ch_knight 949=ch_bishop
450=disc_razor_s 451=disc_razor 648=disc_bone_s 649=disc_bone 650=disc_metal_s 651=disc_metal 1210=bolt_shot 1211=bolt_shot 1212=bolt_shot 1213=bolt_shot
1120=dl18 1121=rg4d 1122=dh17 1123=se14c 1124=s5 1125=defender 1126=dt12 1127=blurrg 1128=dc17 1129=se44 1130=x8 1131=glie 1132=a180 1133=se44c 1134=k16 1135=dt29 1136=dl44 1137=e5 1138=a280c 1139=e11 1140=ee4 1141=cr2 1142=dc15
1143=a280 1144=el16 1145=e11d 1146=f11d 1147=ee3 1148=stw48 1149=dc15a 1150=el16hfe 1151=rt97c 1152=t21 1153=dlt19 1154=e5c 1155=m45 1156=t21b 1157=dc15le 1158=fwmb10 1159=tl50 1160=fwmb10k 1161=cycler 1162=valken 1163=dlt20a
1164=e5s 1165=relby 1166=a280cfe 1167=dlt19x 1168=iqa11 1169=dlt19d 1170=nt242 1171=scatter 1172=ca87 1173=bowcaster 1174=rocketl 1175=de10 1176=dxr6
28=di_fpick 84=di_shovel 85=di_pshovel 86=di_fshovel 87=di_pick 88=di_hpick 89=di_vpick 1032=di_bpick
48=bl_ball 49=bl_whip 50=bl_flail 51=bl_flail2 52=bl_mace 53=bl_baton 54=bl_staff 55=bl_bone 56=bl_hbaton 57=bl_maul 58=bl_vhammer 399=bl_phammer 498=bl_mighty 529=bl_three 542=bl_club 915=bl_swhip 983=bl_rancor 984=bl_scourge
60=po_glaive 61=po_vaxe 62=po_fpike 63=po_riot 64=po_spear 65=po_trident 66=po_slance 71=po_scythe 72=po_scythe2 528=po_llance 537=po_hook 538=po_krayt 543=po_bspear 544=po_gaffi 551=po_halberd 552=po_haxe 553=po_hlance 985=po_hunt
30=sw_brokenknife 31=sw_heavyvibro 32=sw_curved 33=sw_desert 34=sw_broad 35=sw_short 36=sw_phrik 37=sw_long 38=sw_parry 39=sw_cutlass 40=sw_exec 41=sw_echani 42=sw_vibro 43=sw_knife 44=sw_rapier 45=sw_sabre 46=sw_duel 47=sw_brokenblade
524=sw_great 545=sw_ripple 546=sw_two 547=sw_trando 548=sw_greatblade 554=sw_hunt 721=sw_cortosis 777=sw_shadow 778=sw_beskad
59=ax_gaffi 67=ls_great 68=ls_battle 69=ls_heavy 70=ls_broad 385=ls_exec 1100=ls_train 1101=ls_worn 1102=ls_shoto 1103=ls_std 1104=ls_curved 1105=ls_dual 1106=ls_double 1107=ls_cross 1108=ls_trainpike 1109=ls_pike 1110=ls_electrum 1111=ls_great 1112=ls_black
91=bo_sandal 92=bo_leather 93=bo_armour 884=bo_magnet 1030=bo_smoke 125=gl_leather 126=gl_gaunt 127=gl_spiked 886=gl_pilot
94=he_cap 95=he_pilot 96=he_trooper 97=he_steel 413=he_krayt 967=he_beskar 972=he_hat 981=he_goggles 988=he_cortosis 98=cr_command 99=cr_tactic 100=cr_target 378=cr_officer 499=cr_iron
122=sh_deflect 128=sh_hide1 129=sh_hide2 130=sh_dura1 131=sh_riot 414=sh_krayt 882=sh_tusken 986=sh_beskar 987=sh_cortosis 90=cl_camo 123=cl_plain 124=cl_shadow 531=cl_wool 883=cl_fur 917=cl_party
101=ar_robe 102=ar_rags 103=ar_pvest 104=ar_rvest 105=ar_leather 106=ar_stud 107=ar_scale 535=ar_bantha 536=ar_snake 557=ar_cord 558=ar_flight 559=ar_pcoat 561=ar_stone 646=ar_rider 933=ar_eopie 955=ar_shirt 968=ar_smock 969=ar_tunic 970=ar_gown 971=ar_ltunic 973=ar_mesh 1004=ar_costume
108=ha_plastoid 109=ha_scout 110=ha_rusty 111=ha_rscout 112=ha_infantry 113=ha_composite 114=ha_half 115=ha_lamellar 116=ha_trooper 117=ha_htrooper 118=ha_cortosis 119=ha_beskar 120=ha_bweave 121=ha_layered 170=ha_double 518=ha_hcortosis 526=ha_splint 556=ha_woven
961=ha_bscale 962=ha_hbeskar 963=ha_ribbed 964=ha_cscale 965=ha_hcortosis 966=ha_cribbed
346=li_rod 347=li_lantern 476=li_holo 500=li_glow 501=li_star 502=li_kyber 525=li_head 527=li_ever 530=li_klant 647=li_stone 652=li_anchor 661=li_phial 675=li_scope
549=tr_dart 550=tr_bolt 555=tr_auto 560=tr_gas 562=tr_chip 563=tr_gadget 839=ke_key 840=ke_guild 850=dr_scrap 851=dr_copper 852=dr_iron 853=dr_alu 854=dr_silver 855=dr_gold 856=dr_beskar 857=dr_cortosis 858=dr_arm 859=dr_leg 348=fuel
21=fo_bar 22=fo_gourd 23=fo_jerky 24=fo_melon 25=fo_ration 26=fo_mug 27=fo_glass 382=fo_mug2 514=fo_pill 701=fo_leaf 807=fo_biscuit 841=fo_potato 842=fo_cabbage 843=fo_carrot 844=fo_beet 845=fo_squash 846=fo_corn
480=cr_copper 481=cr_silver 482=gm_oval 483=gm_amber 484=gm_beads 485=gm_sq 486=gm_round 487=gm_drop 488=gm_jade 489=cr_gold 490=gm_long 491=gm_tri 492=gm_hex 493=gm_brill 494=gm_emerald 495=cr_scraps 496=gm_corusca 497=cr_ingot
816=die1 817=die2 818=die3 819=die4 820=die5 821=die6''')
many('brick','702=burst 703=burst:r 704=target 705=quake 706=skull 707=flame 708=flame:r 709=wall 710=door 711=dots 712=arms 713=sun 714=hammer 715=hammer:r 716=dig')
many('jar','718=gear 719=quest 730=flame 731=gem 732=cloud 733=bolt 734=acid 735=acid:r 736=drop 737=skull')
many('bag','452=atom 512=trap 513=bolt 520=heal2 540=food')
many('xtal','996=energy 997=target 998=eye'); many('cube','380=sun 974=gem'); many('pyra','379=moon 384=atom 447=heart')
KIND[757]=KIND[1002]='cube/'
many('','''391=sk_broken 392=sk_bone 393=sk_canine 394=sk_rodent 448=to_grind 904=to_belt 729=ch_coal 449=ch_chips 717=flask_acid 1001=cube_blank 1003=cube_blank2
453=chest_wood1 454=chest_wood2 455=chest_iron1 456=chest_iron2 457=chest_steel1 458=chest_steel2''')
def need(n):
    if n not in ICON:
        c,e=n.split('/'); icon(n,CAR[c](e or None))
    return n
for i in KIND: need(KIND[i])
# what an item looks like while you do not know what it does (by family), and the look of disguised enemies
U={45:'cuff/',40:'pend/',55:'gen/',65:'emit/',66:'mod/',67:'mod/',70:'chip/',71:'stim/',72:'stim/',80:'fruit/',23:'sw_long',35:'cl_plain',6:'focus',100:'cr_copper'}
for t in U: need(U[t])
NAME={}; TV={}; cur=None
for l in open(ROOT+'lib/game/k_info.txt',encoding='latin1'):
    m=re.match(r'^(?:[$%][^$!]*[$!])*([NI]):(.*)$',l)
    if not m: continue
    if m[1]=='N': cur,n=m[2].split(':',1); cur=int(cur); NAME.setdefault(cur,n.strip())
    elif cur is not None and cur not in TV: TV[cur]=int(m[2].split(':')[0])
MISS=[(i,NAME[i],TV[i]) for i in NAME if i not in KIND]; EXTRA=[i for i in KIND if i not in NAME]
ORDER=[]
for t in sorted(U):
    if U[t] not in ORDER: ORDER.append(U[t])
for i in sorted(KIND,key=lambda i:(TV.get(i,0),i)):
    if KIND[i] not in ORDER: ORDER.append(KIND[i])
CODE={n:256+k for k,n in enumerate(ORDER)}
# enemies that pose as items
POSE={185:'box_crate1',531:'orb/bomb',627:'orb/bomb'}
