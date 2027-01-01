"""Not Tired: the floors above the ground floor. Every floor has a second tune of its own beside the taunt ("not tired at all"), and two pieces made of both, in other keys, paces and bands; the big one of the floor has a third.
Five layers each, as in not_tired.py: nursery1/2/b toys and heroes, bath1/2/b hula and steam, music1/2/b cancan and circus band, garden1/2/b bossa and flutes, stars1/2/b waltz in space, attic1/2/b tango for a ghost, roof, sun, bonus (polka), finale.
not_tired_floors.py [folder] [names]"""
import os,sys; want=sys.argv[2:]; sys.argv=sys.argv[:2]
import not_tired as N; from not_tired import *
out=N.out
N.GAIN.update({'attic1':{'lead':1.69,'deco':1.11,'drum':1.14,'bass':0.94,'box':1.15},'attic2':{'lead':1.44,'deco':0.97,'drum':1.37,'bass':0.96,'box':1.1},'atticb':{'lead':1.57,'deco':1.09,'drum':1.21,'bass':1.06,'box':1.17},'bath1':{'lead':1.27,'deco':0.92,'drum':1.25,'bass':1.2,'box':1.41},'bath2':{'lead':1.62,'deco':1.89,'drum':2.21,'bass':0.99,'box':1.24},'bathb':{'lead':1.5,'deco':1.32,'drum':1.29,'bass':1.05,'box':1.27},'bonus':{'lead':1.5,'deco':2.75,'drum':2.07,'bass':1.17,'box':1.16},'garden1':{'lead':1.35,'deco':0.84,'drum':1.86,'bass':0.9,'box':1.25},'garden2':{'lead':1.35,'deco':1.17,'drum':1.49,'bass':0.92,'box':1.29},'gardenb':{'lead':1.61,'deco':1.08,'drum':1.28,'bass':1.06,'box':1.22},'music1':{'lead':1.98,'deco':2.98,'drum':1.29,'bass':1.11,'box':1.22},'music2':{'lead':1.5,'deco':1.09,'drum':2.26,'bass':1.04,'box':1.2},'musicb':{'lead':2.0,'deco':2.57,'drum':1.24,'bass':1.07,'box':1.21},'nursery1':{'lead':1.78,'deco':2.51,'drum':1.08,'bass':1.6,'box':1.21},'nursery2':{'lead':1.85,'deco':1.92,'drum':1.29,'bass':1.22,'box':1.29},'nurseryb':{'lead':1.7,'deco':2.42,'drum':1.26,'bass':1.06,'box':1.18},'roof':{'lead':1.71,'deco':1.52,'drum':1.29,'bass':1.16,'box':1.24},'stars1':{'lead':1.3,'deco':1.07,'drum':2.05,'bass':1.08,'box':1.23},'stars2':{'lead':1.45,'deco':1.43,'drum':2.03,'bass':1.11,'box':1.39},'starsb':{'lead':1.43,'deco':1.4,'drum':1.7,'bass':1.08,'box':1.2},'sun':{'lead':1.73,'deco':1.46,'drum':1.26,'bass':1.06,'box':1.19}})
N1='c5:.75 c5:.25 e5:.5 g5 c6:1.5 g5:.5 | a5:.5 f5 a5 c6 g5:2 | c5:.75 c5:.25 e5:.5 g5 c6:1.5 d6:.5 | e6:.5 d6 c6 a5 b5:1 r | d6:.5 d6 b5 g5 c6:1 g5 | a5:.5 a5 f5 d5 g5:1 e5 | f5:.5 g5 a5 b5 c6 b5 a5 g5 | c6:1 g5:.5 g5 c5:1 r'
N2='r:.5 e5:.5 g5 a5 g5:1 e5 | r:.5 d5 f5 a5 g5:2 | r:.5 e5 g5 b5 a5:1 g5 | f5:.5 e5 d5 e5 d5:2 | r:.5 e5 g5 a5 c6:1 a5 | r:.5 a5 g5 f5 a5:2 | g5:.5 r g5 r f5 e5 d5 b4 | c5:1.5 g4:.5 c5:1 r'
N3='g5:.25 a5 g5 f#5 g5:.5 e5 c6 g5 e5 c5 | f5:.25 g5 f5 e5 f5:.5 d5 b5 f5 d5 b4 | g5:.25 a5 g5 f#5 g5:.5 e5 c6 g5 e6 c6 | d6:.5 b5 a5 f#5 g5:1 r | a5:.25 b5 a5 g#5 a5:.5 f5 d6 a5 f5 d5 | g5:.25 a5 g5 f#5 g5:.5 e5 c6 g5 e5 c5 | f5:.5 a5 g5 b5 c6 e6 d6 b5 | c6:.5 r g5 r c6:1 r'
N4='e5:1.5 g5:.5 b5:1 a5 | g5:1.5 e5:.5 d5:2 | f5:1.5 a5:.5 c6:1 b5 | a5:1.5 g5:.5 e5:2 | d5:1.5 f5:.5 a5:1 c6 | b5:1.5 g5:.5 e5:1 d5 | c5:.5 d5 f5 a5 g5 f5 e5 d5 | c5:2.5 r:1.5'
N5='c5:1 g5 c6 | b5:2 g5:1 | a5:1 f5 c6 | g5:3 | f5:1 a5 d6 | c6:2 a5:1 | b5:1 g5 f5 | e5:3 | c5:1 g5 c6 | e6:2 d6:1 | c6:1 a5 f5 | g5:3 | a5:1 b5 c6 | d6:1 b5 g5 | c6:3 | r:3'
N6='a4:.5 a4 e5 e5 d#5:1 e5 | f5:.5 e5 d5 e5 c5:2 | b4:.5 b4 e5 e5 d5:1 b4 | c5:.5 b4 a4 g#4 a4:2 | a5:.5 a5 f5 d5 e5:1 c5 | d5:.5 d5 b4 g#4 a4:1 e5 | f5:.5 e5 d#5 e5 g#5 b5 e5 d5 | c5:.5 r e5 r a4:1 r'
T=dict(a=(A1,HA1),A=(A2,HA2),B=(B1,HB),c=(C1,HC),m=(M1,HM),k=(KS,HA1),w=(W1,HW),W=(WB,HWB),v=(WC+' | '+WC,HWC+' '+HWC),
  n1=(N1,'C F,C C Am,G G7,C F,C Dm,G7 C'),n2=(N2,'C Dm,G7 C,Am Dm,G7 C,C7 F G7 C'),n3=(N3,'C G7 C D7,G7 F,Dm C F,G7,C,G7 C'),n4=(N4,'C C,Am Dm7 G7,C Dm7 G7,Em Dm7,G7 C'),n5=(N5,'C G F C Dm F G7 C C Am F C F G7 C C'),n6=(N6,'Am Dm,Am E7 Am Dm,Am E7,Am Dm,E7 Am'))
RUN='r:4 | r:2 r:1 g5:.25 a5 b5 d6 | r:4 | r:2 r:1 e6:.25 d6 c6 b5 | r:4 | r:2 r:1 c6:.25 a5 f5 d5 | r:4 | r:1 e6:.5 r c6 r r:1'   # answers for the tunes n1 to n4
def line8(S,ins,f,lo=31): S.out.append(ins+'/oom: '+f)
class P:                                                          # the accompaniments; R a room, h its chords, n the beats of the part, k its number, t the key of the tune
    def oompah(R,h,n,k,t,lo=55,hi=74): oompah(R.bass,h,lo,hi)
    def walk(R,h,n,k,t): R.bass.plucks(h,((0,'r'),(1,'5'),(2,'o'),(3,'5')),who=('cbp',),dyn='mf',lo=(33,)); R.bass.comp(h,(1.5,3.5),('vlap','vlnp'),'mp',55,74,.3)
    def tuba(R,h,n,k,t): R.bass.out.append('tuba/oom: '+' '.join(f'@{fmt(R.bass.t+x)} mf {nam(near(h.at(x+.01).bass if x%4==0 else h.at(x+.01).fifth,31))}.:.5' for x in range(0,n,2))); R.bass.comp(h,(1,3),('hrn','hrn') if k%2 else ('vlap','vlnp'),'mp',50,68,.3)
    def hula(R,h,n,k,t): R.bass.plucks(h,((0,'r'),(1.5,'5'),(2,'o'),(3.5,'5')),who=('cbp',),dyn='mf',lo=(33,)); R.bass.comp(h,(0,1,1.5,2.5,3,3.5),('cav','cav','cav'),'mp',60,77,.25)
    def steam(R,h,n,k,t): R.bass.figure('cbp',h,(0,0,1,0),.5,'mf',lo=33); R.bass.comp(h,(1,3),('acc','acc'),'mp',55,72,.3)
    def cancan(R,h,n,k,t): R.bass.plucks(h,((0,'r'),(1,'5'),(2,'r'),(3,'5')),who=('cbp',),dyn='mf',lo=(33,)); R.bass.comp(h,(.5,1.5,2.5,3.5),('pno','pno','pno') if k%2 else ('vlap','vlnp','vlnp'),'mp',57,76,.25)
    def circus(R,h,n,k,t): P.tuba(R,h,n,k,t); R.bass.comp(h,(1,3),('tbn','hrn'),'mp',48,65,.25)
    def bossa(R,h,n,k,t): R.bass.plucks(h,((0,'r'),(1.5,'5'),(2,'5'),(3.5,'r')),who=('cbp',),dyn='mf',lo=(33,)); R.bass.comp(h,(0,1,2.5,3),('vio','vio','vio'),'mp',52,70,.5)
    def jungle(R,h,n,k,t): R.bass.figure('mar',h,(0,2,1,2,3,2,1,2),.5,'mp',lo=45); R.bass.plucks(h,((0,'r'),(2.5,'5')),who=('cbp',),dyn='mf',lo=(33,))
    def space(R,h,n,k,t): R.bass.plucks(h,((0,'r'),),who=('cbp',),dyn='mf',lo=(33,)); R.bass.comp(h,(1,2),('vib','vib'),'mp',57,74,.7); R.bass.held(['ohm','ohw'],R.bass.voices(h,50,66,2),'p')
    def orbit(R,h,n,k,t): R.bass.figure('vib',h,(0,2,3) if n%3==0 else (0,2,3,2),1,'mp',lo=48); R.bass.plucks(h,((0,'r'),),who=('cbp',),dyn='mf',lo=(33,)); R.bass.held(['ohw','ohw'],R.bass.voices(h,57,74,2),'p')
    def tango(R,h,n,k,t): R.bass.plucks(h,((0,'r'),(1.5,'r'),(2,'5'),(3,'r')),who=('cbp','vcp'),dyn='mf',lo=(33,45)); R.bass.comp(h,(0,1.5,2,3),('acc','acc'),'mp',52,70,.25)
    def ghost(R,h,n,k,t): R.bass.figure('vcp',h,(0,2,1,2),.5,'mp',lo=40); R.bass.plucks(h,((0,'r'),(2,'r')),who=('cbp',),dyn='mf',lo=(33,)); R.bass.comp(h,(1,3),('vlap','vlnp'),'p',55,74,.3)
    def heavy(R,h,n,k,t): R.bass.figure('cbs',h,(0,0,1,0),.5,'mf',lo=33); R.bass.comp(h,(1,3) if k%2==0 else (.5,1.5,2.5,3.5),('hrn','tbn'),'mf',48,65,.3)
class D:
    def toy(R,h,n,k,t): R.drum.hits('xyl','c6',tuple(x+.5 for x in range(0,n,1)),'p',.2); beat(R.drum,'snr',{'c4':'x..x..x.x..xx.x.'},n,vel=30); R.drum.hits('bd','c2',tuple(range(0,n,2)),'mp',.4)
    def kit(R,h,n,k,t): R.drum.hits('kit','c4',tuple(range(0,n,2)),'mp',.3); R.drum.hits('kit','d4',tuple(range(1,n,2)),'mp',.3); beat(R.drum,'kit',{'g4':'x.o.x.o.'},n,vel=34)
    def latin(R,h,n,k,t): beat(R.drum,'kit',{'c5':'x.o.x.o.x.o.x.o.','c4':'x......xx......x'},n,vel=40); beat(R.drum,'bat',{'c4':'..x...x...x..xx.'},n,vel=34,lane='b')
    def drips(R,h,n,k,t): R.drum.hits('tsk','c4',tuple(x+y for x in range(0,n,4) for y in (1,2.5,3)),'mp',.2); beat(R.drum,'kit',{'g4':'x.o.x.oo'},n,vel=32); R.drum.hits('kit','c4',tuple(range(0,n,4)),'mp',.3)
    def parade(R,h,n,k,t): beat(R.drum,'snr',{'c4':'x..xx.x.x.x.xxxx'},n,vel=34); R.drum.hits('bd','c2',tuple(range(0,n,2)),'mp',.5); R.drum.hits('clash','c4',tuple(range(0,n,16)),'p',1)
    def shuffle(R,h,n,k,t): beat(R.drum,'kit',{'g4':'x.xxx.xx','f4':'....x...'},n,vel=34); R.drum.hits('kit','c4',tuple(range(0,n,2)),'mp',.3)
    def bossa(R,h,n,k,t): beat(R.drum,'kit',{'g4':'xxxxxxxx','f5':'x..x..x...x..x..'},n,vel=30); beat(R.drum,'kit',{'c4':'x..xx..x'},n,vel=34,lane='k')
    def wood(R,h,n,k,t): beat(R.drum,'tom',{'c3':'x..x..x.','g3':'....x..x'},n,vel=34); beat(R.drum,'tamb',{'c4':'..x...x.'},n,vel=30,lane='t')
    def waltz(R,h,n,k,t): R.drum.hits('tamb','c4',tuple(x+y for x in range(0,n,3) for y in (1,2)),'p',.3); R.drum.hits('tri','c4',tuple(range(0,n,6)),'mp',1); R.drum.hits('bd','c2',tuple(range(0,n,3)),'p',.4)
    def sparkle(R,h,n,k,t): R.drum.hits('tri','c4',tuple(range(0,n,3 if n%3==0 else 2)),'mp',1); R.drum.hits('glock','c7',tuple(x+.5 for x in range(1,n,3 if n%3==0 else 4)),'p',.2)
    def tango(R,h,n,k,t): beat(R.drum,'snr',{'c4':'x..xx.x.'},n,vel=30); R.drum.hits('anv','c6',tuple(range(0,n,4)),'p',.3); R.drum.hits('bd','c2',tuple(x+y for x in range(0,n,4) for y in (0,1.5,2,3)),'p',.4)
    def bones(R,h,n,k,t): beat(R.drum,'xyl',{'c6':'..x...x...x...xx'},n,vel=34); R.drum.hits('tsk','c4',tuple(range(1,n,2)),'mp',.2); R.drum.hits('bd','c2',tuple(range(0,n,4)),'mp',.4)
    def boss(R,h,n,k,t): R.drum.hits('bd','c2',tuple(range(0,n,2)),'mf',.5); beat(R.drum,'snr',{'c4':'..x...x...x.xxxx'},n,vel=38); R.drum.hits('timp','a2' if h.at(.01).third%12==(h.at(.01).root+3)%12 else 'c3',(0,8,16,24,30,31),'mf',.5); R.drum.hits('clash','c4',(0,16),'mf',1)
def floor(name,title,bpm,tr,form,leads,acc,dr,deco=('xyl','tptm'),meter=4,sw=0,hall='hall 1.5 0.2 1.0 0.9',mixes={},extra=None):
    """form: keys of tunes; leads: for every part 'instrument[+-octave],...'; deco: who answers, by turns"""
    if want and name not in want: return
    al=ORC+' scherz brasil acoustic chamber choir'; R=Room(name,'Not Tired: '+title,bpm,meter,{'*':al},dict(dict(lead='cl=1.35 bsn=1.6 kzo=.8 tpt=.75 picc=.9 whi=1.1 fla=1.15 acc=1.0 mar=1.4 vib=1.3 vln=1.25 fl=1.3 ob=1.2 tptm=.9 tuba=1.1 tbn=.9 glock=.7 xyl=1.0 hum=1.0 swan=.9 ohw=.7',
        deco='xyl=.9 tptm=1.0 picc=.8 glock=.8 whi=1.0 boing=.8 fl=1.1 cl=1.1 tbn=.9 kzo=.7 hrn=1.0 vib=1.0 mar=1.2 swan=.8 tpt=.7',drum='kit=.55 snr=.7 bd=.6 tri=1.0 tsk=.8 xyl=.6 bat=.8 tamb=1.6 clash=.5 anv=.4 tom=.9 glock=.5 timp=.8',
        bass='cbp=1.3 vcp=1.1 vlap=1.0 vlnp=1.0 pno=.8 tuba=1.0 hrn=.8 cav=.7 vio=1.0 acc=.7 mar=1.2 vib=.9 ohm=.35 ohw=.32 tbn=.7 cbs=1.1',box='cel=1.4 harp=1.0'),**mixes),hall=hall,tr=tr,sw=sw)
    for k,key in enumerate(form.split()):
        m,ht=T[key]; h=R.har(ht); n=int(h.len); (acc[k%len(acc)])(R,h,n,k,key); (dr[k%len(dr)])(R,h,n,k,key)
        for w in leads[k%len(leads)].split(','):
            o=0; i=w
            if w[-1] in '12' and w[-2] in '+-': o=int(w[-2:]); i=w[:-2]
            R.tune(i,m,'mf',o,lane='t')
        d=deco[k%len(deco)]; an=DA if key in 'aAk' else DB if key=='B' else RUN if key in ('n1','n2','n3','n4') else None
        if an: R.tune(d,an,'mf',0 if d in ('xyl','glock','picc','whi','fl','vib') else -1,'deco')
        elif meter==3: R.tune(d,'r:3 | r:1 e6:.5 g6 c7:1 | r:3 | r:1 d6:.5 f6 b6:1 | '*(n//12-1)+'r:3 | r:1 e6:.5 g6 c7:1 | r:3 | r:1 g6:.5 e6 c6:1','mp',-1,'deco')
        else: R.tune(d,'r:4 | r:2 e6:.25 d6 c6 b5 a5:.5 r | r:4 | r:4 | r:4 | r:2 d6:.25 c6 b5 a5 g#5:.5 r | r:4 | r:4','mf',0 if d in ('xyl','glock','picc','whi','fl','vib') else -1,'deco')
        if extra: extra(R,h,n,k,key,m)
        R.box(m,h); R.go(h)
    R.write()
def voices(*i):
    def f(R,h,n,k,key,m):
        if key in ('B','n4','W') or k%4==3: R.deco.held(list(i),R.deco.voices(h,57,74,len(i)),'p')
    return f
def boing(at): return lambda R,h,n,k,key,m: R.deco.hits('boing','d2',at,'mf',1) if k%2 else None
def all_():
    floor('nursery1','the Toy Heroes',144,0,'n1 a n1 B c n1 A n1',['tpt','kzo','picc+1,bsn','whi','bsn','tpt,picc+1','kzo,cl','tpt,cl'],[P.tuba,P.oompah],[D.toy,D.parade],('xyl','picc'),extra=boing((7,15,31)))
    floor('nursery2','the Little Train',152,5,'a n1 c A B n1 k n1',['glock+1,cl','whi','bsn','xyl,cl','vln','picc+1,cl','mar','glock+1,tptm'],[P.walk,P.oompah],[D.kit,D.toy],('whi','xyl'),sw=.06)
    floor('bath1','the Hula in the Tub',116,5,'n2 a n2 B k n2 A n2',['fla+1','mar','vib,fla','vln','mar,fla','fla+1,acc','acc','vib,mar'],[P.hula],[D.latin,D.drips],('mar','vib'),extra=voices('hum','hum'))
    floor('bath2','Soap and Steam',132,-2,'k n2 c n2 a B n2 A',['cl','acc','bsn','tptm,cl','whi','fla','acc,cl','tptm,mar'],[P.steam,P.hula],[D.drips,D.kit],('whi','xyl'),sw=.08)
    floor('music1','the Cancan',150,2,'n3 a n3 B A n3 c n3',['picc+1,cl','tpt','vln,cl','vln','tpt,picc+1','xyl,cl','bsn','picc+1,vln'],[P.cancan,P.circus],[D.parade,D.kit],('tpt','tbn'))
    floor('music2','the Grand Piano has Hiccups',126,-3,'a n3 k B n3 c A n3',['cl','vib,cl','tpt','vln','cl,vln','bsn','tptm,cl','tpt,cl'],[P.walk,P.cancan],[D.shuffle],('tpt','vib'),sw=.13)
    floor('garden1','the Flowers are Asleep',122,-2,'n4 a n4 B k n4 A n4',['fla','fl','cl,fla','vln','fla','fl,vib','fla,cl','vln,fla'],[P.bossa],[D.bossa],('fl','vib'),hall='hall 2.0 0.26 1.0 0.8',extra=voices('ohw','ohw'))
    floor('garden2','Hide and Seek',136,3,'a n4 c A n4 B k n4',['mar','fla,mar','bsn','fl,mar','cl','fl','mar,picc+1','fla,cl'],[P.jungle,P.bossa],[D.wood],('fl','mar'),hall='hall 2.0 0.26 1.0 0.8')
    floor('stars1','the Waltz round the Moon',168,0,'n5 w n5 W n5 w',['vib+1,fl','cel+1,cl','vln','fl','vib+1,vln','fl,cl'],[P.space,P.orbit],[D.waltz,D.sparkle],('glock','vib'),meter=3,hall='hall 2.8 0.34 1.0 0.7',extra=voices('ohw','ohw'),mixes=dict(lead='vib=1.3 fl=1.3 cel=1.3 cl=1.35 vln=1.2 swan=.8'))
    floor('stars2','the Sleepwalker',150,4,'w n5 v n5 W n5',['cl','fl,vib+1','bsn','vln','ob','fl,vln'],[P.orbit,P.space],[D.sparkle,D.waltz],('vib','glock'),meter=3,hall='hall 2.8 0.34 1.0 0.7')
    floor('attic1','Tango for a Ghost',120,0,'n6 m n6 B c n6 a n6',['acc','cl','vln','ob','bsn','vln,acc','cl','vln,tptm'],[P.tango],[D.tango],('vib','xyl'),hall='hall 2.2 0.28 1.0 0.8')
    floor('attic2','There was a Noise',138,-2,'m n6 c m n6 B n6 a',['bsn-1','xyl,cl','bsn','cl,picc+1','ob','hum','xyl,bsn-1','whi'],[P.ghost,P.tango],[D.bones],('xyl','vib'),hall='hall 2.2 0.28 1.0 0.8',extra=voices('ohm','ohw'))
    B='m {0} c {0} m B A {0}'; L=['tuba-2,bsn-1','tbn-1,cl','bsn-1','tpt,cl','tuba-2,tpt','cl,tbn-1','tpt,bsn-1','tuba-2,tpt']
    for nm,ti,bp,tr,key,ld,dc in (('nurseryb','Wumms',146,0,'n1',['tpt,tbn-1']+L[1:],('xyl','picc')),('bathb','Blubb',134,-1,'n2',['tuba-2,cl','acc,tbn-1','bsn-1','acc,tpt','tuba-2,mar','fla,tbn-1','tpt,acc','tuba-2,acc'],('mar','xyl')),
        ('musicb','Troete',150,2,'n3',['tuba-2,tpt','tpt,cl','tbn-1','picc+1,tpt','tuba-2,tpt','vln,hrn-1','tpt,tbn-1','tpt,picc+1'],('tpt','tbn')),('gardenb','Wurzel',140,-3,'n4',['tuba-2,bsn-1','fl,tbn-1','bsn-1','cl,mar','tuba-2,fl','vln','tpt,mar','fl,tbn-1'],('fl','mar')),
        ('atticb','Puenktchen',152,-1,'n6',['bsn-1,xyl','cl,tbn-1','bsn-1','xyl,tpt','tuba-2,xyl','hum,whi','tpt,bsn-1','xyl,tbn-1'],('xyl','vib'))):
        floor(nm,ti,bp,tr,B.format(key),ld,[P.heavy],[D.boss],dc,extra=boing((7,15,23,31)))
    floor('starsb','Schnuppe',184,-2,'v n5 w n5 W n5',['tuba-2,bsn-1','fl,hrn-1','tpt','vib+1,tbn-1','vln','tpt,fl'],[P.space,P.orbit],[D.waltz],('glock','vib'),meter=3,hall='hall 2.6 0.3 1.0 0.7',extra=voices('chm','chw'))
    floor('roof','on the Roof',148,2,'a n1 n3 B n6 n4 A n1',['tpt','picc+1,tpt','picc+1,cl','vln,hrn-1','vln,acc','fla,fl','tpt,picc+1','tpt,tbn-1'],[P.oompah,P.tuba,P.cancan,P.walk],[D.parade,D.kit],('tpt','xyl'),extra=voices('chw','chm'))
    floor('sun','the Sun is Awake',144,0,'m n1 c A n3 B m A',['tbn-1,bsn-1','tpt,picc+1','bsn-1,cl','tpt,hrn-1','picc+1,tpt','vln,hrn-1','tuba-2,tpt','tpt,tbn-1,picc+1'],[P.heavy],[D.boss],('tpt','picc'),extra=voices('chw','chm'))
    floor('bonus','Pillow Polka',160,0,'n3 a n1 A n2 k',['acc,picc+1','kzo','acc,tpt','xyl,acc','mar,fla','kzo,acc'],[P.tuba,P.cancan],[D.kit],('picc','xyl'))
    if not want or 'finale' in want: finale()
def finale():
    S=one('finale','Who puts the Dormice to Bed?','cel=1.3 harp=1.1 vln=1.1 vla=.9 ohw=.6 ohm=.5 fl=1.2 cl=1.2 hrn=.9 vc=1.0 cb=.9 glock=.5',76,4,ORC+' choir','hall 2.8 0.36 1.0 0.7'); S.mark('start','Almost the whole house')
    for k,(m,ht) in enumerate([(B1,HB),(A1,HA1),(N4,T['n4'][1]),(B1,HB),(A2,HA2),(A1,HA1)]):
        t=-3 if k<3 else 2 if k<5 else -3; h=Harm(ht,4,t); S.figure('harp',h,(0,2,3,4,5,4,3,2),.5,'p')
        if k<5: S.pad(h,'p',''); S.bass(h,'p','')
        for w,o,d in [(('cl',0,'mp'),),(('cel',1,'mf'),),(('fl',0,'mp'),('vln',0,'p')),(('vln',0,'mf'),('hrn',-1,'mp')),(('vln',0,'mf'),('fl',1,'mp'),('cel',1,'p')),(('cel',1,'mp'),)][k]: S.melody(w,m,d,'',tr=t,oct=o,lane='t')
        if k in (3,4): S.held(['ohm','ohw','ohw'],S.voices(h,55,74,3),'p')
        S.go(h)
    S.write(out+'finale.orc')
if __name__=='__main__': all_()
def thrift():                                                     # a piece names only the banks it plays from, all its layers the same ones: they share one set in memory
    import glob; B={os.path.basename(f)[:-5]:set(re.findall(r'^inst (\S+)',open(f).read(),re.M)) for f in sum((glob.glob(os.path.join(os.path.dirname(os.path.abspath(__file__)),p)) for p in ('../banks/*.bank','../../data/banks/*.bank')),[])}
    used=lambda s:set(re.findall(r'^([a-z]\w*)(?:/\w+)?: ',s,re.M)); P={}
    for f in sorted(glob.glob(out+'*.orc')): P.setdefault(os.path.basename(f)[:-4].rsplit('_',1)[0],[]).append(f)
    for fs in P.values():
        T={f:open(f).read() for f in fs}; U=set().union(*map(used,T.values())); w=re.search(r'^bank (.*)$',T[fs[0]],re.M)[1].split(); k=[b for i,b in enumerate(w) if any(u in B[b] and not any(u in B[c] for c in w[:i]) for u in U)] or w[:1]
        for f,s in T.items(): u=used(s); s=re.sub(r'^bank .*$','bank '+' '.join(k),s,count=1,flags=re.M); s=re.sub(r'^mix (.*)\n',lambda q:''.join(['mix '+' '.join(x for x in q[1].split() if x.split('=')[0] in u)+'\n']) if any(x.split('=')[0] in u for x in q[1].split()) else '',s,flags=re.M); open(f,'w').write(s)
if __name__=='__main__': thrift()
