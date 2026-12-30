"""Listening Sand: a night in the desert. Pan flute, harp and one low string, and nothing that comes back at the same distance: a game about irregular steps must not give a beat."""
import sys,random; from score import *
S=Score('Listening Sand',['hall 3.4 0.42 1.5 0.62','gain 1.5','mix pan=1.0 lyr=2.3 drone=3.2 whi=0.5 bod=0.5','pan pan=0.2 lyr=-0.35 drone=0 whi=-0.1'],'Slow night music without a beat.'); S.bank='folk acoustic'; S.meter=4; S.speed(60); R=random.Random(41)
SC=[50,51,54,55,57,58,60]                                          # d eb f# g a bb c
def deg(i): return SC[i%7]+12*(i//7)
t=0; START=0
S.mark('night','The wind lies down'); A=[]; L=[]; D=[]; W=[]; B=[]
# phrases of the flute: steps of the scale and lengths in seconds, with long rests of uneven length
P=[[(7,2.7),(8,.6),(9,1.9),(8,3.4)],[(11,1.6),(10,.7),(9,.9),(8,2.2),(7,3.8)],[(9,.8),(10,1.5),(11,3.1),(12,.7),(11,3.6)],[(14,2.3),(13,1.1),(12,.6),(11,2.9),(9,3.3)],[(8,1.2),(7,.9),(6,2.4),(7,4.2)],[(11,2.6),(12,.5),(13,1.7),(11,.8),(10,3.7)],[(10,1.3),(9,.6),(8,1.9),(9,.7),(7,4.4)]]
order=[0,1,4,2,3,1,6,5,0,2,4,3,6]
for n,i in enumerate(order):
    t+=R.uniform(2.6,6.1); s=t; v=44+R.randint(0,10)
    w=[f'@{fmt(t)} v{v} <v{v+9}:{fmt(sum(l for _,l in P[i])*.5)} >v{v-6}:{fmt(sum(l for _,l in P[i])*.5)}']
    for j,(d,l) in enumerate(P[i]): l*=R.uniform(.88,1.14); w.append(f'{nam(deg(d))}{"_" if j+1<len(P[i]) else ""}:{fmt(l)}'); t+=l
    A.append(' '.join(w))
END=round(t+3.3,2); t=1.2
while t<END-3:                                                     # the harp: one, two or three notes, then silence
    k=R.choice((1,1,2,2,3)); d=R.choice((0,2,4,7,9))
    for j in range(k): L.append(f'@{fmt(t)} v{R.randint(40,58)-4*j} {nam(deg(d))}:4'); d+=R.choice((-3,-1,1,2,3)); d=max(0,min(16,d)); t+=R.uniform(.28,1.25)
    t+=R.uniform(1.7,5.3)
t=0
while t<END-4: l=R.uniform(9,15); l=min(l,END-t); n=R.choice((38,38,38,45,43)); D.append(f'@{fmt(t)} v30 <v44:{fmt(l*.5)} >v28:{fmt(l*.45)} {nam(n)}:{fmt(l)}'); t+=l
S.out+=['pan: '+' '.join(A),'lyr: '+' '.join(L),'drone: '+' '.join(D)]; S.t=END; S.write(sys.argv[1],loop=(0,END))
