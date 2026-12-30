"""The Feast: a dance in the camp behind the dunes. Hand drums, harp, whistle and fiddle, as even as can be, so that the feet join in."""
import sys; from rustic import *
S=Score('The Feast',['hall 1.5 0.26 1.0 0.40','gain 1.0','mix bod=1.15 kit=5 lyr=1.2 whi=1.7 fid=1.8 gtr=0.8 cbp=1.2','pan bod=0 lyr=-0.4 whi=0.15 fid=-0.2 gtr=0.35'],'Dance for hand drums, harp, whistle and fiddle.'); S.bank='acoustic folk chamber'; S.meter=4; S.speed(116)
def drums(n,g=2):
    beat(S,'bod',{'c4':'X.....X.x.......' if g<3 else 'X.....X.X.....o.','e4':'....x.......x.o.' if g<3 else '..o.x.oo..o.x.oo'},n,vel=64+4*g); 
    if g>1: beat(S,'kit',{'e5':'..o...o...o...oo','b4':'....x.......x...' if g>2 else '................'},n,vel=50+4*g,lane='k')
def low(pat,n,v=62): S.out.append('cbp: '+' '.join(f'@{fmt(S.t+b*4+x)} v{v+(5 if x==0 else 0)} {m}:{l}' for b in range(n) for x,m,l in pat[b%len(pat)]))
OST='d4:.5 a3 d4 eb4 d4 c4 bb3 a3'; G=[[(0,'d2',1.4),(1.5,'d2',.5),(2,'a2',1.4)],[(0,'d2',1.4),(1.5,'d2',.5),(2,'c3',1.4)],[(0,'g2',1.4),(1.5,'g2',.5),(2,'d3',1.4)],[(0,'a2',1.4),(1.5,'g2',.5),(2,'eb2',1.4)]]
def ost(n,v=54): reel(S,'lyr',' | '.join([OST,'d4:.5 a3 d4 eb4 f#4 eb4 d4 c4','g3:.5 d4 g4 a4 bb4 a4 g4 d4','eb4:.5 d4 c4 bb3 a3 bb3 c4 a3'][i%4] for i in range(n)),v,cut=False,long=9)
TA='d5:1 eb5:.5 f#5 g5:1 f#5:.5 eb5 | d5:1.5 c5:.5 d5:2 | g5:1 a5:.5 bb5 a5:1 g5:.5 f#5 | g5:.5 f#5 eb5 f#5 d5:2 | a5:1 bb5:.5 a5 g5:1 f#5:.5 g5 | a5:1.5 g5:.5 f#5:2 | g5:.5 f#5 eb5 d5 eb5 d5 c5 bb4 | a4:1 c5 d5:2'
TB='f#5:.5 g5 a5 g5 f#5 g5 a5 bb5 | a5:1 f#5 d5:2 | eb5:.5 f#5 g5 f#5 eb5 f#5 g5 a5 | g5:1 eb5 d5:2 | bb5:1.5 a5:.5 g5:1 f#5 | a5:1.5 g5:.5 f#5:1 eb5 | f#5:.5 eb5 d5 c5 d5 eb5 f#5 g5 | f#5:1 eb5 d5:2'
S.mark('drums','The drums call'); drums(16,1); S.t+=8; ost(2,46); S.t+=8; START=S.t
S.mark('whistle','The whistle'); drums(32,2); ost(8); low(G,8); reel(S,'whi',TA,62,pulse=2,long=1); S.t+=32
S.mark('fiddle','The fiddle answers'); drums(32,3); ost(8,58); low(G,8,66); reel(S,'fid',TB,68,pulse=2,long=1); S.t+=32
S.mark('clap','Only drums and hands'); drums(16,3); beat(S,'kit',{'b4':'x...x..xx...x...'},16,vel=66,lane='c'); S.t+=16
S.mark('all','Everybody'); drums(64,3); ost(16,60); low(G,16,70); reel(S,'whi',TA,66,pulse=2,long=1); reel(S,'fid',TA,60,tr=-12,pulse=2,long=1,lane='u'); reel(S,'fid',TB,72,at=32,pulse=2,long=1); reel(S,'whi',TB,58,at=32,pulse=2,long=1,lane='u'); S.t+=64
S.write(sys.argv[1],loop=(START,S.t))
