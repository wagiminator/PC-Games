"""Well, We Should Be Going: a farewell that cannot end. The tune of the garden party says goodbye every eight bars, and every time the last chord slips away to A minor: one more thing. Only the jingle after the last guest has gone lands on C.
going_party (foxtrot, accordion), going_late (bossa after midnight), going_herbert (the same guest in tuba size): five layers each, see not_tired.py; going_title, going_won, going_lost, going_start. should_be_going.py [folder]"""
import not_tired as N; from not_tired import *
import the_usual as U
ALL=ORC+' brasil acoustic chamber scherz'
LAY_MIX=dict(box='cel=1.4 harp=1.0 whi=.9')
A='g4:1 c5:.5 d5 e5:1.5 d5:.5 | e5:.5 f5 e5 d5 c5:1 a4 | d5:1 a4:.5 b4 c5:1.5 b4:.5 | d5:.5 e5 d5 c5 b4:1 g4 | g4:1 c5:.5 d5 e5:1.5 d5:.5 | e5:.5 f5 g5 a5 g5:1 e5 | f5:1 e5:.5 d5 c5:1 b4 | '
A1=A+'a4:2 r:.5 e5 d5 c5'; A2=A+'a4:1 r:.5 a4 b4:1 c5'; HA='C C,Am Dm G7 C C,C7 Dm7,G7 Am'
A3='g4:1 c5:.5 d5 e5:1.5 d5:.5 | e5:.5 f5 e5 d5 c5:1 a4 | d5:1 a4:.5 b4 c5:1.5 b4:.5 | d5:.5 e5 d5 c5 b4:1 g4 | a4:1 f5:.5 e5 d5:1.5 c5:.5 | e5:.5 g5 f5 e5 d5:1 c5 | d5:.5 e5 d5 c5 b4:1 d5 | c5:1 r:.5 g4 c5:1 r'; HA3='C C,Am Dm G7 F C,Am Dm7,G7 C'
B='a5:1.5 g5:.5 f5:1 a5 | g5:1.5 f5:.5 e5:1 c5 | f5:1.5 e5:.5 d5:1 f5 | e5:3 r:1 | a5:1.5 g5:.5 f5:1 a5 | g5:1.5 a5:.5 b5:1 c6 | b5:1 a5 g5 f#5 | g5:2 r:2'; HB='F C G7 C F C,Am D7 G7'
C='a4:.5 r c5 r e5:1 d5:.5 c5 | b4:.5 r d5 r e5:1 r | a4:.5 r c5 r e5:1 d5:.5 c5 | c#5:.5 r e5 r a5:1 r | f5:.5 r e5 r d5:1 c5:.5 b4 | c5:.5 r b4 r a4:1 r | b4:.5 c5 d5 d#5 e5:1 f5 | g5:.5 f5 d5 b4 g4:1 r'; HC='Am E7 Am A7 Dm Am G7 G7'
DA='r:4 | r:2 r:.5 c6:.25 b5 a5:.5 r | r:4 | r:2 r:.5 d6:.25 c6 b5:.5 r | r:4 | r:2 r:.5 e6:.25 d6 c6:.5 r | r:4 | r:1 c6:.5 r e6 r c6 r'
DB='r:3 c6:.25 a5 f5 a5 | r:3 g5:.25 e5 c5 e5 | r:3 b5:.25 g5 d5 g5 | r:1 c6:.5 g5 e5 g5 c6 r | r:3 c6:.25 a5 f5 a5 | r:4 | r:4 | r:1 g5:.5 r b5 r d6 r'
GA=dict(herbert=dict(lead=1.13,deco=2.68,drum=1.03,bass=.95,box=1.23),late=dict(lead=1.37,deco=1.72,drum=2.13,bass=.82,box=1.28),party=dict(lead=1.33,deco=1.07,drum=2.26,bass=1.08,box=1.17))
for k,v in GA.items(): GAIN['going_'+k]=v
def party():
    R=Room('going_party','Well, We Should Be Going',126,4,{'*':ALL},dict(lead='acc=1.1 cl=1.5 vln=1.25 fl=1.3 bsn=1.5',deco='vib=1.1 tptm=1.1 cl=1.1 picc=.8',drum='kit=.55 tri=1.0 tamb=1.5',bass='cbp=1.35 vio=1.1 vlnp=1.0',**LAY_MIX),sw=.08)
    F=[(A1,HA),(A3,HA3),(B,HB),(A1,HA),(C,HC),(A3,HA3),(B,HB),(A2,HA)]; W=[(('acc',0),),(('cl',0),('acc',0)),(('vln',0),),(('acc',0),('fl',1)),(('bsn',-1),),(('cl',0),),(('vln',0),('acc',-1)),(('acc',0),('cl',0),('fl',1))]
    for k,(m,ht) in enumerate(F):
        h=R.har(ht)
        if m is B: R.bass.plucks(h,((0,'r'),(1,'5'),(2,'o'),(3,'5')),who=('cbp',),dyn='mf',lo=(33,)); R.bass.comp(h,(1,2.5,3),('vio','vio','vio'),'mp',52,70,.5)
        else: oompah(R.bass,h,54,72,who=('vio','vio','vio'))
        R.drum.hits('kit','c4',tuple(range(0,32,2)),'mp',.3); R.drum.hits('kit','f4' if m is C else 'd4',tuple(range(1,32,2)),'mp',.3); beat(R.drum,'kit',{'g4':'x.o.x.oo'} if m is not C else {'f5':'x...x.x.'},32,vel=34)
        if k in (3,7): R.drum.hits('tamb','c4',tuple(x+.5 for x in range(32)),'p',.3)
        for w,o in W[k]: R.tune(w,m,'mf',o,lane='t')
        R.tune('vib' if k%2 else 'tptm',DB if m is B else DA if m is not C else 'r:32','mf',0 if k%2 else -1,'deco')
        if k in (3,7): R.tune('picc','r:4 | r:4 | r:3 a5:.25 b5 c6 d6 | r:4 | r:4 | r:4 | r:3 d6:.25 e6 f6 g6 | a6:.5 r r:3','mp',0,'deco')
        R.box(m,h,pad=False); R.tune('whi',m,'p',0,'box',lane='w'); R.go(h)
    R.write()
def late():
    R=Room('going_late','Well, We Should Be Going: after Midnight',104,4,{'*':ALL},dict(lead='fla=1.15 acc=1.0 vib=1.3 cl=1.5 vln=1.2',deco='vib=1.1 fl=1.1 harp=1.0',drum='kit=.5 tri=.9 snr=1.2',bass='vio=1.15 cbp=1.25',**LAY_MIX),tr=-3)
    F=[(A1,HA),(B,HB),(C,HC),(A3,HA3),(B,HB),(A2,HA)]; W=[(('fla',0),),(('vln',0),),(('cl',0),),(('vib',0),('fla',0)),(('acc',0),),(('cl',0),('fla',0))]
    for k,(m,ht) in enumerate(F):
        h=R.har(ht); R.bass.plucks(h,((0,'r'),(1.5,'5'),(2,'5'),(3.5,'r')),who=('cbp',),dyn='mf',lo=(33,)); R.bass.comp(h,(0,1,1.5,2.5,3.5) if k%2 else (.5,1.5,2,3.5),('vio','vio','vio'),'mp',52,70,.4)
        beat(R.drum,'kit',{'c5':'x.o.x.o.x.o.x.o.','c4':'x......xx......x'},32,vel=38); beat(R.drum,'tri',{'c4':'x...o.x.'},32,vel=28,lane='t')
        for w,o in W[k]: R.tune(w,m,'mf',o,lane='t')
        R.tune('vib' if k%2 else 'fl',DB if m is B else DA,'mp',0,'deco'); R.deco.figure('harp',h,(0,2,3,4),1,'p'); R.box(m,h,pad=False); R.tune('whi',m,'p',0,'box',lane='w'); R.go(h)
    R.write()
def herbert():
    R=Room('going_herbert','Uncle Herbert Says Goodbye',116,4,{'*':ALL},dict(lead='tuba=1.15 bsn=1.6 tbn=.9 tpt=.7 cl=1.3',deco='xyl=.9 picc=.8 boing=.8 tptm=1.1',drum='bd=.9 snr=.7 timp=.8 clash=.7',bass='tbn=.8 hrn=.9 vcs=1.1 cbs=1.1',**LAY_MIX),tr=-2)
    F=[(A1,HA),(C,HC),(A3,HA3),(B,HB),(C,HC),(A2,HA)]; W=[(('tuba',-2),('bsn',-1)),(('bsn',-1),('cl',0)),(('tbn',-1),('tpt',0)),(('tpt',0),('tbn',-1)),(('tuba',-2),('cl',0)),(('tuba',-2),('tpt',0))]
    for k,(m,ht) in enumerate(F):
        h=R.har(ht); R.bass.figure('cbs',h,(0,0,1,0),.5,'mf',lo=33); R.bass.comp(h,(1,3) if k%2==0 else (.5,1.5,2.5,3.5),('hrn','tbn'),'mf',48,65,.3); R.drum.hits('bd','c2',tuple(range(0,32,2)),'mf',.5); beat(R.drum,'snr',{'c4':'..x...x...x.xxxx'},32,vel=38); R.drum.hits('timp','c3',(0,8,16,24,30,31),'mf',.5); R.drum.hits('clash','c4',(0,16),'mp',1)
        for w,o in W[k]: R.tune(w,m,'f',o,lane='t')
        R.tune('xyl' if k%2 else 'tptm',DB if m is B else DA if m is not C else m,'mf',1 if k%2 and m is C else 0 if k%2 else -1,'deco'); R.deco.hits('boing','d2',(15,31),'mf',1)
        R.box(m,h,pad=False); R.tune('whi',m,'p',0,'box',lane='w'); R.go(h)
    R.write()
def title():
    S=one('title','Well, We Should Be Going','acc=.9 cl=1.3 vln=1.1 vio=1.1 cbp=1.2 glock=.5 fl=1.2 harp=1.0 vc=1.0',96,4,ORC+' brasil','hall 2.0 0.28 1.0 0.8'); S.mark('start','Half past eleven')
    for k,(m,ht) in enumerate([(A1,HA),(B,HB),(A3,HA3),(C,HC),(B,HB),(A2,HA)]):
        h=Harm(ht,4,0); S.plucks(h,((0,'r'),(2,'5')),who=('cbp',),dyn='mf',lo=(33,)); S.comp(h,(1,2.5,3),('vio','vio','vio'),'mp',52,70,.5)
        if k: S.pad(h,'p','')
        for w,o,d in [(('acc',0,'mp'),),(('vln',0,'mp'),),(('cl',0,'mf'),('acc',-1,'p')),(('cl',0,'mp'),),(('vln',0,'mf'),('fl',1,'mp')),(('acc',0,'mf'),('glock',0,'p'))][k]: S.melody(w,m,d,'',oct=o,lane='t')
        S.go(h)
    S.write(out+'going_title.orc')
def jingles():
    def j(name,f,bpm=120,mix='acc=1.1 cl=1.3 vlap=1.0 vlnp=1.0 tuba=.9 cel=1.2 harp=1.0 tpt=.7 clash=.5 kit=.6 vio=1.0'): S=one(name,name,mix,bpm,4,ORC+' brasil acoustic','hall 1.8 0.26 1.0 0.8'); f(S); S.write(out+name+'.orc',once=True)
    def won(S): m='f5:1 e5:.5 d5 c5:1 b4 | a4:1.5 r:2.5 | f5:1 e5:.5 d5 e5:1 b4 | c5:3 r:1'; h=Harm('Dm7,G7 Am Dm7,G7 C',4); S.melody('acc',m,'mf',''); S.melody('cl',m,'mf',''); oompah(S,h,54,72,who=('vlap','vlnp')); S.emit('cel',12,'mf','c5:.25 e5 g5 c6 e6 g6 c7:1.5'); S.emit('harp',12,'mf','c3:.25 g3 c4 e4 g4 c5 e5:1.5'); S.t+=17
    def lost(S): m='g4:1 c5:.5 d5 e5:1.5 d5:.5 | e5:.5 f5 g5 a5 g5:1 e5 | f5:.5 e5 d5 e5 f5 g5 a5 b5 | c6:1 g5:.5 g5 c6:1 r'; h=Harm('C C G7 C',4); S.melody('acc',m,'f',''); S.melody('tpt',m,'mf',''); oompah(S,h,54,72,who=('vlap','vlnp')); S.hits('clash','c4',(0,4,8,12,14),'mf',1); S.hits('kit','d4',(1,3,5,7,9,11,13),'mf',.3); S.t+=17
    def start(S): S.melody('acc','g4:.5 g4 c5 d5 e5:1 g5','mf',''); S.comp(Harm('C',4),(0,1,2,3),('vlap','vlnp'),'mf'); S.t+=5
    j('going_won',won,112); j('going_lost',lost,152); j('going_start',start,144)
if __name__=='__main__': party(); late(); herbert(); title(); jingles(); import not_tired_floors as F; F.thrift()
