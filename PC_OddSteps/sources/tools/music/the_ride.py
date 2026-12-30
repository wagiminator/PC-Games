"""The Ride: the tune that has been walked note for note, now as a gallop over the dunes. Drums, harp, whistle, fiddle and steel strings."""
import sys; from rustic import *
S=Score('The Ride',['hall 1.8 0.28 1.1 0.42','gain 1.0','mix bod=1.2 kit=4.6 lyr=1.3 whi=1.7 fid=1.8 gtr=0.9 cbp=1.25','pan bod=0 lyr=-0.4 whi=0.2 fid=-0.2 gtr=0.35'],'Gallop for hand drums, harp, whistle, fiddle and guitar.'); S.bank='acoustic folk chamber'; S.meter=4; S.speed(132)
def drums(n,g=2):
    beat(S,'bod',{'c4':'X..xX..xX..xX.xx','e4':'..o...o...o...oo' if g<3 else '..x...x...x.o.xo'},n,vel=62+5*g)
    if g>1: beat(S,'kit',{'e5':'..o...o...o...o.','b4':'....x.......x..x' if g>2 else '....x.......x...'},n,vel=50+4*g,lane='k')
def low(pat,n,v=64): S.out.append('cbp: '+' '.join(f'@{fmt(S.t+b*4+x)} v{v+(6 if x==0 else 0)} {m}:{l}' for b in range(n) for x,m,l in pat[b%len(pat)]))
bar=lambda a,b,c: [(0,a,.9),(1,b,.45),(1.5,a,.45),(2,a,.9),(3,b,.45),(3.5,c,.45)]
G=[bar('d2','a2','c3'),bar('d2','a2','d3'),bar('g2','d3','bb2'),bar('d2','a2','c3'),bar('g2','d3','bb2'),bar('eb2','bb2','g2'),bar('a2','eb3','g2'),bar('d2','a2','d3')]
O=['d4:.5 a4 d5 a4 f#4 a4 d5 a4','d4:.5 a4 d5 a4 f#4 a4 d5 a4','g3:.5 d4 g4 d4 bb3 d4 g4 d4','d4:.5 a4 d5 a4 f#4 a4 d5 a4','g3:.5 d4 g4 d4 bb3 d4 g4 d4','eb4:.5 g4 bb4 g4 eb4 g4 bb4 g4','a3:.5 eb4 g4 eb4 a3 eb4 g4 eb4','d4:.5 a4 d5 a4 f#4 a4 d5 a4']
def ost(n,v=54): reel(S,'lyr',' | '.join(O[i%8] for i in range(n)),v,cut=False,long=9)
TA='d5:1 eb5 f#5 g5 | a5:1.5 g5:.5 f#5:1 eb5 | d5:1 a5 g5 bb5 | a5:1.5 g5:.5 f#5:2 | g5:1 a5 bb5 c6 | d6:1.5 c6:.5 bb5:1 a5 | g5:1 f#5 eb5 f#5 | d5:4'
TB='d6:1 c6:.5 d6 eb6:1 d6 | c6:1 bb5 a5 f#5 | g5:.5 a5 bb5 a5 g5:1 bb5 | a5:1.5 bb5:.5 a5:2 | d6:1 c6:.5 bb5 a5:1 g5 | bb5:1 a5:.5 g5 f#5:1 g5 | a5:.5 bb5 a5 g5 f#5:1 eb5 | d5:3 a4:1'
S.mark('gallop','It sets off'); drums(16,2); low(G,4); S.t+=8; ost(2,50); S.t+=8; START=S.t
S.mark('tune','The tune'); drums(32,2); ost(8); low(G,8); reel(S,'whi',TA,66,pulse=2,long=1); S.t+=32
S.mark('answer','The fiddle answers'); drums(32,3); ost(8,56); low(G,8,68); reel(S,'fid',TB,70,tr=-12,pulse=2,long=1); S.t+=32
S.mark('all','Everybody'); drums(32,3); ost(8,60); low(G,8,72); reel(S,'whi',TA,70,pulse=2,long=1); reel(S,'fid',TA,68,tr=-12,pulse=2,long=1,lane='u'); S.t+=32
S.mark('high','Over the crest'); drums(32,3); ost(8,60); low(G,8,72); reel(S,'fid',TB,74,pulse=2,long=1); reel(S,'whi',TB,56,pulse=2,long=1,lane='u'); S.t+=32
S.write(sys.argv[1],loop=(START,S.t))
