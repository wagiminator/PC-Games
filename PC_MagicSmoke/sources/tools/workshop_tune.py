"""Late at the Bench: the tune of MAGIC SMOKE. Written with the score helpers of Soundgeneratoren (bank brasil), whose tools folder is needed to run it."""
import sys; sys.path.insert(0,'soundgen/tools')
DEST=sys.argv[1]; sys.argv=[sys.argv[0],'brasil_dummy']; import os; os.makedirs('brasil_dummy',exist_ok=True)
from brasil_pieces import *
S=Score('Late at the Bench',['hall 1.3 0.36 1.0 0.32','gain 1.0','mix bat=0.9'],'Easy evening swing for guitar, flute and accordion.'); S.bank='brasil'
STR=[[(0,'r',.9),(1,'C',.45),(2,'5',.9),(3,'C',.45)],[(0,'r',.9),(1,'C',.45),(2,'5',.9),(2.66,'c',.3),(3,'C',.45)]]
A='r:.66 e5:.34 g5:.66 a5:.34 c6:1.5 r:.5 | b5:.66 a5:.34 g5:.66 e5:.34 c#5:2 | r:.66 d5:.34 f5:.66 a5:.34 c6:1 a5:1 | b5:.66 g5:.34 f5:.66 d5:.34 b4:2 | r:.66 e5:.34 g5:.66 a5:.34 c6:1.5 r:.5 | bb5:.66 a5:.34 g5:.66 e5:.34 c5:2 | f5:1 a5:.66 g5:.34 ab5:1 f5:1 | e5:.66 g5:.34 e5:.66 d5:.34 c5:2'
HA='C6 A7 Dm7 G7 C6 C7 F6,Fm6 C6'
B='a5:1.5 g5:.5 f5:1 a5:1 | ab5:1.5 g5:.5 f5:2 | e5:1 g5:1 c6:1 b5:1 | bb5:1.5 a5:.5 g5:2 | a5:.66 f#5:.34 d5:.66 f#5:.34 a5:2 | c6:1.5 a5:.5 f#5:2 | g5:.66 a5:.34 b5:.66 c6:.34 d6:2 | b5:1 g5:1 f5:1 d5:1'
HB='F6 Fm6 Em7 A7 D7 D7 Dm7 G7'
def brush(h,k): beat(S,'bat',{'d5':'x..x..x..x..'} if k<2 else {'d5':'x..x.xx..x.x','e5':'...o.....o..'},h.len,vel=38+4*k)
S.speed(96); S.mark('intro'); h=H('C6 A7 Dm7 G7'); hits(S,h,STR,vel=54); S.go(h)
S.mark('a1','Flute'); h=H(HA); hits(S,h,STR,vel=54); brush(h,1); reel(S,'fla',A,58,cut=False,swell=4); S.go(h)
S.mark('b1','Accordion'); h=H(HB); hits(S,h,STR,vel=56); brush(h,2); reel(S,'acc',B,54,cut=False,swell=5); S.go(h)
S.mark('a2','Both'); h=H(HA); hits(S,h,STR,vel=56); brush(h,2); reel(S,'fla',A,60,cut=False,swell=4); S.held(['acc','acc'],S.voices(h,55,69,2),'pp','p'); S.go(h)
S.mark('gtr','Guitar alone'); h=H('C6 A7 Dm7 G7 C6 C7 F6,Fm6 C6'); hits(S,h,STR,vel=52); reel(S,'cav',A,46,cut=False,swell=3); S.go(h)
S.write(DEST,loop=(16,S.t))
