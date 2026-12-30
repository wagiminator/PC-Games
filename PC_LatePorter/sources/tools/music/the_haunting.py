"""The Haunting: the tune of the night porter at a gallop. Short strings, brass, kettledrums."""
import sys; from ensembles import *
S=Score('The Haunting',['hall 1.8 0.30 1.2 0.46','gain 1.3','mix vlns=4.2 vlas=1.8 vcs=1.3 timp=0.95 snr=2.4 glock=2 cym=2.5 cl=2.4'],'Short strings, brass and kettledrums.'); S.meter=4; H=lambda t: Harm(t,4); S.speed(164)
A='Gm Gm/Bb Cm D7 Gm Eb Am7b5 D7'; B='Bb F/A Gm Dm/F Eb Bb/D Cm7 D7'; C='Eb D7 Eb D7 Cm Gm/D Am7b5 D7'
R1='g4:.5 bb4 d4 bb4 g4 bb4 d5 bb4 | g4 bb4 d4 bb4 a4 bb4 d5 bb4 | g4 c5 eb4 c5 g4 c5 eb5 c5 | f#4 a4 d4 a4 c5 a4 f#4 d4 | '
RUN=R1+'g4:.5 bb4 d4 bb4 g4 bb4 d5 bb4 | g4 bb4 eb4 bb4 g4 bb4 eb5 bb4 | a4 c5 eb4 c5 g4 c5 eb5 c5 | d5 c5 a4 f#4 d4 f#4 a4 c5'
TV='g3:1 bb3 d4:1.5 c4:.5 | bb3:1 a3 g3:2 | eb4:1.5 d4:.5 c4:1 g3 | a3:3 d4:1 | g3:1 bb3 d4:1.5 eb4:.5 | g4:1 f4 eb4:2 | c4:1 eb4 d4 c4 | d4:2 f#3'
TB='f5:1.5 eb5:.5 d5:2 | c5:1 a4 f4:2 | g4:1 bb4 d5:1.5 c5:.5 | a4:3 f4:1 | g4:1 bb4 eb5:2 | d5:1.5 c5:.5 bb4:2 | c5:1 eb5 g5 eb5 | d5:3 r:1'
TC='g5:3 eb5:1 | f#5:4 | bb5:3 g5:1 | a5:4 | c6:1.5 bb5:.5 a5:1 g5 | bb5:2 g5 | eb5:1 g5 c5 eb5 | d5:4'
def engine(h,v=60,run=True):
    S.figure('vcs',h,(0,0,2,0,0,2,0,1),.5,f'v{v}','',lo=36,touch='.'); S.figure('cbs',h,(0,'-','-','-',0,'-','-','-'),.5,f'v{v}','',lo=28,touch='.')
    if run: S.line=Quartet.line.__get__(S); S._put=Quartet._put.__get__(S)
def drum(h,v=58): S.out.append('timp/d: '+' '.join(f'@{fmt(S.t+t+x)} v{v+(8 if x==0 else 0)} {nam(near(c.root if x!=3 else c.fifth,38))}:.8' for t,l,c in h.items for x in (0,1.5,3) if x<l))
S.mark('run','He runs'); h=H(A); engine(h,58); S.melody('vlns',RUN,'v56','v64',touch='.'); drum(h,46); S.go(h)
S.mark('tune','The tune in the horns'); h=H(A); engine(h,62); S.melody('vlns',RUN,'v52',touch='.'); S.melody('hrn',TV,'v64','v74'); drum(h,54); S.go(h)
S.mark('answer','The trumpets answer'); h=H(B); engine(h,62); S.melody('tpt',TB,'v56','v66'); S.comp(h,(.5,1.5,2.5,3.5),('vlas','vlns'),'v54',55,74,.3); drum(h,54); S.hits('snr','c4',[1,3,5,7,9,11,13,15,17,19,21,23,25,27,29,30,30.5,31,31.5],'v46',.3); S.go(h)
S.mark('chase','Up the stairs'); h=H(C); engine(h,66); S.melody('vln',TC,'v66','v78'); S.held(['tbn','hrn','hrn'],S.voices(h,48,67,3),'v58','v68'); S.figure('vlns',h,(3,4,5,4,3,4,5,6),.5,'v54','',lo=50,touch='.'); drum(h,62); S.hits('cym','c4',[0,16],'v48',2); S.go(h)
S.mark('both','Both tunes'); h=H(A); engine(h,68); S.melody('vlns',RUN,'v58',touch='.'); S.melody('tpt,hrn',TV,'v66','v78',oct=0); S.melody('vln','r:2 g4:1 a4 | bb4:2 d5 | c5:1 eb5 g5:1.5 eb5:.5 | f#5:2 d5:1 c5 | bb4:2 d5:1 g5 | eb5:2 g5:1 bb5 | a5:1 g5 eb5 c5 | a4:1 c5 d5:2','v66','v76'); drum(h,64); S.hits('cym','c4',[0],'v52',2); S.go(h)
S.mark('hush','He listens at the door'); h=H('Gm Gm Eb D7'); S.figure('vcs',h,(0,'-','-',0,'-','-',0,'-'),.5,'v44','',lo=36,touch='.'); S.melody('cl','r:2 d5:.5 c5 bb4 a4 | g4:2 r | r:2 bb4:.5 a4 g4 f#4 | d4:1 r:3','v48'); S.hits('glock','g5',[0,8],'v40',1); S.go(h)
S.mark('up','And on'); h=H('Gm Gm/Bb Cm D7'); engine(h,60); S.melody('vlns',R1.rstrip('| '),'v50','<v68',touch='.'); S.out.append(f'timp/r: @{fmt(S.t+12)} v40 <v70:4 d3*16:4'); S.go(h)
S.write(sys.argv[1]); print('\n'.join(S.warn[:12]))
