"""Not Tired At All: one tune for a whole house. A taunt every child can sing ("not tired at all, not tired at all") that ends in a yawn (the line sinking by semitones in the fourth bar).
Every room has it in a style, a key and a pace of its own, and in five layers of equal length that a game can switch on and off one by one:
  <room>_lead the tune, _deco answers and runs, _drum, _bass bass and chords, _box a music box that still has the tune when everybody else is asleep
parlour swing, kitchen samba on pots, hall toy march, pantry waltz with accordion, library minor and mysterious then bright, bommel the giant; and title, clock, jingles. <room>.cho: bar by bar the chords, for things
that want to snore in tune. not_tired.py [folder]"""
import the_usual as U; from the_usual import *
import re
GAIN=dict(parlour=dict(lead=1.27,deco=3.1,drum=2.2,bass=1.26,box=1.25),kitchen=dict(lead=1.38,deco=1.57,drum=1.86,bass=.89,box=1.38),hall=dict(lead=1.9,deco=1.7,drum=1.15,bass=2.9,box=1.2),pantry=dict(lead=1.4,deco=2.0,drum=2.6,bass=1.2,box=1.34),
  library=dict(lead=1.5,deco=1.0,drum=2.8,bass=.98,box=1.15),bommel=dict(lead=1.15,deco=1.5,drum=.95,bass=1.0,box=1.15))
LAY=('lead','deco','drum','bass','box')
# ---- the tune in C: A the taunt with its yawn, B the lullaby hidden in it, C on tiptoe
A1='g5:.5 g5 e5 a5 g5:1 e5 | f5:.5 f5 d5 g5 f5:1 d5 | g5:.5 g5 e5 a5 c6:1 b5:.5 a5 | g5:1 f#5:.5 f5 e5:1 r | a5:.5 a5 f5 b5 a5:1 f5 | g5:.5 g5 e5 a5 g5:1 e5 | f5:.5 e5 d5 e5 f5 d5 b4 d5 | c5:1 r:.5 g4 c5:1 r'
A2='g5:.5 g5 e5 a5 g5:1 e5 | f5:.5 f5 d5 g5 f5:1 d5 | g5:.5 g5 e5 a5 c6:1 b5:.5 a5 | g5:1 f#5:.5 f5 e5:1 r | a5:.5 a5 f5 b5 c6:1 a5 | g5:.5 e5 c6 b5 a5:1 g5 | f5:.5 e5 d5 e5 f5 g5 a5 b5 | c6:1 r:.5 g5 c6:1 r'
B1='c6:2 a5:1 f5 | g5:1.5 a5:.5 g5:1 e5 | f5:1.5 g5:.5 f5:1 d5 | e5:3 r:1 | c6:2 a5:1 f5 | g5:1.5 a5:.5 b5:1 c6 | d6:1.5 c6:.5 b5:1 a5 | g5:2 r:2'
C1='a4:.5 r c5 r e5 r d#5 r | e5:1 d5:.5 c5 b4:1 r | g4:.5 r b4 r d5 r c#5 r | d5:1 c5:.5 b4 a4:1 r | f4:.5 r a4 r c5 r b4 r | c5:1 d5:.5 c5 a4:1 r | d5:.5 r f#5 r a5 r g5 r | g5:.5 f5 d5 b4 g4:1 r'
HA1='C G7 C,Am G7,C F C Dm7,G7 C'; HA2='C G7 C,Am G7,C F C,Am Dm7,G7 C'; HB='F C Dm C F C,Am D7,G7 G7'; HC='Am E7 G G,Am F Am D7 G7'
# answers in the holes of the tune: bar 4 (somebody yawns) and bar 8
DA='r:4 | r:4 | r:4 | r:2 r:1 c6:.25 b5 bb5 a5 | r:4 | r:4 | r:4 | r:1 e5:.5 r r:1 g5:.25 a5 b5 c6'
DB='r:3 f5:.25 a5 c6 f6 | r:3 e5:.25 g5 c6 e6 | r:3 d5:.25 f5 a5 d6 | r:1 g5:.5 e5 c5 e5 g5 c6 | r:3 f5:.25 a5 c6 f6 | r:4 | r:4 | r:1 g5:.5 r d5 r b4 r'
KS='g5:.5 g5 r e5 a5 g5 r e5 | f5:.5 f5 r d5 g5 f5 r d5 | g5:.5 g5 r e5 a5 c6 b5 a5 | g5:.5 r f#5 f5 r e5 r:1 | a5:.5 a5 r f5 b5 a5 r f5 | g5:.5 g5 r e5 a5 g5 r e5 | f5:.5 e5 r d5 e5 f5 d5 b4 | c5:.5 r g4 r c5 r:1.5'
M1='e5:.5 e5 c5 f5 e5:1 c5 | d5:.5 d5 b4 e5 d5:1 b4 | e5:.5 e5 c5 f5 a5:1 g5:.5 f5 | e5:1 d#5:.5 d5 c5:1 r | f5:.5 f5 d5 g5 f5:1 d5 | e5:.5 e5 c5 f5 e5:1 c5 | d5:.5 c5 b4 c5 d5 b4 g#4 b4 | a4:1 r:.5 e4 a4:1 r'; HM='Am E7 Am,F E7,Am Dm Am E7 Am'
W1='g5:1 g5 e5 | a5:1 g5 e5 | f5:1 f5 d5 | g5:1 f5 d5 | g5:1 g5 e5 | a5:1 c6 b5 | a5:1 g5 f5 | e5:3 | a5:1 a5 f5 | b5:1 a5 f5 | g5:1 g5 e5 | a5:1 g5 e5 | f5:1 e5 d5 | f5:1 d5 b4 | c5:1 e5 g5 | c6:2 r:1'; HW='C C G7 G7 C Am F C F G7 C C Dm G7 C C'
WB='c6:2 a5:1 | f5:3 | g5:2 a5:1 | e5:3 | f5:2 g5:1 | d5:3 | e5:3 | r:3 | c6:2 a5:1 | f5:3 | g5:2 b5:1 | c6:3 | d6:2 c6:1 | b5:2 a5:1 | g5:3 | r:3'; HWB='F F C C G7 G7 C C F F G7 Am D7 G7 G7 G7'
WC='a4:1 c5 e5 | f5:2 e5:1 | d5:1 b4 d5 | e5:3 | f5:1 e5 d5 | c5:2 a4:1 | b4:1 g#4 b4 | a4:3'; HWC='Am Dm E7 Am Dm Am E7 Am'
class Room:
    def __init__(s,name,title,bpm,meter,banks,mixes,hall='hall 1.5 0.2 1.0 0.9',gains=None,tr=0,sw=0):
        s.name=name; s.meter=meter; s.tr=tr; s.sw=sw; s.chords=[]; s.S={}
        for l in LAY:
            S=Score(f'{title} ({l})',[hall,f'gain {GAIN.get(name,{}).get(l,1.3)}']+(['mix '+mixes[l]] if mixes.get(l) else []),'Loops, in step with the other layers.'); S.bank=banks.get(l,banks['*']); S.meter=meter; S.speed(bpm); S.mark('start',title); s.S[l]=S
    def __getattr__(s,k): return s.__dict__['S'][k]
    def har(s,t): return Harm(t,s.meter,s.tr)
    def tune(s,who,text,dyn='mf',oct=0,lay='lead',lane='',arc='',touch='_',harm=None): s.S[lay].melody(who,text,dyn,arc,tr=s.tr,oct=oct,lane=lane,touch=touch,harm=harm)
    def go(s,h):
        for t,l,c in h.items: s.chords.append((s.lead.t+t,l,c.root%12,c.third%12,c.fifth%12))
        for S in s.S.values(): S.go(h)
    def box(s,text,h,oct=1,pad=True,who='cel'):
        s.tune(who,text,'mp',oct,'box'); s.box_.figure('harp',h,(0,2,3,2) if s.meter==4 else (0,2,3),1,'p')
        if pad: s.box_.pad(h,'pp','',who=('vla','vla'))
    @property
    def box_(s): return s.S['box']
    def write(s):
        for l,S in s.S.items():
            if not any(not x.startswith((';','\n')) for x in S.out): S.emit('cel',0,'pp','r:1 c4!:.01')
            if s.sw: swing(S,s.sw)
            if l=='drum': S.out=[re.sub(r'(?<= )v(\d+)',lambda m:f'v{min(112,int(m[1])+34)}',x.replace(' mp ',' f ').replace(' p ',' mf ')) for x in S.out]
            S.write(f'{out}{s.name}_{l}.orc')
        open(f'{out}{s.name}.cho','w').write(f'{s.lead.bpm} {s.meter} {s.lead.t:g}\n'+'\n'.join(f'{fmt(t)} {fmt(l)} {r} {q} {f}' for t,l,r,q,f in s.chords)+'\n')
ORC='orchestra film'
def oompah(S,h,lo,hi,who=('vlap','vlnp'),bass='cbp',dyn='mf'): S.plucks(h,((0,'r'),(2,'5')),who=(bass,),dyn=dyn,lo=(33,)); S.comp(h,(1,3),who,'mp',lo,hi,.4)
def parlour():
    R=Room('parlour','Not Tired: in the Parlour',132,4,{'*':ORC,'lead':ORC+' chamber scherz acoustic','bass':ORC+' chamber','drum':ORC+' acoustic scherz'},dict(lead='cl=1.5 vib=1.3 vln=1.25 whi=1.1 bsn=1.6 fl=1.3',deco='tptm=1.2 picc=.9 xyl=.9 tbn=.9',drum='kit=.55 tsk=.6 tri=1.0',bass='cbp=1.35 vlap=1.0 vlnp=1.0 pno=.8',box='cel=1.4 harp=1.0'),sw=.10)
    F=[(A1,HA1),(A2,HA2),(B1,HB),(A2,HA2),(C1,HC),(A1,HA1),(B1,HB),(A2,HA2)]
    for k,(m,ht) in enumerate(F):
        h=R.har(ht)
        if m is B1: R.bass.plucks(h,((0,'r'),(1,'5'),(2,'o'),(3,'5')),who=('cbp',),dyn='mf',lo=(33,)); R.bass.pad(h,'p','',who=('vla','vla','vln'))
        elif m is C1: R.bass.plucks(h,((0,'r'),(2,'r')),who=('cbp',),dyn='mf',lo=(33,)); R.bass.comp(h,(1.5,3.5),('vlap','vlnp'),'p')
        else: oompah(R.bass,h,55,74)
        R.drum.hits('kit','c4',tuple(range(0,32,2)),'mp',.3); R.drum.hits('kit','f4' if m is C1 else 'd4',tuple(range(1,32,2)),'mp' if m is not B1 else 'p',.3); beat(R.drum,'kit',{'g4':'x.o.x.o.'} if m is not C1 else {'f5':'x...x.x.'},32,vel=34)
        who=[('cl',0),('cl,fl',0),('vln',0),('vib',0),('bsn',-1),('whi',0),('vln',0),('cl,vib',0)][k]; 
        for w in who[0].split(','): R.tune(w,m,'mf',who[1]+(1 if w=='fl' else 0),lane='t')
        if k in (1,7): R.tune('vln',m,'mp',0,'deco',harm=None)
        if k==6: R.tune('cl',m,'mp',-1,lane='u')
        R.tune('tptm',DA if m in (A1,A2) else DB if m is B1 else 'r:32','mf',-1 if m is not B1 else -1,'deco')
        if k in (3,7): R.tune('picc','r:2 r:1 e6:.25 f6 g6 a6 | r:4 | r:2 r:1 c6:.25 d6 e6 g6 | r:4 | r:3 a6:.25 g6 f6 e6 | r:4 | r:4 | c6:.5 r r:3','mp',0,'deco')
        R.box(m,h)
        R.go(h)
    R.write()
def kitchen():
    R=Room('kitchen','Not Tired: in the Kitchen',126,4,{'*':ORC+' brasil','drum':ORC+' brasil acoustic'},dict(lead='fla=1.15 acc=1.0 mar=1.5 xyl=1.0',deco='acc=.9 tpt=.6 xyl=1.0',drum='bat=.8 kit=.5 anv=.5 tri=.9 slap=.7',bass='vio=1.1 cav=.8 cbp=1.25',box='cel=1.4 harp=1.0'),tr=5)
    F=[(KS,HA1),(A2,HA2),(B1,HB),(KS,HA1),(C1,HC),(B1,HB),(KS,HA1),(A2,HA2)]
    for k,(m,ht) in enumerate(F):
        h=R.har(ht); R.bass.plucks(h,((0,'r'),(1.5,'5'),(2,'5'),(3.5,'r')),who=('cbp',),dyn='mf',lo=(33,)); R.bass.comp(h,(.5,1.5,2,3.5) if m is not B1 else (1.5,3.5),('vio','vio','vio'),'mp',52,70,.4)
        if k not in (2,4): R.bass.comp(h,(.5,1,1.5,2.5,3,3.5),('cav','cav'),'p',62,78,.2,n=2)
        beat(R.drum,'kit',{'c5':'x.o.x.o.x.o.x.o.','c4':'x......xx......x'},32,vel=42); beat(R.drum,'tri',{'c4':'x...o.x.'},32,vel=30,lane='t')
        R.drum.hits('anv','c5',tuple(x+y for x in range(0,32,4) for y in ((.5,1.5,3) if k%2 else (1,2.5))),'p',.3)                      # pots
        R.drum.hits('mar' if False else 'xyl','g5',tuple(x+y for x in range(4,32,8) for y in (2.5,2.75,3,3.5)),'p',.2)                       # lids
        for w,o in [(('fla',0),),(('fla',0),('acc',-1)),(('acc',0),),(('mar',0),('fla',1)),(('mar',0),),(('fla',0),),(('acc',0),),(('fla',0),('acc',0))][k]: R.tune(w,m,'mf',o,lane='t')
        if m is B1: R.tune('mar',DB,'mf',-1,'deco')
        elif m is C1: R.tune('xyl','r:4 | r:2 e6:.25 d6 c6 b5 e5:.5 r | r:4 | r:2 a5:.25 g5 f5 e5 a4:.5 r | r:4 | r:4 | r:4 | r:2 g5:.25 a5 b5 c6 d6:.5 r','mf',0,'deco')
        else: R.tune('xyl',DA,'mf',0,'deco')
        if k in (3,7): R.tune('tpt','r:4 | r:4 | r:4 | r:4 | c5:1.5 c5:.5 d5:1 c5 | c5:1.5 c5:.5 e5:1 c5 | d5:1 c5 b4 f4 | e4:.5 r e4 r e4:1 r','mf',0,'deco')
        R.box(m if m is not KS else A1,h); R.go(h)
    R.write()
def hall_():
    R=Room('hall','Not Tired: in the Hall',120,4,{'*':ORC,'lead':ORC+' scherz','deco':ORC+' scherz'},dict(lead='picc=.95 bsn=1.6 kzo=.8 tpt=.75 cl=1.3 glock=.7',deco='tpt=.7 hrn=1.0 kzo=.7 boing=.8 xyl=.9',drum='snr=.75 bd=.6 tri=.8 clash=.5',bass='tuba=1.1 hrn=.9 vlap=1.0 vlnp=1.0',box='cel=1.4 harp=1.0'),tr=-5)
    F=[(A1,HA1),(A2,HA2),(C1,HC),(A1,HA1),(B1,HB),(A2,HA2),(C1,HC),(A2,HA2)]
    for k,(m,ht) in enumerate(F):
        h=R.har(ht); R.bass.out.append('tuba/oom: '+' '.join(f'@{fmt(R.bass.t+x)} mf {nam(near(h.at(x+.01).bass if x%4==0 else h.at(x+.01).fifth,31))}.:.5' for x in range(0,32,2)))
        R.bass.comp(h,(1,3) if m is not B1 else (1,2,3),('hrn','hrn') if k%2 else ('vlap','vlnp'),'mp',50,68,.3)
        beat(R.drum,'snr',{'c4':'x..xx.x.x.x.xxxx' if m is not C1 else '........x.......'},32,vel=34); R.drum.hits('bd','c2',tuple(range(0,32,4 if m is C1 else 2)),'mp',.5); R.drum.hits('clash','c4',(0,16) if k in (5,7) else (0,),'p',1)
        for w,o in [(('picc',1),('bsn',0)),(('kzo',0),),(('bsn',0),),(('cl',0),('picc',1)),(('tpt',0),),(('kzo',0),('picc',1)),(('cl',-0),),(('tpt',0),('picc',1))][k]: R.tune(w,m,'mf',o,lane='t')
        if m is C1: R.deco.hits('boing','g2',(15,31),'mf',1); R.tune('xyl','r:3.5 e6:.5 | r:4 | r:3.5 d6:.5 | r:4 | r:3.5 c6:.5 | r:4 | r:3.5 a6:.5 | r:4','mf',0,'deco')
        elif m is B1: R.tune('hrn','f4:4 | e4:4 | d4:4 | e4:4 | f4:4 | e4:2 c4 | f#4:2 f4 | d4:4','mf',0,'deco')
        else: R.tune('tpt' if k%2 else 'hrn','r:4 | r:4 | r:4 | r:2 r:.5 g4:.25 g4 c5:.5 r | r:4 | r:4 | r:4 | r:1 g4:.25 g4 g4:.5 c5:.5 r r:1','mf',0,'deco')
        R.box(m,h); R.go(h)
    R.write()
def pantry():
    R=Room('pantry','Not Tired: in the Pantry',172,3,{'*':ORC+' brasil'},dict(lead='acc=1.1 cl=1.4 glock=.8 vln=1.25 fl=1.3',deco='glock=.9 fl=1.2 cl=1.2 bsn=1.4',drum='tamb=3.0 tri=2.0 snr=1.6',bass='tuba=.95 vio=1.0 vlap=.9 cbp=1.2',box='cel=1.4 harp=1.0'),tr=2)
    F=[(W1,HW),(WB,HWB),(W1,HW),(WC+' | '+WC,HWC+' '+HWC),(WB,HWB),(W1,HW)]; G='r:3 | r:1 e6:.5 g6 c7:1 | r:3 | r:1 d6:.5 f6 b6:1 | r:3 | r:3 | r:3 | r:1 g6:.5 e6 c6:1 | r:3 | r:3 | r:3 | r:1 e6:.5 g6 c7:1 | r:3 | r:3 | r:3 | r:1 g6:.5 e6 c6:1'
    for k,(m,ht) in enumerate(F):
        h=R.har(ht); R.bass.plucks(h,((0,'r'),),who=('cbp',),dyn='mf',lo=(33,)); R.bass.comp(h,(1,2),('vio','vio','vio'),'mp',52,70,.5)
        if k in (2,5): R.bass.out.append('tuba/oom: '+' '.join(f'@{fmt(R.bass.t+x)} mf {nam(near(h.at(x+.01).bass,31))}.:.8' for x in range(0,48,3)))
        R.drum.hits('tamb','c4',tuple(x+y for x in range(0,48,3) for y in (1,2)),'p',.3); R.drum.hits('tri','c4',tuple(range(0,48,6)),'mp',1)
        if k in (2,4,5): beat(R.drum,'snr',{'c4':'x.....o...oo'},48,vel=26,step=.25)
        for w,o in [(('acc',0),),(('vln',0),),(('acc',0),('fl',1)),(('cl',0),),(('acc',0),('vln',0)),(('cl',0),('acc',1))][k]: R.tune(w,m,'mf',o,lane='t')
        R.tune('glock',G if m is W1 else 'r:48','mp',-1,'deco')
        if m is WB: R.tune('cl','r:3 | a4:.5 c5 f5 a5 c6:1 | r:3 | g4:.5 c5 e5 g5 c6:1 | r:3 | g4:.5 b4 d5 f5 b5:1 | c5:.5 e5 g5 c6 g5:1 | e5:.5 g5 c6 e6 c6:1 | r:3 | a4:.5 c5 f5 a5 c6:1 | r:3 | a4:.5 c5 e5 a5 c6:1 | r:3 | r:3 | g5:.5 f#5 f5 e5 eb5 d5 | g4:1 r r','mp',0,'deco')
        if k==3: R.tune('bsn','r:3 | a4:1 r r | r:3 | r:1 a4:.5 g#4 a4:1 | r:3 | r:3 | r:3 | r:1 e4:1 e4 | '*2+'r:.01' if False else 'r:48','mf',-1,'deco')
        R.box(m,h); R.go(h)
    R.write()
def library():
    R=Room('library','Not Tired: in the Library',128,4,{'*':ORC,'box':ORC,'deco':ORC+' choir','lead':ORC+' chamber'},dict(lead='bsn=1.5 cl=1.4 vln=1.25 vc=1.0 cel=1.2 ob=1.2 fl=1.3',deco='harp=1.1 vib=1.1 ohw=.5 tree=.8 fl=1.2',drum='tri=2.0 susp=.4 snr=1.5 timp=.5',bass='vcp=1.2 cbp=1.25 vlap=1.0 vlnp=1.0 vcs=.8 vlns=.8',box='cel=1.4 harp=1.0'),hall='hall 2.2 0.28 1.0 0.8',sw=.04)
    F=[(M1,HM),(M1,HM),(B1,HB),(M1,HM),(C1,HC),(A1,HA1),(B1,HB),(A2,HA2)]
    for k,(m,ht) in enumerate(F):
        h=R.har(ht); minor=m in (M1,C1); R.bass.plucks(h,((0,'r'),(1,'5'),(2,'o'),(3,'5')) if m is not C1 else ((0,'r'),(2,'5')),who=('cbp','vcp'),dyn='mf',lo=(33,45)); R.bass.comp(h,(1.5,2.5,3.5) if minor else (1,3),('vlap','vlnp'),'p')
        R.drum.hits('tri','c4',tuple(range(0,32,4)) if minor else tuple(range(0,32,2)),'p',.5); beat(R.drum,'snr',{'c4':'..o...x...o...x.' if minor else 'x.o.x.oox.o.x.oo'},32,vel=24)
        for w,o in [(('bsn',-1),),(('cl',0),),(('vln',0),),(('bsn',-1),('fl',1)),(('vc',-1),),(('ob',0),),(('vln',0),('vc',-1)),(('ob',0),('vln',0))][k]: R.tune(w,m,'mf',o,lane='t')
        R.deco.figure('harp',h,(0,2,3,4,5,4,3,2),.5,'mp')
        if m is B1: R.deco.held(['ohw','ohw'],R.deco.voices(h,62,77,2),'p')
        if k in (1,3): R.tune('vib','r:4 | r:4 | r:4 | r:3 e6:.25 d#6 d6 c6 | r:4 | r:4 | r:4 | r:1 e6:.5 r c6 r a5 r','mf',0,'deco')
        R.box(m,h); R.go(h)
    R.write()
def bommel():
    N1=M1; R=Room('bommel','Not Tired: Bommel',138,4,{'*':ORC,'deco':ORC+' scherz choir'},dict(lead='tuba=1.15 bsn=1.6 tbn=.9 tpt=.7 cl=1.3',deco='tpt=.7 chm=.5 xyl=.9 picc=.8 boing=.8',drum='bd=.9 snr=.7 timp=.8 clash=.8 tam=.3',bass='tbn=.8 hrn=.9 vcs=1.1 cbs=1.1 vlns=.9',box='cel=1.4 harp=1.0'),tr=-2)
    F=[(M1,HM),(M1,HM),(C1,HC),(A1,HA1),(M1,HM),(B1,HB),(A2,HA2),(M1,HM)]
    for k,(m,ht) in enumerate(F):
        h=R.har(ht); R.bass.figure('cbs',h,(0,0,1,0),.5,'mf',lo=33); R.bass.comp(h,(1,3) if k%2==0 else (.5,1.5,2.5,3.5),('hrn','tbn'),'mf',48,65,.3)
        R.drum.hits('bd','c2',tuple(range(0,32,2)),'mf',.5); beat(R.drum,'snr',{'c4':'..x...x...x.xxxx'},32,vel=38); R.drum.hits('timp','a2' if m in (M1,C1) else 'c3',(0,8,16,24,30,31),'mf',.5); R.drum.hits('clash','c4',(0,16),'mf',1)
        for w,o in [(('tuba',-2),('bsn',-1)),(('tbn',-1),('cl',0)),(('bsn',-1),),(('tpt',0),),(('tuba',-2),('tpt',0)),(('cl',0),('tbn',-1)),(('tpt',0),('bsn',-1)),(('tuba',-2),('cl',0))][k]: R.tune(w,m,'f',o,lane='t')
        if k in (1,4,7): R.tune('xyl',m,'mf',1,'deco'); R.deco.held(['chm','chm'],R.deco.voices(h,48,62,2),'mf')
        if m is C1: R.deco.hits('boing','d2',(7,15,23,31),'mf',1)
        R.box(m,h); R.go(h)
    R.write()
def one(name,title,mix,bpm,meter=4,banks=ORC,hall='hall 1.8 0.24 1.0 0.8',gain=1.3): S=Score(title,[hall,f'gain {gain}','mix '+mix],''); S.bank=banks; S.meter=meter; S.speed(bpm); return S
def title():
    S=one('title','Not Tired At All','cel=1.3 glock=.5 harp=1.1 vln=1.1 vla=.9 ohw=.45 ohm=.4 fl=1.2 cl=1.2 hrn=.9 vc=1.0 cb=.9',88,4,ORC+' choir','hall 2.6 0.34 1.0 0.7'); S.mark('start','Once upon a time')
    for k,(m,ht) in enumerate([(A1,HA1),(A2,HA2),(B1,HB),(A1,HA1),(B1,HB),(A2,HA2)]):
        h=Harm(ht,4,-3 if k<4 else 0); t=-3 if k<4 else 0; S.figure('harp',h,(0,2,3,4,5,4,3,2),.5,'p')
        if k: S.pad(h,'p',''); S.bass(h,'p','')
        for w,o,d in [(('cel',1,'mf'),),(('cel',1,'mp'),('fl',0,'mp')),(('vln',0,'mp'),),(('cl',0,'mp'),('cel',1,'p')),(('vln',0,'mf'),('hrn',-1,'mp')),(('vln',0,'mf'),('fl',1,'mp'),('glock',0,'p'))][k]: S.melody(w,m,d,'',tr=t,oct=o,lane='t')
        if k in (2,4,5): S.held(['ohm','ohw','ohw'],S.voices(h,55,74,3),'p')
        S.go(h)
    S.write(out+'title.orc')
def clock():
    S=one('clock','The Alarm Clock','xyl=1.1 picc=.8 snr=.8 cl=1.1 tuba=.9 tpt=.6 anv=.5 timp=.8 vlns=1.1',188,4); S.mark('start','Tick, tock')
    for k,(m,ht) in enumerate([(M1,HM),(A2,HA2),(M1,HM),(C1,HC)]):
        h=Harm(ht,4,2); S.out.append('tuba/oom: '+' '.join(f'@{fmt(S.t+x)} mf {nam(near(h.at(x+.01).bass if x%4==0 else h.at(x+.01).fifth,31))}.:.4' for x in range(0,32,2))); S.figure('vlns',h,(3,4,5,4),.5,'mf'); S.hits('anv','c6',tuple(range(0,32,2)),'mf',.3); S.hits('anv','g5',tuple(range(1,32,2)),'p',.3); beat(S,'snr',{'c4':'x.x.x.xx'},32,vel=38)
        S.melody('xyl',m,'f','',tr=2,oct=0,lane='t'); S.melody('picc' if k%2 else 'cl',m,'mf','',tr=2,oct=1 if k%2 else 0,lane='t'); S.go(h)
    S.write(out+'clock.orc')
def jingles():
    def j(name,f,bpm=120,mix='cel=1.3 harp=1.1 vln=1.1 tptm=1.1 cl=1.3 tbn=1.0 vlap=1.0 xyl=.9'): S=one(name,name,mix,bpm,4,ORC+' scherz','hall 1.8 0.26 1.0 0.8'); f(S); S.write(out+name+'.orc',once=True)
    def won(S): S.melody('cel','g5:.5 g5 e5 a5 g5:1 e5 | f5:.5 d5 b4 d5 c5:2','mf','',oct=1); S.melody('cl','g5:.5 g5 e5 a5 g5:1 e5 | f5:.5 d5 b4 d5 c5:2','mf',''); S.comp(Harm('C G7,C',4),(0,1,2,3),('vlap','vlnp'),'mp'); S.emit('tbn',8.3,'mp','g3:.3 f#3:.3 f3:.3 e3:.4 eb3:.4 d3:.5 c3:1.6'); S.t+=12
    def over(S): S.melody('cel','e5:1 e5:.5 c5 f5:1 e5 | d5:1 d5:.5 b4 c5:2','mp','',oct=1); S.pad(Harm('Am E7,Am',4),'p',''); S.t+=9
    def go(S): S.melody('xyl','g5:.5 g5 e5 a5 g5:1 c6','mf',''); S.melody('tptm','g4:.5 g4 e4 a4 g4:1 c5','mf',''); S.comp(Harm('C',4),(0,1,2,3),('vlap','vlnp'),'mf'); S.t+=5
    def life(S): S.melody('cel','c5:.25 e5 g5 c6 e6 g6 c7:1','mf',''); S.emit('harp',0,'mf','c4:.25 e4 g4 c5 e5 g5 c6:1'); S.t+=3
    def bye(S): S.melody('cel','c6:2 a5:1 f5 | g5:1.5 a5:.5 g5:1 e5 | f5:1.5 g5:.5 f5:1 d5 | c5:4','mp',''); S.figure('harp',Harm('F C G7 C',4),(0,2,3,4,5,4,3,2),.5,'p'); S.pad(Harm('F C G7 C',4),'p',''); S.t+=17
    j('j_won',won); j('j_over',over,92); j('j_go',go,144); j('j_life',life,150); j('j_bye',bye,76)
if __name__=='__main__': parlour(); kitchen(); hall_(); pantry(); library(); bommel(); title(); clock(); jingles()
