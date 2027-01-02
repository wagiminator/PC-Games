"""The Usual: a creeping tune for a comic burglary, in three versions of the same length and tempo that a game can switch between at any moment.
usual_band   a little salon band (clarinet, bassoon, plucked strings, xylophone, tuba): the gramophone is still there
usual_mouth  the same tune when the gramophone is gone: the burglar plays it himself on a kazoo, hums, clicks his tongue
usual_hush   what is left when she looks up: a held breath, a clicking tongue
Also: usual_title (both together, broad), and the little fanfares. the_usual.py [folder]"""
import sys; from rustic import *
out=(sys.argv[1] if len(sys.argv)>1 else '../songs')+'/'; H=lambda t: Harm(t,4)
def new(title,head,note,bank): S=Score(title,head,note); S.bank=bank; S.meter=4; S.speed(116); return S
def swing(S,k=.10):                                                     # the off-beat quavers come a little late
    import re
    def w(m):
        b=float(m[1]); f=b%1; b=b-f+(f+k*(f/.5) if f<=.5 else .5+k+(f-.5)*(1-2*k)) if f else b; return '@'+fmt(round(b,3))
    S.out=[l if l.startswith((';','mark','tempo')) else re.sub(r'@([\d.]+)(?=\s)',w,l) for l in S.out]
# the tune: tiptoes, a stop, a look round, tiptoes again
A='g4:.5 r a4 r bb4 r c#5 r | d5:1 c#5:.5 d5 r:1 d5:.5 r | eb5:.5 d5 c5 r a4 c5 bb4 r | g4:.5 r d4 r g4:1 r:1'
A2='g4:.5 r a4 r bb4 r c#5 r | d5:1 c#5:.5 d5 r:1 g5:.5 r | f5:.5 eb5 d5 r c5 bb4 a4 r | bb4:.5 a4 f#4 r g4:1 r:1'
B='bb4:1.5 c5:.5 d5:1 f5 | eb5:.5 d5 c5 bb4 c5:1 r | a4:1.5 bb4:.5 c5:1 eb5 | d5:.5 c5 bb4 a4 bb4:1 r | bb4:1.5 c5:.5 d5:1 g5 | f5:.5 eb5 d5 c5 d5:1 r | c5:.5 r bb4 r a4 r eb5 r | d5:1.5 c5:.5 a4:.5 f#4 d4 r'
HA='Gm Gm Cm D7 Gm Gm Cm,D7 Gm'.replace('Cm D7 Gm Gm Cm,D7 Gm','Cm,D7 Gm Gm Gm Cm,D7 D7,Gm'); HB='Bb F7 F7 Bb Gm,Eb Bb Cm D7'
FORM=((A+' | '+A2,HA),(A+' | '+A2,HA),(B,HB),(A+' | '+A2,HA)); L=32*len(FORM)
def pah(S,h,ins,dyn,lo=55,hi=70):
    v=S.voices(h,lo,hi,3)
    for t,l,ns in v:
        for x in range(int(l)):
            if (t+x)%2==1: S.emit(ins+'/pah',t+x,dyn,'+'.join(map(nam,ns))+'.:.4')
def bass(S,h,ins,dyn,lo):
    S.out.append(f'{ins}/oom: '+' '.join(f'@{fmt(S.t+t+x)} {dyn} {nam(near(c.bass if (t+x)%4==0 else c.fifth,lo))}.:.6' for t,l,c in h.items for x in range(int(l)) if (t+x)%2==0))
def band():
    S=new('The Usual',['hall 1.1 0.16 1.0 0.9','gain 1.3','mix xyl=1.1 bsn=1.6 cl=1.4 tuba=1.0 vlap=1.3 vcp=1.3 fl=1.2 tri=1.4 tptm=1.1'],'Salon music for a burglary. Loops.','orchestra film')
    S.mark('start','The usual')
    for k,(m,ht) in enumerate(FORM):
        h=H(ht); bass(S,h,'tuba' if k%2 else 'cbp','mf',34); pah(S,h,'vlap','mp')
        if k==0: S.melody('bsn',m,'mf','',oct=-1)
        if k==1: S.melody('cl',m,'mf',''); S.melody('bsn',m,'mp','',oct=-1); S.hits('tri','c4',tuple(range(3,32,8)),'mp'); S.melody('tptm','r:7 bb4:.25 a4:.75 | r:7 eb5:.25 d5:.75 | r:7 bb4:.25 a4:.75 | r:8','mf','',touch='')
        if k==2: S.melody('vln',m,'mf','f',harm=h); S.melody('xyl',m,'mp','',oct=1); S.below('cl',m,h,'mp','')
        if k==3: S.melody('xyl',m,'mf','',oct=1); S.melody('cl',m,'mf',''); S.melody('bsn',m,'mf','',oct=-1); S.melody('picc','r:12 g5:.25 a5 bb5 c6 d6:.5 r:2.5 | r:12 d6:.25 c6 bb5 a5 g5:.5 r:2.5','mp','')
        S.go(h)
    swing(S); S.write(out+'usual_band.orc')
def mouth():
    S=new('The Usual, from memory',['hall 0.7 0.12 0.9 0.8','gain 1.3','mix kzo=1.0 bom=1.0 hum=.8 tsk=.9 whi=.9 boing=.9'],'The same tune without a gramophone. Loops.','scherz')
    S.mark('start','From memory')
    for k,(m,ht) in enumerate(FORM):
        h=H(ht); bass(S,h,'bom','mf',36); S.hits('tsk','e4',tuple(x+1 for x in range(0,32,2)),'mp',.3); S.hits('tsk','f4',tuple(x+3.5 for x in range(0,32,8)),'mp',.3)
        if k==0: S.melody('kzo',m,'mf','')
        if k==1: S.melody('kzo',m,'mf',''); S.melody('hum',m,'mp','',oct=-1); S.hits('boing','g2',(15,31),'mf',1)
        if k==2: S.melody('whi',m,'mf','',oct=1); S.held(['hum','hum'],S.voices(h,50,64,2),'mp')
        if k==3: S.melody('kzo',m,'f',''); S.below('kzo',m,h,'mp',''); S.melody('tsk',''.join('c4:.5 r r r c4 d4 r r | ' for _ in range(8)).rstrip(' |'),'mf',''); S.hits('boing','d3',(27,),'mf',1)
        S.go(h)
    swing(S); S.write(out+'usual_mouth.orc')
def hush():
    S=new('The Usual, not a sound',['hall 1.4 0.2 1.0 0.9','gain 1.2','mix tsk=.7 vlnt=1.5'],'What is left of the tune while she is looking. Loops.','orchestra scherz')
    S.mark('start','Not a sound')
    for k,(m,ht) in enumerate(FORM): h=H(ht); S.emit('vlnt',0,'p','d6+eb6:32'); S.hits('tsk','c4',tuple(range(0,32,2)),'mp',.3); S.hits('tsk','d4',tuple(range(1,32,2)),'p',.3); S.emit('vct',0,'pp','g2:32'); S.go(h)
    S.write(out+'usual_hush.orc')
def title():
    S=new('The Usual, title',['hall 1.8 0.2 1.2 0.8','gain 1.15','mix xyl=1 bsn=1.6 cl=1.4 kzo=.7 bom=.7 vln=1.3 clash=1.5 timp=.8 tpt=.8 tsk=.7'],'The whole band and the burglar. Loops.','orchestra film scherz'); S.speed(112)
    S.mark('intro','Curtain'); h=H('Gm D7'); S.emit('bsn',0,'f','g2!:.5 r d2!:.5 r g2!:.5 r:1.5 | a2!:.5 r f#2 r d2!:1 r:1'); S.hits('timp','d2',(4,5,6),'mf'); S.hits('tsk','c4',(3,3.5,7,7.5),'f',.3); S.go(h); S.mark('start','The usual')
    for k,(m,ht) in enumerate(((A+' | '+A2,HA),(B,HB),(A+' | '+A2,HA),(B,HB))):
        h=H(ht); bass(S,h,'tuba','mf',34); pah(S,h,'vlap','mf'); beat(S,'snr',{'c4':'..x...x...x...xx'},32,vel=26)
        if k==0: S.melody('cl',m,'mf',''); S.melody('bsn',m,'mf','',oct=-1)
        if k==1: S.melody('vln',m,'f','',harm=h); S.melody('tptm','bb3:2 d4 | c4:2 a3 | eb4:2 c4 | d4:2 f4 | g4:2 eb4 | d4:4 | c4:2 eb4 | d4:2 c4','mp','')
        if k==2: S.melody('kzo',m,'mf',''); S.melody('xyl',m,'mf','',oct=1); S.melody('bsn',m,'mf','',oct=-1); S.hits('tri','c4',tuple(range(3,32,4)),'mp')
        if k==3: S.melody('vln',m,'f','',harm=h); S.melody('kzo',m,'mf',''); S.melody('xyl',m,'mp','',oct=1); S.below('cl',m,h,'mf',''); S.hits('clash','c4',(0,16),'mf',3)
        S.go(h)
    swing(S); S.write(out+'usual_title.orc')
def jingle(name,text,bank,bpm,f): S=new(name,['hall 1.2 0.18 1.0 0.9','gain 1.3'],text,bank); S.speed(bpm); f(S); S.write(out+name+'.orc',once=True)
def won(S):
    S.melody('kzo','g4:.5 g4:.25 g4 c5:.5 e5 g5:1 e5:.5 g5 | c6:2 r:2','f',''); S.melody('kzo','e4:.5 e4:.25 e4 g4:.5 c5 e5:1 c5:.5 e5 | e5:2 r:2','mf','',lane='b'); S.emit('bom',0,'f','c2:.5 r c2 r g2 r c2 r | c2:1'); S.hits('tsk','e4',(.5,1.5,2.5,3,3.5,4),'mf',.3); S.hits('boing','g2',(5.5,),'f',2); S.t+=8
def lost(S): S.emit('kzo',0,'f','f4:.66 e4 eb4 d4:3'); S.emit('kzo/b',0,'mf','ab3:.66 g3 f#3 f3:3'); S.emit('bom',2,'f','bb1:1'); S.t+=6
def swiped(S): S.emit('xyl',0,'mf','g5:.25 bb5 d6 g6:.5'); S.emit('kzo',0,'mf','g4:.25 bb4 d5 g5:.5'); S.t+=2
def hmm(S): S.emit('bsn',0,'f','d3:.35 c#3:.35 c3:.9'); S.hits('tsk','c4',(1.8,),'f',.3); S.t+=3
if __name__=='__main__':
    band(); mouth(); hush(); title(); jingle('usual_won','He got away with it.','scherz',126,won); jingle('usual_lost','He did not.','scherz',100,lost); jingle('usual_swipe','Something has changed hands.','orchestra scherz film',150,swiped); jingle('usual_hmm','She has a feeling.','orchestra scherz',100,hmm)
