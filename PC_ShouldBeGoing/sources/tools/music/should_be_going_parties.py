"""Well, We Should Be Going: the five later parties, each with a piece for its last guest. The farewell of the garden party (should_be_going.py) goes along everywhere: as a waltz at the birthday, with sleigh bells,
as a polka for the conga, in minor for the castle, as a music box where there is no time. going_birthday, going_pepe (galop), going_xmas, going_santa (heavy march), going_newyear, going_oldyear (Auld Lang Syne, traditional, 1799),
going_castle, going_count (habanera with organ), going_parlour, going_death (a tango that would rather stay). Five layers each, see not_tired.py. should_be_going_parties.py [folder]"""
import not_tired as N; from not_tired import *
import should_be_going as G; from should_be_going import A1,A2,A3,HA,HA3,B,HB,C as CM,HC,DA,DB,LAY_MIX,oompah
ALL=ORC+' brasil acoustic chamber scherz'
GAIN.update({"going_birthday":{"lead":1.24,"deco":1.0,"drum":2.56,"bass":1.39,"box":1.22},"going_castle":{"lead":1.42,"deco":2.0,"drum":1.05,"bass":1.35,"box":1.2},"going_count":{"lead":1.64,"deco":1.06,"drum":0.69,"bass":1.04,"box":1.2},"going_death":{"lead":1.29,"deco":1.16,"drum":0.7,"bass":0.89,"box":1.23},"going_newyear":{"lead":1.49,"deco":2.3,"drum":1.96,"bass":0.73,"box":1.18},"going_oldyear":{"lead":1.21,"deco":0.98,"drum":1.25,"bass":1.38,"box":1.31},"going_parlour":{"lead":1.12,"deco":1.42,"drum":3.6,"bass":1.49,"box":1.28},"going_pepe":{"lead":1.58,"deco":2.2,"drum":1.11,"bass":1.56,"box":1.13},"going_santa":{"lead":0.9,"deco":2.2,"drum":1.08,"bass":0.96,"box":1.28},"going_xmas":{"lead":1.42,"deco":1.92,"drum":2.65,"bass":1.39,"box":1.26}})
# ---- the farewell in three four, and a trio
W1='g4:1 c5 d5 | e5:2 d5:1 | e5:1 f5 e5 | d5:1 c5 a4 | d5:2 a4:1 | b4:1 c5 b4 | d5:1 e5 d5 | b4:2 g4:1 | g4:1 c5 d5 | e5:2 d5:1 | e5:1 f5 g5 | a5:1 g5 e5 | f5:2 e5:1 | d5:1 c5 b4 | a4:2 b4:1 | a4:1 r r'; HW1='C C Am Am Dm G7 G7 G7 C C C7 Am Dm G7 Am Am'
W2='e5:3 | g5:2 f5:1 | e5:1 d5 c5 | a4:3 | f5:3 | a5:2 g5:1 | f5:1 e5 d5 | b4:3 | e5:3 | g5:2 c6:1 | a5:1 g5 a5 | f5:2 a5:1 | g5:1 f5 e5 | d5:2 g5:1 | c5:3 | r:3'; HW2='C C Am Am Dm Dm G7 G7 C C7 F F C G7 C C'
W3='a4:1 c5 e5 | a5:2 g5:1 | f5:1 e5 d5 | e5:3 | d5:1 f5 a5 | c6:2 b5:1 | a5:1 g#5 f5 | e5:3 | a4:1 c5 e5 | a5:2 g5:1 | f5:1 e5 d5 | c5:3 | f5:1 e5 d5 | c5:1 b4 a4 | g4:1 b4 d5 | g5:3'; HW3='Am Am Dm Am Dm Am E7 E7 Am Am Dm Am Dm Am G7 G7'
DW='r:3 | r:1 c6:.5 b5 a5 g5 | r:3 | r:1 a5:.5 g5 f5 e5 | r:3 | r:1 d6:.5 c6 b5 a5 | r:3 | r:1 g5:.5 a5 b5 d6 | r:3 | r:1 c6:.5 b5 a5 g5 | r:3 | r:1 e6:.5 d6 c6 a5 | r:3 | r:1 f5:.5 g5 a5 b5 | c6:.5 a5 e5 a5 c6 r | r:3'
# ---- a galop for clowns
P1='c6:.25 b5 bb5 b5 c6:.5 g5 e5 g5 c5 r | d6:.25 c#6 c6 c#6 d6:.5 a5 f5 a5 d5 r | g5:.5 g5 a5 b5 c6 b5 a5 g5 | f5:.25 e5 d5 e5 f5:.5 d5 b4 g4 g5 r | c6:.25 b5 bb5 b5 c6:.5 g5 e5 g5 c5 r | d6:.25 c#6 c6 c#6 d6:.5 a5 f5 a5 d5 r | e6:.5 c6 a5 f5 g5 b5 d6 b5 | c6:.5 g5 e5 g5 c5:1 r'; HP='C Dm G7 G7 C Dm F,G7 C'
# ---- under the tree
X1='e5:1 g5 g5:.5 f5 e5 d5 | e5:1 c5 c5:2 | f5:1 a5 a5:.5 g5 f5 e5 | f5:1 d5 d5:2 | g5:1 c6 b5 a5 | g5:1 e5 c5 e5 | f5:.5 e5 d5 f5 e5:1 d5 | c5:2 r:2'; HX='C C F Dm,G7 C,Am C F,G7 C'
DX='r:4 | r:2 c6:.5 e6 g6 r | r:4 | r:2 b5:.5 d6 f6 r | r:4 | r:2 e6:.5 d6 c6 r | r:4 | e6:.5 c6 g5 c6 e6:1 r'
# ---- at midnight
Y1='g5:.5 r g5 r a5 g5 e5 r | f5:.5 r f5 r g5 f5 d5 r | e5:.5 e5 r e5 f5 e5 d5 c5 | d5:.5 r g4 r b4 d5 g5 r | g5:.5 r g5 r a5 g5 e5 r | f5:.5 r f5 r g5 f5 d5 r | a5:.5 g5 f5 e5 f5 e5 d5 b4 | c5:1 r:.5 g4 c5:1 r'; HY='C G7 C,Am G7 C G7 F,G7 C'
L1='c5:1.5 c5:.5 c5:1 e5 | d5:1.5 c5:.5 d5:1 e5 | c5:1.5 c5:.5 e5:1 g5 | a5:3 a5:1 | g5:1.5 e5:.5 e5:1 c5 | d5:1.5 c5:.5 d5:1 e5 | c5:1.5 a4:.5 a4:1 g4 | c5:3 a5:1'; HL1='C G7 C,C7 F C G7 F,G7 C'
L2='g5:1.5 e5:.5 e5:1 c5 | d5:1.5 c5:.5 d5:1 a5 | g5:1.5 e5:.5 e5:1 g5 | a5:3 c6:1 | g5:1.5 e5:.5 e5:1 c5 | d5:1.5 c5:.5 d5:1 e5 | c5:1.5 a4:.5 a4:1 g4 | a4:3 g4:1'; HL2='C G7 C,C7 F C G7 F,G7 Am'
DL='r:3 c6:.5 b5 | r:4 | r:3 e6:.5 d6 | c6:1 a5 f5 r | r:3 c6:.5 b5 | r:4 | r:4 | c6:.5 g5 e5 g5 c6:1 r'
# ---- the farewell in minor
M1='e4:1 a4:.5 b4 c5:1.5 b4:.5 | c5:.5 d5 c5 b4 a4:1 f4 | b4:1 f4:.5 g#4 a4:1.5 g#4:.5 | b4:.5 c5 b4 a4 g#4:1 e4 | e4:1 a4:.5 b4 c5:1.5 b4:.5 | c5:.5 d5 e5 f5 e5:1 c5 | d5:1 c5:.5 b4 a4:1 g#4 | f4:2 r:.5 c5 b4 a4'; HM1='Am Am,F E7 E7 Am Am Dm,E7 F'
M3=M1[:M1.rindex('|')]+'| a4:1 r:.5 e4 a4:1 r'; HM3='Am Am,F E7 E7 Am Am Dm,E7 Am'
K1='e5:.5 c5 e5 c5 a5:1 e5 | d5:.5 b4 d5 b4 g5:1 d5 | c5:.5 a4 c5 a4 f5:1 c5 | b4:.5 c5 d5 b4 e5:1 r | e5:.5 c5 e5 c5 a5:1 c6 | b5:.5 g5 b5 g5 d5:1 g5 | f5:.5 e5 d5 c5 b4:1 e5 | a4:1 r:.5 e4 a4:1 r'; HK='Am G F E7 Am G Dm,E7 Am'
DM='r:4 | r:2 a5:.25 g#5 a5 b5 c6:.5 r | r:4 | r:2 e5:.25 f5 g#5 b5 d6:.5 r | r:4 | r:2 c6:.25 b5 a5 g5 e5:.5 r | r:4 | r:2 f5:.25 a5 c6 f6 e6:.5 r'
DK='a5:.5 r r:3 | g5:.5 r r:3 | f5:.5 r r:3 | r:2 e5:.5 g#5 b5 r | a5:.5 r r:3 | g5:.5 r r:3 | r:4 | r:2 a5:.5 e5 a5 r'
T1='e5:1.5 d#5:.5 e5:1 c5 | a4:3 r:1 | f5:1.5 e5:.5 d5:1 b4 | g#4:3 r:1 | e5:1.5 d#5:.5 e5:1 a5 | g5:1 f5:.5 e5 d5:1 f5 | e5:.5 d5 c5 b4 a4:1 g#4 | a4:2 r:2'; HT='Am Am Dm,E7 E7 Am,A7 Dm Am,E7 Am'
DT='r:2 r:.5 c6:.25 b5 a5:.5 r | r:1 e5:.5 a5 c6 b5 a5 r | r:4 | r:1 e5:.5 g#5 b5 d6 b5 r | r:4 | r:4 | r:4 | r:2 a5:.5 e6 a6 r'
def extra(R,who,text,dyn='mf',oct=0): R.tune(who,text,dyn,oct,'deco')
def birthday():
    R=Room('going_birthday','Eighty Candles',176,3,{'*':ALL},dict(lead='acc=1.1 cl=1.5 vln=1.2 fl=1.3 bsn=1.5',deco='glock=.7 picc=.8 tptm=1.0 vib=1.1',drum='kit=.5 tri=1.0 tamb=1.3',bass='cbp=1.35 tuba=.8 vlap=1.0 vlnp=1.0',**LAY_MIX))
    F=[(W1,HW1),(W2,HW2),(W3,HW3),(W1,HW1),(W2,HW2)]; W=[(('acc',0),),(('vln',0),('cl',0)),(('cl',-1),('bsn',-1)),(('fl',1),('acc',0)),(('vln',0),('acc',0))]
    for k,(m,ht) in enumerate(F):
        h=R.har(ht); R.bass.plucks(h,((0,'r'),),who=('cbp',),dyn='mf',lo=(33,)); R.bass.comp(h,(1,2),('vlap','vlnp'),'mp',55,74,.4)
        if k in (1,4): R.bass.figure('tuba',h,(0,'-','-'),1,'mp',lo=33)
        R.drum.hits('kit','c4',tuple(range(0,48,3)),'mp',.3); R.drum.hits('kit','d4',tuple(x+y for x in range(0,48,3) for y in (1,2)),'p',.3); R.drum.hits('tri','c5',tuple(range(0,48,6)),'mp',1)
        if k>2: R.drum.hits('tamb','c4',tuple(x+y for x in range(0,48,3) for y in (1,2)),'p',.3)
        for w,o in W[k]: R.tune(w,m,'mf',o,lane='t')
        extra(R,'glock' if k%2==0 else 'vib',DW if m is W1 else 'r:48','mf',0)
        if m is W2: extra(R,'picc','r:3 | r:3 | r:1 a5:.5 b5 c6 e6 | r:3 | r:3 | r:3 | r:1 b5:.5 c6 d6 f6 | r:3 | r:3 | r:3 | r:3 | r:1 f6:.5 e6 d6 c6 | r:3 | r:3 | c6:.5 e6 g6 e6 c6 r | r:3','mp')
        R.tune('cel',m,'mp',1,'box'); R.S['box'].figure('harp',h,(0,2,3),1,'p'); R.tune('whi',m,'p',0,'box',lane='w'); R.go(h)
    R.write()
def pepe():
    R=Room('going_pepe','Pepe Has Brothers',152,4,{'*':ALL},dict(lead='acc=1.0 xyl=1.0 cl=1.5 tpt=.7 picc=.8',deco='tbn=.9 boing=.8 tptm=1.1 glock=.6',drum='bd=.8 snr=.7 clash=.6 tri=.8',bass='tuba=1.0 vlap=1.0 vlnp=1.0 hrn=.7',**LAY_MIX),tr=2)
    F=[(P1,HP),(A1,HA),(P1,HP),(CM,HC),(A3,HA3),(P1,HP)]; W=[(('xyl',0),('cl',0)),(('acc',0),),(('picc',0),('acc',0)),(('cl',0),('xyl',0)),(('tpt',0),('acc',0)),(('xyl',0),('acc',0),('picc',0))]
    for k,(m,ht) in enumerate(F):
        h=R.har(ht); R.bass.figure('tuba',h,(0,'-',1,'-'),1,'mf',lo=33); R.bass.comp(h,(.5,1.5,2.5,3.5) if m is P1 else (1,3),('vlap','vlnp'),'mf',55,74,.3); R.drum.hits('bd','c2',tuple(range(0,32,2)),'mf',.5); R.drum.hits('snr','c4',tuple(x+.5 for x in range(32)) if m is P1 else tuple(range(1,32,2)),'mp',.25); R.drum.hits('clash','c4',(0,16,30),'mp',1)
        for w,o in W[k]: R.tune(w,m,'mf',o,lane='t')
        extra(R,'tbn','r:4 | r:4 | r:4 | r:2 g3:.5 a3 b3 r | r:4 | r:4 | r:4 | r:2 c4:.25 b3 bb3 a3 g3:.5 r' if m is P1 else 'r:32','f'); extra(R,'glock',DA if m in (A1,A3) else 'r:32'); R.deco.hits('boing','d2',(15,31),'mf',1); R.box(m,h,pad=False); R.tune('whi',m,'p',0,'box',lane='w'); R.go(h)
    R.write()
def xmas():
    R=Room('going_xmas','Just Popping in for the Goose',118,4,{'*':ALL},dict(lead='cl=1.5 vln=1.2 fl=1.3 acc=.9 hrn=1.0',deco='glock=.7 cel=1.3 bell=.25 harp=1.0',drum='slei=1.6 kit=.45 tri=.8',bass='cbp=1.35 vlap=1.0 vlnp=1.0 vla=.8',**LAY_MIX),sw=.09)
    F=[(X1,HX),(A1,HA),(X1,HX),(B,HB),(A3,HA3),(X1,HX)]; W=[(('cl',0),),(('vln',0),),(('fl',0),('cl',-1)),(('hrn',-1),('vln',0)),(('acc',0),('cl',0)),(('vln',0),('fl',0))]
    for k,(m,ht) in enumerate(F):
        h=R.har(ht); oompah(R.bass,h,55,74)
        if k in (3,5): R.bass.pad(h,'p','',who=('vla','vla'))
        R.drum.hits('slei','c4',tuple(range(0,32,1)),'mp',.5); R.drum.hits('slei','c4',tuple(x+.5 for x in range(1,32,2)),'p',.4); R.drum.hits('kit','c4',tuple(range(0,32,2)),'mp',.3); R.drum.hits('kit','d4',tuple(range(1,32,2)),'p',.3)
        for w,o in W[k]: R.tune(w,m,'mf',o,lane='t')
        extra(R,'glock',DX if m is X1 else DB if m is B else DA); R.deco.figure('harp',h,(0,2,3,4),1,'p')
        if k in (0,3): R.deco.hits('bell','c4',(0,16),'mp',3)
        R.box(m,h,pad=False); R.tune('whi',m,'p',0,'box',lane='w'); R.go(h)
    R.write()
def santa():
    R=Room('going_santa','Father Christmas Has Finished Work',108,4,{'*':ALL},dict(lead='tuba=1.15 bsn=1.6 tbn=.9 hrn=1.0 cl=1.3',deco='glock=.7 xyl=.9 tptm=1.1',drum='slei=1.5 bd=.9 snr=.6 timp=.8',bass='tbn=.7 hrn=.8 vcs=1.1 cbs=1.1',**LAY_MIX),tr=-2)
    F=[(X1,HX),(A1,HA),(CM,HC),(X1,HX),(B,HB),(A3,HA3)]; W=[(('tuba',-2),('bsn',-1)),(('bsn',-1),('cl',0)),(('tbn',-1),),(('hrn',-1),('tuba',-2)),(('tbn',-1),('cl',0)),(('tuba',-2),('bsn',-1),('cl',0))]
    for k,(m,ht) in enumerate(F):
        h=R.har(ht); R.bass.figure('cbs',h,(0,0,1,0),.5,'mf',lo=33); R.bass.comp(h,(1,3),('hrn','tbn'),'mf',48,65,.3); R.drum.hits('slei','c4',tuple(range(0,32,1)),'mf',.5); R.drum.hits('bd','c2',tuple(range(0,32,2)),'mf',.5); beat(R.drum,'snr',{'c4':'..x...x...x.x.x.'},32,vel=34); R.drum.hits('timp','c3',(0,8,16,24,30,31),'mf',.5)
        for w,o in W[k]: R.tune(w,m,'f',o,lane='t')
        extra(R,'glock' if k%2==0 else 'xyl',DX if m is X1 else DB if m is B else DA if m is not CM else 'r:32'); R.box(m,h,pad=False); R.tune('whi',m,'p',0,'box',lane='w'); R.go(h)
    R.write()
def newyear():
    R=Room('going_newyear','Five to Twelve',138,4,{'*':ALL},dict(lead='acc=1.1 tpt=.7 cl=1.5 vln=1.2 fl=1.2',deco='glock=.7 tptm=1.1 xyl=.9 tbn=.8',drum='kit=.6 tamb=1.3 bat=.6',bass='cbp=1.35 vio=1.1 tuba=.7',**LAY_MIX),tr=5)
    F=[(Y1,HY),(Y1,HY),(B,HB),(A1,HA),(Y1,HY),(CM,HC),(A3,HA3),(Y1,HY)]; W=[(('acc',0),),(('tpt',0),('acc',0)),(('vln',0),('cl',0)),(('cl',0),),(('acc',0),('fl',1)),(('cl',-1),('tpt',0)),(('vln',0),('acc',0)),(('tpt',0),('acc',0),('fl',0))]
    for k,(m,ht) in enumerate(F):
        h=R.har(ht); R.bass.plucks(h,((0,'r'),(1,'5'),(2,'o'),(3,'5')),who=('cbp',),dyn='mf',lo=(33,)); R.bass.comp(h,(.5,1.5,2.5,3.5),('vio','vio','vio'),'mf',52,70,.3); R.drum.hits('kit','c4',tuple(range(0,32)),'mf',.3); R.drum.hits('kit','d4',tuple(range(1,32,2)),'mf',.3); beat(R.drum,'kit',{'f5':'..x...x.'},32,vel=40)
        if m is Y1: R.drum.hits('tamb','c4',tuple(x+y for x in range(0,32,4) for y in (0,1,2,2.5,3)),'mp',.3)
        if k%2: R.bass.figure('tuba',h,(0,'-',1,'-'),1,'mp',lo=33)
        for w,o in W[k]: R.tune(w,m,'mf',o,lane='t')
        extra(R,'glock' if k%2 else 'tptm',DA if m is not B and m is not CM else DB if m is B else 'r:32','mf',0 if k%2 else -1)
        if m is Y1: extra(R,'tbn','r:4 | r:2 g3:.5 r g3 r | r:4 | r:2 g3:.5 a3 b3 r | r:4 | r:2 g3:.5 r g3 r | r:4 | r:2 c4:.5 g3 c4 r','f')
        R.box(m,h,pad=False); R.tune('whi',m,'p',0,'box',lane='w'); R.go(h)
    R.write()
def oldyear():
    R=Room('going_oldyear','The Old Year Won’t Go (after Auld Lang Syne)',112,4,{'*':ALL},dict(lead='bsn=1.6 tuba=1.1 vln=1.2 acc=1.0 hrn=1.0 cl=1.4',deco='glock=.7 xyl=.9 vib=1.1',drum='bd=.8 snr=.6 tri=.9 clash=.6 xyl=.5',bass='cbp=1.35 vlap=1.0 vlnp=1.0 vcs=.9',**LAY_MIX),tr=-3)
    F=[(L1,HL1),(L2,HL2),(A1,HA),(CM,HC),(L1,HL1),(L2,HL2)]; W=[(('bsn',-1),),(('tuba',-2),('bsn',-1)),(('cl',0),),(('acc',0),),(('hrn',-1),('vln',0)),(('vln',0),('acc',0),('tuba',-2))]
    for k,(m,ht) in enumerate(F):
        h=R.har(ht); oompah(R.bass,h,52,70)
        if k>3: R.bass.pad(h,'p','',who=('vcs',),lo=43,hi=58)
        R.drum.hits('bd','c2',tuple(range(0,32,2)),'mf',.5); R.drum.hits('xyl','c6',tuple(range(0,32,2)),'p',.1); R.drum.hits('xyl','g5',tuple(range(1,32,2)),'p',.1); beat(R.drum,'snr',{'c4':'..x...x...x.xx..'},32,vel=32)
        if k in (0,4): R.drum.hits('clash','c4',(0,),'mp',1)
        for w,o in W[k]: R.tune(w,m,'f' if k>3 else 'mf',o,lane='t')
        extra(R,'glock' if k%2==0 else 'vib',DL if m in (L1,L2) else DA if m is A1 else 'r:32'); R.box(m,h,pad=False); R.tune('whi',m,'p',0,'box',lane='w'); R.go(h)
    R.write()
def castle():
    R=Room('going_castle','Guests since 1723',112,4,{'*':ALL},dict(lead='lyr=1.2 bsn=1.6 ob=1.2 vln=1.1 cl=1.4',deco='xyl=.9 lyr=1.0 pnof=.8 harp=1.0',drum='bd=.7 tam=.35 tri=.8 timp=.7 kit=.4',bass='vcp=1.1 cbp=1.25 vlap=1.0 vlnp=1.0 vla=.8',**LAY_MIX),tr=2)
    F=[(M1,HM1),(K1,HK),(M1,HM1),(B,HB),(K1,HK),(M3,HM3)]; W=[(('bsn',0),('lyr',1)),(('ob',0),),(('vln',0),('lyr',1)),(('cl',0),),(('lyr',0),('bsn',-1)),(('vln',1),('ob',1))]
    for k,(m,ht) in enumerate(F):
        h=R.har(ht); R.bass.plucks(h,((0,'r'),(2,'5')),who=('cbp',),dyn='mf',lo=(33,)); R.bass.comp(h,(1,3) if m is not K1 else (.5,1.5,2.5,3.5),('vlap','vlnp'),'mp',52,72,.3)
        if k in (2,5): R.bass.pad(h,'p','',who=('vla','vla'))
        R.drum.hits('bd','c2',(0,8,16,24),'mp',.5); R.drum.hits('tri','c5',tuple(range(2,32,4)),'mp',1); R.drum.hits('timp','c3',(15,15.5,31),'p',.5); R.drum.hits('kit','d4',tuple(range(1,32,2)),'p',.3)
        if k==0: R.drum.hits('tam','c3',(0,),'p',4)
        for w,o in W[k]: R.tune(w,m,'mf',o,lane='t')
        extra(R,'xyl',DM if m in (M1,M3) else DK if m is K1 else DB); R.box(m,h,pad=False); R.tune('whi',m,'p',0 if m is B else 1,'box',lane='w'); R.go(h)
    R.write()
def count():
    R=Room('going_count','The Count Yawns',104,4,{'*':ALL},dict(lead='org=1.0 bsn=1.5 vln=1.1 cl=1.3',deco='xyl=.9 picc=.7 vib=1.0',drum='bd=.8 tam=.4 snr=.5 tamb=1.1 timp=.8',bass='vcs=1.0 cbs=1.1 vlap=1.0 vlnp=1.0',**LAY_MIX),tr=-2)
    F=[(T1,HT),(K1,HK),(M1,HM1),(T1,HT),(K1,HK),(M3,HM3)]; W=[(('org',0),),(('bsn',-1),('cl',0)),(('org',1),('vln',1)),(('vln',0),('org',-1)),(('cl',0),),(('org',1),('bsn',0))]
    for k,(m,ht) in enumerate(F):
        h=R.har(ht); R.bass.figure('cbs',h,(0,'-','-',2,0,'-',2,'-'),.5,'mf',lo=33); R.bass.comp(h,(0,1.5,2,3),('vlap','vlnp'),'mf',52,70,.3); R.drum.hits('bd','c2',tuple(x+y for x in range(0,32,4) for y in (0,1.5,2,3)),'mp',.4); R.drum.hits('tamb','c4',tuple(x+y for x in range(0,32,4) for y in (1.5,3,3.5)),'mp',.3); R.drum.hits('timp','c3',(0,16,31),'mf',.5)
        if k in (0,3): R.drum.hits('tam','c3',(0,),'mp',4)
        for w,o in W[k]: R.tune(w,m,'mf',o,lane='t')
        extra(R,'xyl' if k%2==0 else 'vib',DT if m is T1 else DM if m is not K1 else DK); R.box(m,h,pad=False); R.tune('whi',m,'p',0 if m is T1 else 1 if m is not K1 else 0,'box',lane='w'); R.go(h)
    R.write()
def parlour():
    R=Room('going_parlour','Somebody Rang',100,4,{'*':ALL},dict(lead='vib=1.3 cl=1.5 fl=1.3 vln=1.1 whi=1.0',deco='cel=1.3 glock=.6 harp=1.0',drum='xyl=.45 tri=.9 kit=.4',bass='cbp=1.35 vlap=1.0 vlnp=1.0 vln=.7 vla=.7',**LAY_MIX),tr=1,sw=.06)
    F=[(A1,HA),(CM,HC),(B,HB),(A3,HA3),(K1,HK),(A2,HA)]; W=[(('vib',0),),(('cl',0),),(('fl',0),('vib',0)),(('whi',0),('cl',-1)),(('cl',0),('vib',0)),(('vln',0),('fl',1))]
    for k,(m,ht) in enumerate(F):
        h=R.har(ht); R.bass.plucks(h,((0,'r'),(2,'5')),who=('cbp',),dyn='mf',lo=(33,)); R.bass.comp(h,(1.5,3.5) if k%2 else (1,3),('vlap','vlnp'),'mp',55,74,.4); R.bass.pad(h,'pp','',who=('vla','vla','vln'))
        R.drum.hits('xyl','c6',tuple(range(0,32,2)),'p',.1); R.drum.hits('xyl','a5',tuple(range(1,32,2)),'p',.1); R.drum.hits('tri','c5',tuple(range(3,32,8)),'p',1)
        if k>1: R.drum.hits('kit','d4',tuple(range(1,32,2)),'p',.3)
        for w,o in W[k]: R.tune(w,m,'mf',o,lane='t')
        extra(R,'cel',DB if m is B else DK if m is K1 else DA if m is not CM else 'r:32','mf',1 if m is not B else 0); R.deco.figure('harp',h,(0,2,3,4,3,2,3,4),.5,'p'); R.box(m,h,pad=False); R.tune('whi',m,'p',0,'box',lane='w'); R.go(h)
    R.write()
def death():
    R=Room('going_death','Death Stays for Cake',116,4,{'*':ALL},dict(lead='acc=1.15 vln=1.25 cl=1.4 bsn=1.5',deco='vib=1.0 xyl=.8 pnof=.9 picc=.7',drum='bd=.8 snr=.6 tamb=1.1 tam=.35',bass='cbp=1.35 vlap=1.1 vlnp=1.1 vcs=.9',**LAY_MIX))
    F=[(T1,HT),(K1,HK),(M1,HM1),(A3,HA3),(T1,HT),(B,HB),(M3,HM3)]; W=[(('acc',0),),(('cl',0),('bsn',-1)),(('vln',0),),(('acc',0),('cl',0)),(('vln',0),('acc',-1)),(('vln',0),('cl',0)),(('acc',1),('vln',1),('bsn',0))]
    for k,(m,ht) in enumerate(F):
        h=R.har(ht); R.bass.plucks(h,((0,'r'),(1,'5'),(2,'r'),(3,'5')) if k%2==0 else ((0,'r'),(1.5,'5'),(2,'r'),(3,'5')),who=('cbp',),dyn='mf',lo=(33,)); R.bass.comp(h,(0,1,2,3) if k%2==0 else (0,1.5,2,3),('vlap','vlnp'),'mf',52,70,.25)
        if k in (2,4,6): R.bass.pad(h,'p','',who=('vcs',),lo=43,hi=60)
        R.drum.hits('bd','c2',tuple(x+y for x in range(0,32,4) for y in (0,1,2,3)),'mp',.4); beat(R.drum,'snr',{'c4':'..............xx'},32,vel=36); R.drum.hits('tamb','c4',tuple(range(3,32,4)),'mp',.3)
        if k in (0,4): R.drum.hits('tam','c3',(0,),'p',4)
        for w,o in W[k]: R.tune(w,m,'mf',o,lane='t')
        extra(R,'vib' if k%2 else 'xyl',DT if m is T1 else DK if m is K1 else DA if m is A3 else DB if m is B else DM); R.box(m,h,pad=False); R.tune('whi',m,'p',0 if m in (T1,K1,A3,B) else 1,'box',lane='w'); R.go(h)
    R.write()
if __name__=='__main__':
    for f in (birthday,pepe,xmas,santa,newyear,oldyear,castle,count,parlour,death): f()
    import not_tired_floors as F; F.thrift()
