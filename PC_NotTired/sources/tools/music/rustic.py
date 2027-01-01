"""Accompaniment for folk and country: strummed guitar, picked banjo, rolled harp, drum patterns, fast tunes for a fiddle. Goes with score.py and the bank acoustic."""
from score import *
import math
def strum(S,h,vel=62,pat='B-dU',step=.5,lo=40,ins='gtr',lane='g',fall=.012):
    """one letter a step: B bass note, D chord struck down, U up (lighter), d u softer, - nothing; the bass goes root, fifth, root ..."""
    vs=S.voices(h,52,71,4); a=[]; k=0
    for (t,l,c),(_,_,ns) in zip(h.items,vs):
        k=0; n=int(round(l/step))
        for i in range(n):
            p=pat[int(round((t%S.meter)/step)+i)%len(pat)]; b=S.t+t+i*step
            if p=='-': continue
            nx=next((j for j in range(i+1,n) if pat[int(round((t%S.meter)/step)+j)%len(pat)] not in '-B'),n)
            if p=='B':
                r=near(c.bass if k%2==0 else c.fifth,lo); 
                if k%2 and r>near(c.bass,lo)+5: r-=12 if r-12>=lo-0 else 0
                a.append(f'@{fmt(b)} v{vel+4} {nam(r)}:{fmt(min(2,l-i*step))}'); k+=1
            else:
                q=ns if p in 'Dd' else ns[::-1][:3]; v=vel+{'D':0,'U':-7,'d':-9,'u':-14}[p]
                a+= [f'@{fmt(b+j*fall)} v{v-(j if p in "Uu" else 0)} {nam(m)}:{fmt(max(.2,(nx-i)*step-j*fall))}' for j,m in enumerate(q)]
    S.out.append(f'{ins}/{lane}: '+' '.join(a))
def pick(S,h,pat,step=.25,vel=60,lo=50,ins='bjo',lane='b',drone=None,ring=1.0,acc=(0,3,6)):
    """a roll: numbers count chord notes upwards from lo, * is the drone string"""
    a=[]
    for t,l,c in h.items:
        lad=[m for m in range(lo,lo+48) if m%12 in c.pcs]; lad=[near(c.bass,lo)]+[m for m in lad if m>near(c.bass,lo)]
        for i in range(int(round(l/step))):
            p=pat[i%len(pat)]
            if p=='-': continue
            m=drone if p=='*' else lad[int(p)]; a.append(f'@{fmt(S.t+t+i*step)} v{vel+(7 if i%8 in acc else 0)-(5 if p=="*" else 0)} {nam(m)}:{fmt(min(ring,l-i*step+.1))}')
    S.out.append(f'{ins}/{lane}: '+' '.join(a))
def beat(S,ins,rows,beats,step=.25,vel=70,lane='d',seed=7,at=0):
    """rows: {note: 'x..o'}: X loud, x normal, o soft, . nothing; a little uneven, as hands are"""
    import random; R=random.Random(seed)
    for n,(note,p) in enumerate(rows.items()):
        a=[]
        for i in range(int(round(beats/step))):
            c=p[i%len(p)]
            if c in 'Xxo': a.append(f'@{fmt(S.t+at+i*step)} v{max(20,vel+{"X":14,"x":0,"o":-18}[c]+R.randint(-3,3))} {note}:{fmt(step*1.6)}')
        if a: S.out.append(f'{ins}/{lane}{n}: '+' '.join(a))
def reel(S,ins,text,vel=72,tr=0,at=0,lane='t',pulse=1.0,cut=True,gate=.0,harm=None,swell=0,long=.5,low=0):
    """a fast tune: the first of every group a little stronger, short notes from above before long notes on the beat"""
    b=0; o=[]; n=tune(text,tr); tot=sum(l for _,l,_ in n); last=None
    for i,(p,l,f) in enumerate(n):
        if p:
            m=p[0]+(12 if p[0]<low else 0); on=abs(b/pulse-round(b/pulse))<.01; v=vel+(6 if on else 0)-(4 if l<=.25 and abs((b/.5)-round(b/.5))>.01 else 0)+swell*math.sin(math.pi*b/tot)
            if cut and on and (l>=long or m==last): o.append(f'@{fmt(S.t+at+b)} v{v-8:.0f} {nam(m+(2 if (m-tr)%12 not in (4,11) else 1))}:.055 @{fmt(S.t+at+b+.055)} v{v:.0f} {nam(m)}:{fmt(l-.055-gate+.02)}')
            else: o.append(f'@{fmt(S.t+at+b)} v{v:.0f} {nam(m)}:{fmt(l-gate+.02)}')
            last=m
        b+=l
    S.out.append(f'{ins}/{lane}: '+' '.join(o)); return b
