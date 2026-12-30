"""The Last Curtain: a waltz for an empty theatre. Violin and piano, clarinet and celesta, a bassoon below the stage."""
import sys; from ensembles import *
S=Trio('The Last Curtain'); S.head=['hall 2.4 0.34 1.3 0.50','gain 1.45','mix sv=2.6 cl=1.4 bsn=1.25 cel=1.9 harp=0.65 vlap=1.3 cbp=1.4 glock=0.6','pan sv=-0.25 cl=0.3 bsn=0.45 cel=-0.4 harp=-0.6 vlap=0.2 cbp=0.1']; S.note='Waltz for violin, piano, clarinet, bassoon, harp and celesta.'; S.bank='folk chamber orchestra'; S.meter=3; P=S.p; S._put=Quartet._put.__get__(S); S.line=Quartet.line.__get__(S)
H=lambda t: Harm(t,3); A='Cm Cm G7/D G7 G7/B G7 Cm Cm Fm Fm Cm/G Cm D7 D7 G7 G7'; A2='Cm Cm G7/D G7 G7/B G7 Cm Cm Fm Dm7b5 Cm/G Ab Fm G7 Cm Cm'; B='Eb Eb/G Ab Ab Bb7 Bb7 Eb Eb Cm Cm Fm Fm D7 D7 G7 G7'; C='Cm Cm G7 G7 Cm Cm D7 G7 Cm Cm Db Db G7 G7 Cm G7'
T0='g5:2 eb5:1 | d5:1 c5 g4 | f5:2 d5:1 | b4:3 | ab5:2 f5:1 | d5:1 b4 g4 | eb5:3 | c5:2 r:1 | '
TA=T0+'f5:1 ab5 c6 | bb5:1 ab5 f5 | eb5:1 g5 c6 | g5:3 | f#5:1 a5 c6 | a5:1 f#5 d5 | g5:3 | r:1 g4 b4'
TA2=T0+'f5:1 ab5 c6 | ab5:1 f5 d5 | eb5:1 g5 c6 | c6:1 bb5 ab5 | g5:1 f5 ab5 | g5:1 d5 b4 | c5:3 | c5:1 r:2'
TB='bb4:2 eb5:1 | g5:2 f5:1 | eb5:1 c5 eb5 | c6:3 | bb5:2 ab5:1 | f5:1 d5 bb4 | g5:3 | eb5:3 | eb5:2 d5:1 | c5:1 eb5 g5 | ab5:2 g5:1 | f5:3 | f#5:2 a5:1 | c6:1 a5 f#5 | g5:3 | g4:1 ab4 b4'
TC='c3:1 r eb3 | g3:1 f#3 g3 | b2:1 r d3 | f3:1 e3 f3 | eb3:1 r g3 | c4:1 b3 c4 | a3:1 f#3 d3 | g3:2 r:1 | c3:1 r eb3 | g3:1 f#3 g3 | ab3:1 r f3 | db3:3 | d3:1 r f3 | b3:1 g3 d3 | c3:2 eb3:1 | g2:3'
def oom(h,v=50,after=True,harp=False,shape=None):                 # one low, two and three high
    P.block(h,(1,2),v-6,54,70,3,shape,len_=.7) if after else None; S.plucks(h,[(0,'r')],('cbp',),f'v{v+14}',(33,))
    if harp: S.figure('harp',h,(0,2,3,4,3,2),.5,f'v{v-4}','',lo=43)
def sing(ins,t,v,arc,h,**k): S.melody(ins,t,f'v{v}',f'v{v+arc}',harm=h,**k)
def ease(n,bpm=150): S.tempo+=[f'@{fmt(S.t)} {bpm}',f'@{fmt(S.t+n-6)}~{bpm}',f'@{fmt(S.t+n-1)}~{bpm*.84:.0f}']
S.speed(150); S.mark('house','The house lights go down'); h=H('Cm Cm G7 G7'); oom(h,40); S.go(h); START=S.t
for rep in range(2):
    big=rep; S.mark('waltz' if not rep else 'gala','The violin' if not rep else 'Once more, with everybody')
    for t,hh in ((TA,A),(TA2,A2)):
        h=H(hh); ease(48); sing('sv',t,56+4*big,9,h); oom(h,48+8*big,harp=big)
        if big: S.below('cl',t,h,'v46',oct=-1); S.plucks(h,[(0,'r')],('vcp',),'v60',(45,))
        S.go(h)
    S.mark('dream' if not rep else 'dream2','The prompter dreams'); h=H(B); ease(48); sing('cl' if not rep else 'sv',TB,54+4*big,8,h,oct=0); oom(h,44+4*big)
    S.figure('cel',h,(3,4,5,4,5,4),.5,'v40','',lo=55); S.go(h)
    S.mark('below' if not rep else 'below2','Below the stage'); h=H(C); ease(48); sing('bsn',TC,66,6,None); S.line('vlap',' | '.join('r:1 '+' '.join(['g3+c4' if c.name=='Cm' else 'f3+b3' if c.name=='G7' else 'f#3+c4' if c.name=='D7' else 'f3+ab3']*2) for t,l,c in h.items),56); S.plucks(h,[(0,'r')],('cbp',),'v58',(33,))
    S.line('cel','r:3 | r:3 | r:3 | r:1 b5 d6 | r:3 | r:3 | r:3 | r:1 g5 b5 | r:3 | r:3 | r:3 | r:1 ab5 db6 | r:3 | r:3 | r:3 | r:1 b5 f6',48); S.go(h)
END=S.t; S.write(sys.argv[1],loop=(START,END)); print('\n'.join(S.warn[:12]))
