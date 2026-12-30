"""Two Moons: a second quiet piece for the desert. Hook harp, a low fiddle and a whistle far away; like Listening Sand it never comes back at the same distance."""
import sys,random; from score import *
S=Score('Two Moons',['hall 3.6 0.44 1.6 0.60','gain 1.45','mix lyr=2.1 drone=2.4 fid=1.5 whi=1.1 pan=1.0','pan lyr=0.3 drone=0 fid=-0.35 whi=0.2 pan=-0.15'],'Slow night music without a beat.'); S.bank='folk acoustic'; S.meter=4; S.speed(60); R=random.Random(77)
SC=[45,47,48,51,52,53,56]                                          # a b c d# e f g#: harmonic minor with a raised fourth
deg=lambda i: SC[i%7]+12*(i//7)
S.mark('moons','Two moons'); F=[]; L=[]; D=[]; W=[]; t=0
P=[[(4,3.1),(3,.7),(4,1.4),(7,4.1)],[(9,1.8),(8,.6),(7,2.7),(6,.8),(4,3.9)],[(7,1.1),(8,1.9),(9,.7),(11,3.4),(9,2.2)],[(11,2.4),(10,.8),(9,.6),(8,1.7),(7,4.3)],[(4,.9),(6,1.3),(7,2.9),(9,.6),(8,3.7)],[(2,2.2),(3,.6),(4,3.3),(2,1.2),(0,4.4)]]
for n,i in enumerate([0,1,4,2,5,3,0,2,1,5,4,3]):
    t+=R.uniform(3.1,7.0); hi=n%3==2; v=(38 if hi else 46)+R.randint(0,8); w=[f'@{fmt(t)} v{v} <v{v+10}:{fmt(sum(l for _,l in P[i])*.45)} >v{v-6}:{fmt(sum(l for _,l in P[i])*.55)}']
    for j,(d,l) in enumerate(P[i]): l*=R.uniform(.85,1.18); w.append(f'{nam(deg(d)+(24 if hi else 12))}{"_" if j+1<len(P[i]) else ""}:{fmt(l)}'); t+=l
    (W if hi else F).append(' '.join(w))
END=round(t+3.7,2); t=.9
while t<END-3:                                                     # the harp climbs in uneven handfuls
    d=R.choice((0,2,4,7)); up=R.choice((1,1,-1)); d+=0 if up>0 else 7
    for j in range(R.choice((1,2,3,3,4))): L.append(f'@{fmt(t)} v{R.randint(38,56)-3*j} {nam(deg(max(0,min(17,d)))+12)}:4'); d+=up*R.choice((1,2,2,3)); t+=R.uniform(.22,1.05)
    t+=R.uniform(1.9,5.8)
t=0
while t<END-4: l=min(R.uniform(8,14),END-t); D.append(f'@{fmt(t)} v28 <v42:{fmt(l*.5)} >v26:{fmt(l*.45)} {nam(R.choice((45,45,40,45,41)))}:{fmt(l)}'); t+=l
S.out+=['fid: '+' '.join(F),'whi: '+' '.join(W),'lyr: '+' '.join(L),'drone: '+' '.join(D)]; S.t=END; S.write(sys.argv[1],loop=(0,END))
