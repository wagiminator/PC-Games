"""Nothing On Tonight: eight programmes, each with a tune in three versions of the same length that a game can switch between.
steppe_hush a wildlife film at sunset, steppe_band the whole herd gallops, steppe_mouth the same as a silent film with a piano;
weather_hush the friendliest weather forecast of 1983, weather_band a severe granny warning, weather_mouth the silent film. The same for opera (bel canto, and the brass
agrees), shop (lounge music, and a game show), art (a dance for nothing at all, and a masterpiece on the march), moon (a slow waltz, and the whole ballroom),
train (a tango noir) and finale (a music box, and a polka for hen and orchestra). And night_title, a tune for people who cannot sleep. nothing_on.py [folder]"""
import the_usual as U; from the_usual import *
def base(name,title,mix,bpm,meter,hall='hall 2.2 0.28 1.0 0.8',bank='orchestra film',note='Loops.',gain=1.3): S=Score(title,[hall,f'gain {gain}','mix '+mix],note); S.bank=bank; S.meter=meter; S.speed(bpm); S.mark('start',title); return S
# ---- the steppe, A minor, three in a bar
A='e5:2 a4:1 | c5:1.5 b4:.5 a4:1 | g4:2 c5:1 | e5:3 | f5:2 e5:1 | d5:1.5 c5:.5 b4:1 | c5:2 a4:1 | b4:3'
A2='e5:2 a4:1 | c5:1.5 b4:.5 a4:1 | g4:2 c5:1 | g5:3 | f5:2 e5:1 | d5:1.5 c5:.5 b4:1 | e5:1 d5 b4 | a4:3'
B='a5:2 g5:1 | f5:1.5 e5:.5 d5:1 | g5:2 f5:1 | e5:3 | f5:1 e5 d5 | c5:1.5 b4:.5 a4:1 | b4:2 g#4:1 | a4:3'
HA='Am F C C F Dm Am E'; HA2='Am F C C7 F Dm E7 Am'; HB='F Dm G C Dm Am E7 Am'
FORM=((A,HA),(A2,HA2),(B,HB),(A2,HA2)); STEP=84
def steppe_hush():
    S=base('s','The Shy Giants','fl=1.3 ob=1.2 harp=1.3 hrn=.9 vla=1.0 vln=1.0 cb=1.0 vc=1.1',STEP,3,'hall 3.0 0.36 1.0 0.7')
    for k,(m,ht) in enumerate(FORM):
        h=Harm(ht,3); S.pad(h,'pp',''); S.bass(h,'pp',''); S.figure('harp',h,(0,2,3,4,3,2),.5,'p')
        if k==0: S.melody('fl',m,'mp','mf')
        if k==1: S.melody('hrn',m,'mp','mf',oct=-1)
        if k==2: S.melody('ob',m,'mp','mf',harm=h)
        if k==3: S.melody('vc',m,'mf','f',oct=-1); S.melody('fl','r:3 | r:3 | e6:1 d6 c6 | g5:3 | r:3 | r:3 | g#5:1 b5 e6 | e6:3','p','')
        S.go(h)
    S.write(out+'steppe_hush.orc')
def steppe_band():
    S=base('s','The Shy Giants, galloping','tpt=.75 hrn=1.1 tbn=.9 tuba=1.0 timp=1.0 vlns=1.1 vcs=1.1 snr=.7 clash=1.1 vln=1.2 cb=1',STEP,3,'hall 2.2 0.28 1.1 0.8')
    for k,(m,ht) in enumerate(FORM):
        h=Harm(ht,3); S.held(['tbn','hrn','hrn'],S.voices(h,48,67,3),'mf'); S.figure('vcs',h,(0,1,1,0,1,1,0,2,1,0,1,2),.25,'mf'); S.figure('vlns',h,(3,4,5,4),.25,'mp'); S.bass(h,'mf','',cello=False)
        beat(S,'snr',{'c4':'x.xxx.xxx.xx'},24,vel=40); S.hits('timp','a2' if k!=2 else 'f2',[x+y for x in range(0,24,3) for y in (0,.5,.75,1)],'mf',.25); S.hits('clash','c4',(0,12),'mf',3)
        if k in (0,1): S.melody('hrn',m,'f',''); S.melody('tpt',m,'mf','') if k else None
        else: S.melody('tpt',m,'f',''); S.melody('vln',m,'f','',oct=1)
        S.go(h)
    S.write(out+'steppe_band.orc')
def rag(S,h,m,meter,hi=True):                                     # the man at the piano under the screen
    L=[]
    for b in range(int(h.len//meter)):
        c=h.at(b*meter+.01); L.append(f'@{fmt(S.t+b*meter)} mf {nam(near(c.bass,36))}+{nam(near(c.bass,48))}:.5')
        for x in range(1,meter):
            if meter==4 and x==2: L.append(f'@{fmt(S.t+b*meter+2)} mf {nam(near(h.at(b*meter+2.01).fifth,36))}:.5'); continue
            d=h.at(b*meter+x+.01); v=sorted(near(p,55) for p in d.pcs[:3]); L.append(f'@{fmt(S.t+b*meter+x)} mp '+'+'.join(map(nam,v))+':.35')
    S.out.append('pno/left: '+' '.join(L)); S.melody('pno',m,'f','',oct=1,lane='right'); S.melody('pno',m,'mf','',oct=0,lane='mid')
def steppe_mouth():
    S=base('s','The Shy Giants, silent version','pno=1.5',STEP,3,'hall 0.9 0.12 1.0 0.9','orchestra film chamber')
    def orn(t): return t.replace('e5:2 a4:1','e5:.5 f5 e5 d#5 e5 a4').replace('a5:2 g5:1','a5:.5 g#5 a5 b5 a5 g5').replace('g4:2 c5:1','g4:.5 a4 g4 e4 g4 c5')
    for m,ht in FORM: h=Harm(ht,3); rag(S,h,orn(m),3); S.go(h)
    S.write(out+'steppe_mouth.orc')
# ---- the weather, C major, four in a bar, with a smile
C='g4:1.5 e4:.5 g4:1 c5 | b4:.5 a4 b4 a4 g4:1 r | a4:1.5 f4:.5 a4:1 d5 | c5:.5 b4 c5 b4 a4:1 r | g4:1.5 e4:.5 g4:1 e5 | d5:.5 c5 d5 c5 a4:1 c5 | b4:.5 r a4 r b4 r d5 r | c5:2 r:1 g4'
D='e5:1.5 d5:.5 c5:1 a4 | c5:.5 b4 a4 b4 c5:1 r | d5:1.5 c5:.5 b4:1 g4 | b4:.5 a4 g#4 a4 b4:1 r | f5:1.5 e5:.5 d5:1 b4 | e5:.5 d5 c5 d5 e5:1 a4 | d5:.5 r c5 r b4 r f4 r | g4:2 r:2'
HC='C6 Em7,A7 Dm7 F,G7 C6 D7 Dm7,G7 C6'; HD='Am7 F G Em7,A7 Dm7,G7 C6,A7 D7 G7'; WF=((C,HC),(C,HC),(D,HD),(C,HC)); WB=124
def weather_hush():
    S=base('w','Fair at Times','vib=1.1 fl=1.3 cbp=1.2 vlap=.9 tri=1.0 snr=.45 vln=.8 cel=.9',WB,4,'hall 1.3 0.2 1.0 0.9')
    for k,(m,ht) in enumerate(WF):
        h=Harm(ht,4); S.plucks(h,((0,'r'),(1.5,'5'),(2,'5'),(3.5,'r')),who=('cbp',),dyn='mf',lo=(33,)); S.comp(h,(.5,1.5,3),('vlap','vlnp'),'mp'); beat(S,'snr',{'c4':'x..x..x...x..x..'},32,vel=20); S.hits('tri','c4',tuple(range(0,32,2)),'p')
        if k in (0,2): S.melody('vib',m,'mf','')
        if k in (1,2): S.melody('fl',m,'mf','',oct=1)
        if k==3: S.melody('vln',m,'mp','',oct=1); S.melody('vib',m,'mf',''); S.melody('cel','r:3 g6:.5 e6 | r:4 | r:3 a6:.5 f6 | r:4 | r:3 g6:.5 e6 | r:4 | r:4 | c6:.5 e6 g6 c7 r:2','mp','')
        S.go(h)
    S.write(out+'weather_hush.orc')
def weather_band():
    S=base('w','Severe Warning','tpt=.8 tbn=.95 tuba=1.1 xyl=.9 picc=.8 snr=.8 timp=.9 clash=1.1 vln=1.1 cl=1.1',WB,4,'hall 1.5 0.2 1.1 0.8')
    for k,(m,ht) in enumerate(WF):
        h=Harm(ht,4)
        S.out.append('tuba/oom: '+' '.join(f'@{fmt(S.t+x)} f {nam(near(h.at(x+.01).bass if x%4==0 else h.at(x+.01).fifth,31))}.:.5' for x in range(0,32,2)))
        S.comp(h,(.5,1,1.5,2.5,3,3.5),('tbn','hrn'),'mf',50,67,.25,n=2); beat(S,'snr',{'c4':'x.xxx.x.x.xxxxxx'},32,vel=44); S.hits('timp','g2',(0,8,16,24),'f'); S.hits('clash','c4',(0,8,16,24),'mf',2)
        S.melody('tpt',m,'f','',oct=0); S.melody('xyl',m,'f','',oct=1); S.melody('picc',m,'mf','',oct=1) if k%2 else S.melody('vln',m,'f','',oct=1)
        S.go(h)
    S.write(out+'weather_band.orc')
def weather_mouth():
    S=base('w','Fair at Times, silent version','pno=1.5',WB,4,'hall 0.9 0.12 1.0 0.9','orchestra film chamber')
    for m,ht in WF: h=Harm(ht,4); rag(S,h,m,4); S.go(h)
    swing(S,.06); S.write(out+'weather_mouth.orc')
# ---- the other six: (tune, harmony) by the eight bars
def oom(S,h,m,ins,dyn,lo=31,l=.5):                                # a bass on the strong beats
    S.out.append(f'{ins}/oom: '+' '.join(f'@{fmt(S.t+x)} {dyn} {nam(near(h.at(x+.01).bass if x%m==0 else h.at(x+.01).fifth,lo))}.:{l}' for x in range(0,int(h.len),m if m==3 else 2)))
def mouth(name,title,form,bpm,m,sw=0):
    S=base('m',title+', silent version','pno=1.5',bpm,m,'hall 0.9 0.12 1.0 0.9','orchestra film chamber')
    for t,ht in form: h=Harm(ht,m); rag(S,h,t,m); S.go(h)
    if sw: swing(S,sw)
    S.write(out+name+'_mouth.orc')
# opera, C minor, three in a bar
O1='g4:2 g4:1 | c5:2.5 d5:.5 | eb5:2 d5:1 | c5:3 | f5:2 eb5:1 | d5:1.5 c5:.5 b4:1 | c5:1 eb5 d5 | g4:3'; O2='g4:2 g4:1 | c5:2.5 d5:.5 | eb5:2 f5:1 | g5:3 | ab5:2 g5:1 | f5:1.5 eb5:.5 d5:1 | eb5:1 d5 b4 | c5:3'; O3='bb4:2 eb5:1 | g5:2 f5:1 | f5:1.5 eb5:.5 d5:1 | eb5:3 | c5:2 f5:1 | ab5:2 g5:1 | f5:1 eb5 d5 | g5:3'
OF=((O1,'Cm Cm Cm Ab Fm G7 Cm G7'),(O2,'Cm Cm Cm Cm Fm G7 Cm:1,G7:2 Cm'),(O3,'Eb Eb Bb7 Eb Fm Fm Bb7 G7'),(O2,'Cm Cm Cm Cm Fm G7 Cm:1,G7:2 Cm')); OT='The Fourteenth Farewell'
def opera():
    S=base('o',OT,'vc=1.25 ob=1.2 cl=1.1 vlap=1.0 vcp=1.1 harp=1.0 vla=.9 vln=1.0',100,3,'hall 2.6 0.32 1.0 0.7')
    for k,(m,ht) in enumerate(OF):
        h=Harm(ht,3); oom(S,h,3,'vcp','mp',36,.9); S.comp(h,(1,2),('vlap','vlnp'),'p')
        if k==0: S.melody('vc',m,'mf','f',oct=-1)
        if k==1: S.melody('ob',m,'mp','mf'); S.figure('harp',h,(0,2,3,4,3,2),.5,'p')
        if k==2: S.melody('vln',m,'mp','mf'); S.below('cl',m,h,'p','')
        if k==3: S.melody('vc',m,'mf','f',oct=-1); S.melody('vln',m,'mp','mf',oct=0); S.pad(h,'pp','',who=('vla','vla'))
        S.go(h)
    S.write(out+'opera_hush.orc')
    S=base('o',OT+', with everybody','tpt=.8 hrn=1.1 tbn=.95 tuba=1.0 timp=1.0 timr=.8 clash=1.1 vln=1.3 vlnt=1.0 vlat=1.0 chm=.8 chw=.7 vcs=1.0',100,3,'hall 2.4 0.3 1.1 0.8','orchestra film choir',gain=0.74)
    for k,(m,ht) in enumerate(OF):
        h=Harm(ht,3); S.held(['tbn','hrn','hrn'],S.voices(h,48,67,3),'f'); oom(S,h,3,'tuba','f',29,1); S.held(['vlat','vlnt','vlnt'],S.voices(h,58,77,3),'mf'); S.figure('vcs',h,(0,1,2,1,2,1),.5,'mf'); S.hits('timp','c3' if k!=2 else 'bb2',tuple(x+y for x in range(0,24,6) for y in (0,5,5.5)),'f',.5); S.hits('clash','c4',(0,12),'f',3)
        S.melody('vln',m,'f','',oct=1); S.melody('hrn' if k%2==0 else 'tpt',m,'f','')
        if k!=1: S.melody('chm',m,'f','',oct=-1); S.held(['chw','chw'],S.voices(h,62,76,2),'mf')
        S.go(h)
    S.write(out+'opera_band.orc'); mouth('opera',OT,OF,100,3)
# shopping, C major, four in a bar
P1='e5:.5 g5 r e5 r d5 c5:1 | a4:1.5 c5:.5 e5:2 | d5:.5 f5 r d5 r c5 b4:1 | g4:3 r:1 | e5:.5 g5 r e5 r d5 c5:1 | a5:1.5 g5:.5 e5:2 | f5:.5 e5 d5 c5 b4 a4 b4 d5 | c5:2 r:1 g4'; P2='c5:1 c5:.5 d5 e5:1 r | f5:1.5 e5:.5 d5:2 | b4:1 b4:.5 c5 d5:1 r | e5:1.5 d5:.5 c5:2 | a4:1 a4:.5 b4 c5:1 r | d5:1.5 c5:.5 a4:2 | b4:.5 r b4 r c5 r d5 r | g5:3 r:1'
PF=((P1,'C6 Am7 Dm7:3,G7:1 G7 C6 Am7 Dm7,G7 C6'),(P1,'C6 Am7 Dm7:3,G7:1 G7 C6 Am7 Dm7,G7 C6'),(P2,'C7 Dm7 G7 C6 Am7 D7 G7 G7'),(P1,'C6 Am7 Dm7:3,G7:1 G7 C6 Am7 Dm7,G7 C6')); PT='Order Now'
def shop():
    S=base('p',PT,'vib=1.2 fl=1.2 cbp=1.25 vlap=.8 mar=.9 tamb=.5 snr=.35 vln=.8',134,4,'hall 1.3 0.2 1.0 0.9')
    for k,(m,ht) in enumerate(PF):
        h=Harm(ht,4); S.plucks(h,((0,'r'),(1.5,'5'),(2,'5'),(3.5,'r')),who=('cbp',),dyn='mf',lo=(33,)); S.comp(h,(0,1.5,3),('vlap','vlnp'),'mp'); S.comp(h,(.5,2.5),('mar',),'mp',55,72,.25,n=2); beat(S,'snr',{'c4':'x..x..x...x..x..'},32,vel=18); S.hits('tamb','c4',tuple(x+.5 for x in range(0,32)),'p',.25)
        if k in (0,3): S.melody('vib',m,'mf','')
        if k in (1,3): S.melody('fl',m,'mf','')
        if k==2: S.melody('vln',m,'mp','mf',oct=0); S.pad(h,'pp','',who=('vla','vla'))
        S.go(h)
    S.write(out+'shop_hush.orc')
    S=base('p',PT+', or else','tpt=.8 tbn=.9 tuba=1.05 xyl=1.0 picc=.7 snr=.75 tamb=.7 clash=1.0 vln=1.0 hrn=.9 glock=.6',134,4,'hall 1.4 0.2 1.1 0.8',gain=1.75)
    for k,(m,ht) in enumerate(PF):
        h=Harm(ht,4); oom(S,h,4,'tuba','f'); S.comp(h,(.5,1.5,2.5,3.5),('tbn','hrn'),'mf',50,67,.25,n=2); beat(S,'snr',{'c4':'x.x.x.xxx.x.xxxx'},32,vel=42); S.hits('tamb','c4',tuple(x/2 for x in range(1,64,2)),'mf',.25); S.hits('clash','c4',(0,14,16,30),'mf',1.5)
        S.melody('tpt',m,'f',''); S.melody('xyl',m,'f','',oct=1)
        if k%2: S.melody('picc',m,'mf','',oct=1); S.melody('vln',m,'f','',oct=1)
        else: S.melody('vln','r:3 e5:.25 g5 c6 e6 | r:4 | r:3 g5:.25 b5 d6 f6 | r:4 | r:3 e5:.25 g5 c6 e6 | r:4 | r:4 | r:4' if k==0 else 'r:32','f','')
        S.go(h)
    S.write(out+'shop_band.orc'); mouth('shop',PT,PF,134,4,.05)
# art, D minor, four in a bar
Q1='d5:1 a4 f4 a4 | bb4:.5 a4 g4 f4 e4:1 r | f4:.5 g4 a4 bb4 c5:1 a4 | d5:2 c#5:2 | d5:.5 e5 f5 d5 a5:1 f5 | g5:.5 f5 e5 d5 c5:1 r | bb4:.5 c5 d5 bb4 g4:1 c#5 | d5:3 r:1'; Q2='a5:1 f5 c5 f5 | e5:.5 d5 c5 bb4 a4:1 r | bb4:.5 d5 f5 bb5 a5:1 g5 | f5:2 e5:2 | f5:1 d5 bb4 d5 | c5:.5 d5 eb5 c5 a4:1 r | g4:.5 bb4 d5 g5 e5:1 c#5 | d5:2 a4:2'
QH='Dm Gm,A7 F Bb,A7 Dm C Gm,A7 Dm'; QF=((Q1,QH),(Q1,QH),(Q2,'F C7,F Bb:2,F:1,Gm:1 F,C7 Bb F7 Gm,A7 Dm,A7'),(Q1,QH)); QT='Dance for Nothing at All'
def art():
    S=base('q',QT,'bsn=1.5 fl=1.2 ob=1.1 cl=1.2 vcp=1.2 vlnp=1.1 harp=.9 tsk=.7 bom=.7 mar=.9',108,4,'hall 2.0 0.26 1.0 0.8','orchestra film scherz')
    for k,(m,ht) in enumerate(QF):
        h=Harm(ht,4); oom(S,h,4,'vcp','mf',36,.6); S.comp(h,(1,3),('vlap','vlnp'),'p',n=2); S.hits('tsk','c4',(3.5,7,7.5,15.5,19.5,23,23.5,31.5),'mp',.3)
        if k==0: S.melody('bsn',m,'mf','',oct=-1)
        if k==1: S.melody('fl',m,'mp',''); S.melody('bsn',m.replace('d5:1 a4 f4 a4','r:4',1),'mp','',oct=-1,at=.0) if False else S.below('bsn',m,h,'mp','',oct=-1)
        if k==2: S.melody('ob',m,'mp','mf'); S.figure('harp',h,(0,1,2,3,4,3,2,1),.5,'p')
        if k==3: S.melody('mar',m,'mf',''); S.melody('cl',m,'mp',''); S.emit('bom',30,'mf','d2:1')
        S.go(h)
    S.write(out+'art_hush.orc')
    S=base('q',QT+', marching','tpt=.8 tbn=.95 tuba=1.05 bsn=1.4 vlns=1.1 vcs=1.1 cbs=1.0 snr=.8 timp=1.0 clash=1.0 hrn=1.1 vln=1.2 bd=.7',108,4,'hall 2.0 0.26 1.1 0.8',gain=0.92)
    for k,(m,ht) in enumerate(QF):
        h=Harm(ht,4); oom(S,h,4,'tuba','f'); S.comp(h,(1,3),('tbn','hrn'),'f',48,66,.4,n=3); S.figure('vcs',h,(0,1,2,1),.25,'mf'); beat(S,'snr',{'c4':'x..xx.x.x..xxxxx'},32,vel=46); S.hits('bd','c2',tuple(range(0,32,4)),'f'); S.hits('timp','d3' if k!=2 else 'f2',(0,8,16,24,30,31),'f'); S.hits('clash','c4',(0,16),'f',2)
        S.melody('vln',m,'f','',oct=1); S.melody('bsn',m,'f','',oct=-1)
        if k in (0,2): S.melody('hrn',m,'f','')
        else: S.melody('tpt',m,'f','')
        S.go(h)
    S.write(out+'art_band.orc'); mouth('art',QT,QF,108,4)
# the moon, F major, three in a bar
R1='c5:2 f5:1 | a5:2 g5:1 | f5:1 g5 d5 | c5:3 | bb4:2 d5:1 | g5:2 f5:1 | e5:1 f5 a4 | c5:3'; R2='c5:2 f5:1 | a5:2 bb5:1 | c6:1 bb5 a5 | g5:3 | bb5:2 a5:1 | g5:1 f5 d5 | c5:1 e5 g5 | f5:3'; R3='a4:1.5 c5:.5 f5:1 | e5:3 | g4:1.5 bb4:.5 e5:1 | d5:3 | f4:1.5 a4:.5 d5:1 | c5:2 bb4:1 | a4:1 g4 b4 | c5:3'
RF=((R1,'F F Bb F Gm Gm C7:2,F:1 C7'),(R2,'F F F C7 Bb Gm C7 F'),(R3,'F Am C7 Gm Dm F G7 C7'),(R2,'F F F C7 Bb Gm C7 F')); RT='Waltz With Little Weight'
def moon():
    S=base('r',RT,'cel=1.1 vib=1.0 harp=1.2 ohw=.55 ohm=.5 whi=.9 vlnt=.8 cb=.8 hrn=.9',116,3,'hall 3.2 0.4 1.0 0.7','orchestra film choir scherz')
    for k,(m,ht) in enumerate(RF):
        h=Harm(ht,3); S.held(['ohm','ohw','ohw'],S.voices(h,53,72,3),'p'); S.figure('harp',h,(0,2,3,4,3,2),.5,'mp'); S.bass(h,'pp','',cello=False)
        if k==0: S.melody('cel',m,'mf','',oct=0)
        if k==1: S.melody('whi',m,'mp','')
        if k==2: S.melody('hrn',m,'mp','mf',oct=-1); S.melody('cel','r:3 | r:1 e6:.5 c6 a5 e5 | r:3 | r:1 d6:.5 bb5 g5 d5 | r:3 | r:1 c6:.5 a5 f5 c5 | r:3 | r:1 c6:.5 bb5 g5 e5','p','')
        if k==3: S.melody('whi',m,'mp',''); S.melody('vib',m,'mp','',oct=-1)
        S.go(h)
    S.write(out+'moon_hush.orc')
    S=base('r',RT+', full moon','tpt=.75 hrn=1.1 tbn=.9 tuba=1.0 timp=.9 clash=1.0 vln=1.35 vc=1.1 snr=.6 chw=.55 chm=.5 glock=.5',116,3,'hall 2.4 0.3 1.1 0.8','orchestra film choir',gain=1.05)
    for k,(m,ht) in enumerate(RF):
        h=Harm(ht,3); oom(S,h,3,'tuba','f',29,.9); S.comp(h,(1,2),('hrn','hrn','tbn'),'mf',50,68,.5); beat(S,'snr',{'c4':'....x.x.....x.xx'[:12]},24,vel=32); S.hits('timp','f2' if k!=2 else 'c3',(0,6,12,18),'f',.6); S.hits('clash','c4',(0,12),'mf',2)
        S.melody('vln',m,'f','',oct=1 if k!=2 else 0); S.melody('tpt',m,'f','') if k in (1,3) else S.melody('vc',m,'f','',oct=-1)
        if k in (2,3): S.held(['chm','chw','chw'],S.voices(h,55,74,3),'mf')
        if k==0: S.melody('glock',m,'mf','',oct=1)
        S.go(h)
    S.write(out+'moon_band.orc'); mouth('moon',RT,RF,116,3)
# the dining car, A minor, four in a bar
V1='r:.5 e4 a4 b4 c5:1 b4:.5 a4 | g#4:1.5 a4:.5 b4:2 | r:.5 e4 g#4 b4 d5:1 c5:.5 b4 | c5:1.5 b4:.5 a4:2 | r:.5 a4 c5 e5 f5:1 e5:.5 d5 | c5:1.5 d5:.5 e5:2 | r:.5 f5 e5 d5 c5 b4 a4 g#4 | a4:3 r:1'; V2='e5:1 e5:.5 f5 g5:1 e5 | d5:1.5 c5:.5 b4:2 | d5:1 d5:.5 e5 f5:1 d5 | c5:1.5 b4:.5 a4:2 | f5:1 e5:.5 d5 c5:1 a4 | b4:.5 c5 d5 b4 g#4:1 e4 | a4:.5 b4 c5 d5 e5:1 d#5 | e5:3 r:1'
VH='Am E7 E7 Am Am,Dm Am Dm,E7 Am'; VF=((V1,VH),(V1,VH),(V2,'C G7 Dm Am F E7 Am,B7 E7'),(V1,VH)); VT='Everybody Did It'
def train():
    S=base('v',VT,'acc=1.0 tptm=1.2 cl=1.2 cbp=1.35 vlap=.9 snr=.4 vln=1.0 pno=.9',118,4,'hall 1.6 0.22 1.0 0.8','orchestra film chamber brasil')
    for k,(m,ht) in enumerate(VF):
        h=Harm(ht,4); S.plucks(h,((0,'r'),(1.5,'r'),(2,'5'),(3,'5')),who=('cbp',),dyn='mf',lo=(28,)); S.comp(h,(0,1.5,2,3),('vlap','vlnp'),'p',len_=.25); beat(S,'snr',{'c4':'x.xxx.xxx.xxx.xx'},32,vel=15)
        if k==0: S.melody('cl',m,'mp','mf')
        if k==1: S.melody('tptm',m,'mf','')
        if k==2: S.melody('acc',m,'mp','')
        if k==3: S.melody('cl',m,'mp','mf',oct=0); S.melody('acc',m,'p','',oct=1)
        S.go(h)
    S.write(out+'train_hush.orc')
    S=base('v',VT+', twice','acc=1.1 tpt=.75 tbn=.9 tuba=1.0 snr=.8 vlns=1.2 vcs=1.1 timp=.9 clash=.9 vln=1.35 hrn=1.0 xyl=.6',118,4,'hall 1.5 0.2 1.1 0.8','orchestra film brasil',gain=0.98)
    for k,(m,ht) in enumerate(VF):
        h=Harm(ht,4); oom(S,h,4,'tuba','f',28); S.comp(h,(0,1.5,2,3),('tbn','hrn','hrn'),'f',48,67,.25); S.figure('vcs',h,(0,1,1,0,1,1,0,1),.25,'mf'); beat(S,'snr',{'c4':'x.xxx.xxx.xxxxxx'},32,vel=46); S.hits('timp','a2',(0,1.5,2,16,17.5,18),'f',.4); S.hits('clash','c4',(0,16),'mf',2)
        S.melody('vln',m,'f','',oct=1); S.melody('acc',m,'f','')
        if k in (1,3): S.melody('tpt',m,'f','')
        if k==2: S.melody('xyl',m,'f','',oct=1)
        S.go(h)
    S.write(out+'train_band.orc'); mouth('train',VT,VF,118,4)
# close of transmission, G major, two and two in a bar: the tune has the hen in it
X1='d5:.5 d5 d5 d5 g5:1 d5 | e5:.5 e5 c5 e5 d5:1 r | c5:.5 c5 c5 c5 e5:1 c5 | b4:.5 d5 b4 g4 a4:1 r | d5:.5 d5 d5 d5 g5:1 b5 | a5:.5 g5 e5 g5 d5:1 r | c5:.5 e5 d5 c5 b4 a4 f#4 a4 | g4:1 g5 g4 r'; X2='b4:1.5 c5:.5 d5:1 b4 | e5:1 e5:.5 d5 c5:1 r | a4:1.5 b4:.5 c5:1 a4 | d5:1 d5:.5 c5 b4:1 r | g4:1.5 a4:.5 b4:1 d5 | g5:1 f#5:.5 e5 e5:1 r | a4:.5 b4 c#5 d5 e5 f#5 g5 e5 | d5:1 d5:.5 d5 d5:1 r'
XH='G C,G C G,D7 G C,G Am,D7 G'; XF=((X1,XH),(X1,XH),(X2,'G C Am G G Em A7 D7'),(X1,XH)); XT='Polka for Hen and Orchestra'
def finale():
    S=base('x',XT+', music box','cel=1.2 glock=.35 harp=1.1 hum=.6 vib=.8 vla=.7 vln=.7 cb=.8',142,4,'hall 2.4 0.34 1.0 0.7','orchestra film scherz')
    for k,(m,ht) in enumerate(XF):
        h=Harm(ht,4); S.figure('harp',h,(0,2,1,3),.5,'p'); S.pad(h,'pp',''); S.bass(h,'pp','',cello=False)
        S.melody('cel',m,'mp','',oct=1 if k!=2 else 0)
        if k==2: S.melody('hum',m,'mp','',oct=-1)
        if k==3: S.melody('vib',m,'p','')
        S.go(h)
    S.write(out+'finale_hush.orc')
    S=base('x',XT,'tpt=.8 tbn=.9 tuba=1.1 xyl=1.0 picc=.75 snr=.8 clash=1.1 vln=1.1 cl=1.1 bsn=1.5 kzo=.5 hrn=.9 timp=.8',142,4,'hall 1.4 0.2 1.1 0.8','orchestra film scherz',gain=1.6)
    for k,(m,ht) in enumerate(XF):
        h=Harm(ht,4); oom(S,h,4,'tuba','f'); S.comp(h,(.5,1.5,2.5,3.5) if k%2 else (1,3),('tbn','hrn'),'mf',50,67,.25,n=2); beat(S,'snr',{'c4':'x.x.xxx.x.x.xxxx'},32,vel=42); S.hits('clash','c4',(0,8,16,24),'mf',1); S.hits('timp','g2',(0,16,30,31),'f',.5)
        S.out.append('bsn/cluck: '+' '.join(f'@{fmt(S.t+b+x)} f {nam(near(h.at(b+.01).fifth,48)+(12 if x==1.5 else 0))}.:.3' for b in range(4,32,8) for x in (2.5,2.75,3,3.5)))
        S.melody('tpt' if k!=2 else 'cl',m,'f',''); S.melody('xyl',m,'f','',oct=1)
        if k in (1,3): S.melody('picc',m,'mf','',oct=1); S.melody('vln',m,'f','',oct=1)
        if k==2: S.melody('kzo',m,'mf','')
        S.go(h)
    S.write(out+'finale_band.orc'); mouth('finale',XT,XF,142,4)
# ---- seven minutes past three
N='r:1 e4:.5 g4 b4:1 a4:.5 g4 | a4:2.5 e4:.5 d4:1 | r:1 e4:.5 g4 b4:1 d5:.5 b4 | a4:4 | r:1 f#4:.5 a4 c5:1 b4:.5 a4 | g4:2.5 e4:.5 f#4:1 | r:1 b3:.5 d#4 f#4:1 a4:.5 g4 | e4:4'
Q='g4:1.5 a4:.5 b4:1 d5 | c5:2.5 b4:.5 a4:1 | f#4:1.5 g4:.5 a4:1 c5 | b4:4 | e4:1.5 f#4:.5 g4:1 b4 | a4:2.5 g4:.5 e4:1 | f#4:1 a4 g4 d#4 | e4:4'
HN='Em7 Am7 Em7 Am7 D7 G,Em Am7,B7 Em'; HQ='G C D7 G,B7 Em7 Am7 Am7,B7 Em'
def night():
    S=base('n','Seven Minutes Past Three','pno=1.25 cbp=1.35 vib=1.0 cl=1.15 vla=.8 snr=.35',88,4,'hall 1.8 0.26 1.0 0.7','orchestra film chamber')
    for k,(m,ht) in enumerate(((N,HN),(N,HN),(Q,HQ),(N,HN))):
        h=Harm(ht,4); S.plucks(h,((0,'r'),(1,'5'),(2,'r'),(3,'5')),who=('cbp',),dyn='mf',lo=(28,)); S.comp(h,(1.5,3.5),('pno',),'p',52,69,.5); beat(S,'snr',{'c4':'..x...x...x...x.'},32,vel=16)
        if k==0: S.melody('pno',m,'mp','',lane='tune')
        if k==1: S.melody('cl',m,'mp','')
        if k==2: S.melody('vib',m,'mp',''); S.pad(h,'pp','')
        if k==3: S.melody('cl',m,'mp',''); S.melody('vib','r:4 | r:2 e5:.5 g5 a5:1 | r:4 | r:1 c6:.5 b5 a5 g5 e5:1 | r:4 | r:2 b4:.5 d5 g5:1 | r:4 | r:1 e5:.5 g5 b5:2','p','')
        S.go(h)
    swing(S,.12); S.write(out+'night_title.orc')
if __name__=='__main__': steppe_hush(); steppe_band(); steppe_mouth(); weather_hush(); weather_band(); weather_mouth(); opera(); shop(); art(); moon(); train(); finale(); night()
