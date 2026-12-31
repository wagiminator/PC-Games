"""The other addresses of The Usual: a sneaking tune for each, again in three versions of the same length and tempo that a game can switch between at any
moment (name_band, name_mouth, name_hush). shanty: a captain with a squeezebox; night: a museum after closing time, music box and tiptoes;
musette: a painter's attic, a waltz from the radio; home: the burglar puts his feet up. the_usual2.py [folder]"""
import the_usual as U; from the_usual import *
def base(name,title,bpm,meter,mix,bank,hall='hall 1.1 0.16 1.0 0.9'): S=Score(title,[hall,'gain 1.3','mix '+mix],'A burglary with music. Loops.'); S.bank=bank; S.meter=meter; S.speed(bpm); S.mark('start',title); return S
def on(S,h,ins,dyn,beats,lo,bar,l=.6,fifth=True):                       # bass notes on given beats of a bar
    S.out.append(f'{ins}/oom: '+' '.join(f'@{fmt(S.t+b*bar+x)} {dyn} {nam(near(h.at(b*bar+x+.01).fifth if fifth and k%2 else h.at(b*bar+x+.01).bass,lo))}.:{l}' for b in range(int(h.len//bar)) for k,x in enumerate(beats)))
def off(S,h,ins,dyn,beats,bar,lo=55,hi=70,l=.35,n=3):
    v=S.voices(h,lo,hi,n)
    for t,L_,ns in v:
        for b in range(int(h.len//bar)):
            for x in beats:
                if t<=b*bar+x<t+L_: S.emit(ins+'/pah',b*bar+x,dyn,'+'.join(map(nam,ns))+f'.:{l}')
def quiet(name,title,bpm,meter,form,bar,ticks,low,high):
    S=base(name,title+', not a sound',bpm,meter,'tsk=.7 vlnt=1.5','orchestra scherz','hall 1.4 0.2 1.0 0.9')
    for m,ht in form:
        h=Harm(ht,bar); S.emit('vlnt',0,'p',f'{high}:{fmt(h.len)}'); S.emit('vct',0,'pp',f'{low}:{fmt(h.len)}')
        for i,x in enumerate(ticks): S.hits('tsk','c4' if i%2==0 else 'd4',tuple(b*bar+x for b in range(int(h.len//bar))),'mp' if i==0 else 'p',.3)
        S.go(h)
    S.write(out+name+'_hush.orc')
def hum_it(name,title,bpm,meter,form,bar,beats,clicks,lead,oct=(0,0,1,0,0,0),swung=False):   # without the instrument somebody has to do it by mouth
    S=base(name,title+', from memory',bpm,meter,'kzo=1.0 bom=1.0 hum=.9 tsk=.9 whi=.9 boing=.9','scherz','hall 0.7 0.12 0.9 0.8')
    for k,(m,ht) in enumerate(form):
        h=Harm(ht,bar); on(S,h,'bom','mf',beats,36,bar); S.hits('tsk','e4',tuple(b*bar+x for b in range(int(h.len//bar)) for x in clicks),'mp',.3); w=lead[k%len(lead)]; S.melody(w,m,'mf','',oct=oct[k%len(oct)] if w=='whi' else 0)
        if w!='hum' and k%2: S.melody('hum',m,'mp','',oct=-1)
        if k%2: S.hits('boing','g2',(h.len-1,),'mf',1)
        S.go(h)
    if swung: swing(S)
    S.write(out+name+'_mouth.orc')
# ---- shanty, six quavers to the bar
SA='d4:.5 f4 a4 a4:1 g4:.5 | f4:.5 e4 f4 d4:1 r:.5 | c4:.5 e4 g4 g4:1 f4:.5 | e4:.5 d4 e4 c4:1 r:.5 | d4:.5 f4 a4 a4:1 b4:.5 | c5:.5 b4 a4 g4:1 r:.5 | f4:.5 e4 d4 e4 d4 c#4 | d4:1 a3:.5 d4:1 r:.5'; HSA='Dm Dm C C Dm G Dm,A Dm'
SB='d5:1 d5:.5 c5:1 a4:.5 | b4:.5 a4 g4 a4:1 r:.5 | d5:1 d5:.5 e5:1 d5:.5 | c5:.5 b4 a4 g4:1 r:.5 | f4:.5 g4 a4 d5:1 a4:.5 | b4:.5 a4 g4 e4:1 r:.5 | f4:.5 e4 d4 e4 d4 c#4 | d4:1 a3:.5 d4:1 r:.5'; HSB='Dm G Dm C Dm Em Dm,A Dm'
SF=((SA,HSA),(SA,HSA),(SB,HSB),(SB,HSB),(SA,HSA),(SB,HSB))
def shanty():
    S=base('shanty','All Shipshape',148,3,'acc=1.0 tuba=3.4 vlap=1.0 bsn=1.4 picc=1.0 vln=2.0 tamb=.9 bd=.8 cl=1.3','orchestra film brasil')
    for k,(m,ht) in enumerate(SF):
        h=Harm(ht,3); on(S,h,'tuba','mf',(0,1.5),36,3); off(S,h,'vlap','mp',(1,2.5),3); S.hits('bd','c4',tuple(range(0,int(h.len),3)),'mp',.5)
        if k==0: S.melody('bsn',m,'mf','')
        if k==1: S.melody('acc',m,'mf','',oct=1); S.melody('bsn',m,'mp','')
        if k==2: S.melody('acc',m,'mf',''); S.below('acc',m,h,'mp','')
        if k==3: S.melody('vln',m,'mf',''); S.melody('acc',m,'mp','',oct=-1); S.hits('tamb','c4',tuple(range(0,24,3)),'mp',.4)
        if k==4: S.melody('picc',m,'mf','',oct=2); S.melody('acc',m,'mf','',oct=1); S.melody('bsn',m,'mf','')
        if k==5: S.melody('acc',m,'f',''); S.melody('vln',m,'mf',''); S.below('cl',m,h,'mp',''); S.hits('tamb','c4',tuple(range(0,24,3)),'mp',.4)
        S.go(h)
    S.write(out+'shanty_band.orc'); hum_it('shanty','All Shipshape',148,3,SF,3,(0,1.5),(1,2.5),('kzo','kzo','whi','whi','hum','kzo'),(0,0,0,0,0,0)); quiet('shanty','All Shipshape',148,3,SF,3,(0,1.5),'d2','a5+bb5')
# ---- night, on tiptoe
NA='c5:.5 r eb5 r d5 r b4 r | c5:.5 b4 c5 g4 ab4:1 r:1 | f4:.5 r ab4 r g4 r eb4 r | d4:.5 eb4 d4 b3 c4:1 r:1 | c5:.5 r eb5 r f5 r f#5 r | g5:.5 f#5 g5 d5 eb5:1 r:1 | ab5:.5 g5 f5 eb5 d5 c5 b4 d5 | c5:.5 r g4 r c4:1 r:1'; HNA='Cm,G Cm,Fm Fm,Cm G,Cm Cm,F G,Cm Fm,G Cm'
NB='eb5:1.5 d5:.5 c5:1 g4 | ab4:1.5 bb4:.5 c5:1 r | f5:1.5 eb5:.5 d5:1 bb4 | eb5:3 r:1 | c5:1.5 bb4:.5 ab4:1 eb5 | d5:1.5 c5:.5 b4:1 r | ab4:.5 b4 d5 f5 ab5:1 g5:.5 f5 | d5:.5 b4 g4 f4 d4:.5 r:1.5'; HNB='Cm Ab Bb Eb Ab G G7 G7'
NF=((NA,HNA),(NA,HNA),(NB,HNB),(NA,HNA))
def night():
    S=base('night','Closed for the Night',104,4,'cel=1.15 cbp=.9 vlap=1.0 vcp=1.2 bsn=1.6 vib=1.0 xyl=.8 cl=1.2 tri=1.0 harp=1.1','orchestra film','hall 1.9 0.24 1.0 0.8')
    for k,(m,ht) in enumerate(NF):
        h=Harm(ht,4); on(S,h,'cbp','mf',(0,2),34,4); off(S,h,'vlap','p' if k==0 else 'mp',(1,3),4)
        if k==0: S.melody('cel',m,'mf','')
        if k==1: S.melody('cel',m,'mf',''); S.melody('bsn',m,'mf','',oct=-1); S.hits('tri','c4',(7,15,23,31),'mp')
        if k==2: S.melody('vib',m,'mf',''); S.melody('cel',m,'mp','',oct=1); S.figure('harp',h,(0,1,2,1),.5,'p')
        if k==3: S.melody('xyl',m,'mf','',oct=1); S.melody('cel',m,'mf',''); S.melody('bsn',m,'mf','',oct=-1); S.below('cl',m,h,'mp','',oct=-1)
        S.go(h)
    swing(S,.08); S.write(out+'night_band.orc'); hum_it('night','Closed for the Night',104,4,NF,4,(0,2),(1,3),('hum','whi','hum','kzo'),(0,0,0,0),True); quiet('night','Closed for the Night',104,4,NF,4,(0,2),'c2','g5+ab5')
# ---- musette
MA='e5:1 c5:.5 b4 a4:1 | e5:1 c5:.5 b4 a4:1 | f5:.5 e5 d5 c5 b4 a4 | g#4:2 r:1 | d5:1 b4:.5 a4 g#4:1 | d5:1 b4:.5 a4 g#4:1 | e5:.5 d5 c5 b4 a4 g#4 | a4:2 r:1'; HMA='Am Am Dm E E E Am,E Am'
MB='g5:1.5 f5:.5 e5:1 | e5:1 d5:.5 c5 g4:1 | f5:1.5 e5:.5 d5:1 | d5:1 c5:.5 b4 g4:1 | e5:1.5 d5:.5 c5:1 | c5:1 b4:.5 a4 f4:1 | b4:.5 c5 d5 e5 f5 g#5 | e5:2 r:1'; HMB='C C G G Am F E E'
MF=((MA,HMA),(MA,HMA),(MB,HMB),(MB,HMB),(MA,HMA),(MA,HMA))
def musette():
    S=base('musette','The Light Is All Wrong',164,3,'acc=1.0 cbp=1.0 vio=.9 vlap=.9 cl=1.3 vln=2.0 picc=1.2 tri=1.2','orchestra film brasil')
    for k,(m,ht) in enumerate(MF):
        h=Harm(ht,3); on(S,h,'cbp','mf',(0,),36,3); off(S,h,'vio' if k%2==0 else 'vlap','mp',(1,2),3)
        if k==0: S.melody('acc',m,'mf','')
        if k==1: S.melody('acc',m,'mf',''); S.below('acc',m,h,'mp','')
        if k==2: S.melody('vln',m,'mf','',harm=h); S.melody('acc',m,'mp','',oct=-1)
        if k==3: S.melody('acc',m,'mf',''); S.melody('cl',m,'mp','',oct=-1); S.hits('tri','c4',tuple(range(0,24,6)),'mp')
        if k==4: S.melody('cl',m,'mf',''); S.melody('picc',m,'mp','',oct=1)
        if k==5: S.melody('acc',m,'f',''); S.melody('vln',m,'mf','',harm=h); S.below('cl',m,h,'mp','')
        S.go(h)
    S.write(out+'musette_band.orc'); hum_it('musette','The Light Is All Wrong',164,3,MF,3,(0,),(1,2),('kzo','hum','whi','kzo','whi','kzo'),(0,0,0,0,0,0)); quiet('musette','The Light Is All Wrong',164,3,MF,3,(0,),'a1','e5+f5')
# ---- home: the old tune with its feet up; once the radio is gone he hums it himself
def homely():
    form=[(a,b) for a,b in FORM]; S=base('home','Feet Up',104,4,'vib=1.0 tptm=2.0 vlap=.9 cbp=1.0 cl=1.2 kzo=.6 cel=1.3 bsn=1.5','orchestra film scherz')
    for k,(m,ht) in enumerate(form):
        h=Harm(ht,4); on(S,h,'cbp','mf',(0,2),34,4); off(S,h,'vlap','mp',(1,3),4)
        if k==0: S.melody('vib',m,'mf','')
        if k==1: S.melody('cl',m,'mf',''); S.melody('bsn',m,'mp','',oct=-1)
        if k==2: S.melody('tptm',m,'mf',''); S.melody('vib',m,'mp','')
        if k==3: S.melody('vib',m,'mf',''); S.melody('cel',m,'mp','',oct=1); S.melody('cl',m,'mf','')
        S.go(h)
    swing(S,.12); S.write(out+'home_band.orc'); hum_it('home','Feet Up',104,4,form,4,(0,2),(1,3),('hum','kzo','whi','hum'),(0,0,1,0),True); quiet('home','Feet Up',104,4,form,4,(0,2),'g1','d5+eb5')
if __name__=='__main__': shanty(); night(); musette(); homely()
