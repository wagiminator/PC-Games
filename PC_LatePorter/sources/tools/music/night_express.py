"""Night Express: swing with fiddle, clarinet, guitar and bass; the wheels of a sleeping car set the beat."""
import sys,re; from rustic import *
S=Score('Night Express',['hall 1.2 0.24 0.9 0.38','gain 1.1','mix sv=2.3 cl=1.9 gtr=0.85 cbp=1.15 kit=3.4 vlap=1.2','pan sv=-0.3 cl=0.3 gtr=0.15 cbp=-0.05 kit=0 vlap=-0.5'],'Swing band in a sleeping car.'); S.bank='acoustic folk orchestra'; S.meter=4
H=lambda t: Harm(t,4); A='Dm6 Dm6 Gm6 Gm6 A7 A7 Dm6 A7'; A2='Dm6 Dm6 Gm6 Gm6 A7 A7 Dm6,A7 Dm6'; B='Gm6 Gm6 Dm6 Dm6 E7 E7 A7 A7'
T1='r:.5 a4 d5 e5 f5:1 a5 | b5:1 a5:.5 f5 d5:2 | r:.5 g4 bb4 d5 e5:1 g5 | f5:.5 e5 d5 bb4 g4:2 | r:.5 a4 c#5 e5 g5:1 bb5 | a5:.5 g5 e5 c#5 a4:2 | '
Ta=T1+'d5:.5 e5 f5 g5 a5 f5 d5 b4 | a4:1 c#5:.5 e5 a4:1 r'; Tb=T1+'d5:.5 f5 e5 c#5 d5:1 a4 | d5:1 r r:2'
TB='bb5:1.5 a5:.5 g5:1 e5 | d5:1 bb4 g4:2 | a5:1.5 g5:.5 f5:1 d5 | b4:1 d5 a4:2 | g#4:.5 b4 d5 e5 g#5:1 b5 | d6:1.5 b5:.5 g#5:1 e5 | a5:.5 bb5 a5 g5 e5 g5 e5 c#5 | a4:1 r r:2'
C1='f4:.5 a4 d5 f5 e5 d5 a4 f4 | b4 d5 f5 e5 d5:1 a4 | bb4:.5 d5 g5 f5 e5 d5 bb4 g4 | e4 g4 bb4 d5 g4:1 r | a4:.5 c#5 e5 g5 f5 e5 c#5 a4 | bb4 a4 g4 e4 c#4:1 e4 | '
Ca=C1+'d4:.5 f4 a4 d5 f5 e5 d5 a4 | c#5 e5 g5 e5 a4:1 r'; Cb=C1+'d4:.5 f4 a4 d5 c#5 e5 g5 e5 | d5:1 a4 d4 r'
CB='g5:2 e5:1 d5 | bb4:.5 d5 g5 bb5 g5:1 r | f5:2 d5:1 b4 | a4:.5 d5 f5 a5 f5:1 r | e5:.5 d5 b4 g#4 e4 g#4 b4 d5 | f5 e5 d5 b4 g#4:1 r | a4:.5 c#5 e5 a5 g5 e5 c#5 a4 | e5 bb4 a4 g4 a4:1 r'
G1='d4:1 f4:.5 a4 b4:1 a4 | f4:.5 d4 a3 d4 f4:2 | g4:1 bb4:.5 d5 e5:1 d5 | bb4:.5 g4 e4 g4 d4:2 | c#4:1 e4:.5 g4 bb4:1 a4 | g4:.5 e4 c#4 e4 a3:2 | '
Ga=G1+'d4:.5 a4 f4 d4 b4 a4 f4 d4 | e4:1 c#4 a3 r'; Gb=G1+'d4:.5 f4 a4 f4 g4 e4 c#4 a3 | d4:2 r'
GB='d5:1 bb4:.5 g4 e4:1 g4 | bb4:.5 d5 e5 d5 bb4:2 | a4:1 f4:.5 d4 b3:1 d4 | f4:.5 a4 b4 a4 f4:2 | g#4:1 b4:.5 d5 e5:1 d5 | b4:.5 g#4 e4 g#4 d5:2 | c#5:.5 bb4 a4 g4 e4 g4 e4 c#4 | a3:1 r r:2'
O1='r:4 | r:2 f4:1 a4 | bb4:4 | r:2 d4:1 g4 | e4:4 | r:2 g4:1 e4 | '; Oa=O1+'f4:2 b4 | c#5:2 e4'; Ob=O1+'f4:2 e4 | d4:2 r'
def pompe(h,v=56,lo=52,hi=69):                                    # the pump: short chords on every beat, two and four stronger
    a=[]
    for t,l,ns in S.voices(h,lo,hi,3):
        for x in range(int(l)): 
            for j,m in enumerate(ns): a.append(f'@{fmt(S.t+t+x+j*.012)} v{v+(9 if x%2 else 0)-j} {nam(m)}:{.30 if x%2 else .42}')
    S.out.append('gtr/p: '+' '.join(a))
def bass(h,v=70,walk=False):
    a=[]
    for i,(t,l,c) in enumerate(h.items):
        r=near(c.bass,38 if (c.bass-2)%12<7 else 28); r=r if r<46 else r-12; f=near(c.fifth,r-5); nx=h.items[(i+1)%len(h.items)][2]; n=near(nx.bass,r-6)
        W=[(0,r),(1,near(c.third,r-3)),(2,f),(3,n+(1 if (n+1)%12 not in (c.root,) else -1))] if walk else [(0,r),(2,f)]
        for x,m in W:
            if x<l: a.append(f'@{fmt(S.t+t+x)} v{v-(6 if x%2 else 0)} {nam(max(28,m))}:{.9 if walk else 1.3}')
    S.out.append('cbp: '+' '.join(a))
def wheels(n,v=52,full=True): beat(S,'kit',{'c5':'xoxoxoxo','f4':'x.x.....' if not full else 'x.x...o.',**({'d4':'..o...o.'} if full else {})},n,step=.5,vel=v)
S.speed(176); S.mark('wheels','The wheels'); h=H('Dm6 Dm6 Dm6 Dm6 Gm6 Gm6 A7 A7'); wheels(32,46,False); bass(h,60); a=len(S.out); pompe(Harm('Dm6 Dm6 Dm6 Dm6 Gm6 Gm6 A7 A7',4),46); S.go(h); START=S.t
def form(tunes,ins,v,walk=False,p=56,b=70,w=52,extra=None):
    for i,(hh,tx) in enumerate(zip((A,A2,B,A2),tunes)):
        h=H(hh); reel(S,ins,tx,v,harm=h,cut=ins=='sv',pulse=2,long=1,gate=.03); pompe(h,p); bass(h,b,walk); wheels(h.len,w)
        if extra: extra(i,h)
        S.go(h)
S.mark('fiddle','The fiddle has the tune'); form((Ta,Tb,TB,Tb),'sv',67)
S.mark('clarinet','The clarinet answers'); form((Ca,Cb,CB,Cb),'cl',62,True)
S.mark('corridor','Somebody walks along the corridor'); form((Ga,Gb,GB,Gb),'gtr/s',74,False,38,64,40)
def second(i,h): reel(S,'cl',(Oa,Ob,'d5:4 | bb4:2 g4 | f4:4 | a4:2 d5 | b4:4 | g#4:2 e4 | g4:4 | e4:2 r',Ob)[i],50,cut=False,pulse=4)
S.mark('full','Full steam'); form((Ta,Tb,TB,Tb),'sv',69,True,62,76,58,second); END=S.t
def warp(t): i=math.floor(t+1e-9); f=t-i; return i+(f*1.26 if f<=.5 else .63+(f-.5)*.74)
def swing(l):
    if not re.match(r'(sv|cl|gtr|kit|cbp|vlap)\b',l): return l
    p=0; o=[]; ins=l.split(' ')[0]
    for w in l.split(' '):
        if w==ins: pass
        elif w[:1]=='@': p=float(w[1:]); w='@'+fmt(warp(p))
        elif re.match(r'[a-g].*:',w): n,_,d=w.partition(':'); w=n+':'+fmt(warp(p+float(d))-warp(p))
        o.append(w)
    return ' '.join(o)
S.out=[swing(l) for l in S.out]; S.write(sys.argv[1],loop=(START,END))
