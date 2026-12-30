"""The Night Porter: string quartet, almost everything plucked. Tiptoe bass, a bowed viola tune, an answer from the violin, one bar of silence, and a slow middle on the bow."""
import sys; from ensembles import *
S=Quartet('The Night Porter'); H=lambda t: Harm(t,4); S.speed(116)
A='Gm Gm/Bb Cm D7 Gm Eb Am7b5 D7'; B='Bb F/A Gm Dm/F Eb Bb/D Cm7 D7'
F1='g4:.5 bb4 d4 bb4 g4 bb4 d5 bb4 | g4 bb4 d4 bb4 a4 bb4 d5 bb4 | g4 c5 eb4 c5 g4 c5 eb5 c5 | f#4 a4 d4 a4 c5 a4 f#4 d4'; F2='g4:.5 bb4 d4 bb4 g4 bb4 d5 bb4 | g4 bb4 eb4 bb4 g4 bb4 eb5 bb4 | a4 c5 eb4 c5 g4 c5 eb5 c5 | d5 c5 a4 f#4 d4 r r r'
TV='g3:1 bb3 d4:1.5 c4:.5 | bb3:1 a3 g3:2 | eb4:1.5 d4:.5 c4:1 g3 | a3:3 d4:1 | g3:1 bb3 d4:1.5 eb4:.5 | g4:1 f4 eb4:2 | c4:1 eb4 d4 c4 | d4:2 f#3'
S.mark('steps','Steps in the hall: one violin'); S.line('svp/a',F1,56,line(-8,6,16)); S.go(16)
S.mark('round','The others join'); h=H(A); S.line('svp/a',F1+' | '+F2,60); S.walk(h,68); S.chop(h,46,52,64,n=1,who=('vlap',),beats=(.5,1.5,2.5)); S.go(h)
S.mark('tune','The viola takes the bow'); h=H(A); S.bow('vla',TV,68,8,harm=h); S.walk(h,72); S.chop(h,50,58,72,who=('svp/b','svp/a')); S.go(h)
S.mark('answer','The violin answers'); h=H(B); S.bow('sv','f5:1.5 eb5:.5 d5:2 | c5:1 a4 f4:2 | g4:1 bb4 d5:1.5 c5:.5 | a4:3 f4:1 | g4:1 bb4 eb5:2 | d5:1.5 c5:.5 bb4:2 | c5:1 eb5 g5 eb5 | d5:2 r:1 d5',56,8,harm=h); S.walk(h,74); S.chop(h,54,55,69)
S.bow('vla','r:4 | r:2 a3:1 c4 | bb3:4 | r:2 d4:1 a3 | g3:4 | r:2 f3:1 bb3 | c4:2 eb4 | d4:2 r',58,6,harm=h); S.go(h)
S.mark('hush','On tiptoe, then nothing'); S.line('svp/a','d5:.5 eb5 d5 c5 bb4 a4 g4 f#4 | g4:1 r d4 r',58,line(4,-12,8)); S.line('vlap','r:2 d4:.5 c4 bb3 a3 | bb3:1 r a3 r',54,line(4,-10,8)); S.line('vcp','g2:1 r r r | g2 r d2 r',66,line(2,-10,8)); S.go(8+4)
S.mark('tutti','Everyone at once'); h=H(A); V=lambda a,b:a
S.line('svp/a','d5:.5 d5 r bb4 g4 r g4 a4 | bb4 bb4 r g4 d4 r d4 g4 | c5 c5 r g4 eb4 r eb4 g4 | a4 c5 f#4 a4 d5:1 r | d5:.5 d5 r bb4 g4 r g4 bb4 | eb5 eb5 r bb4 g4 r g4 bb4 | c5 eb5 a4 c5 g4 a4 eb4 g4 | f#4 a4 c5 d5 eb5 d5 c5 a4',70)
S.line('vlap','r:1 g3:.5 bb3 r:1 d4:.5 bb3 | r:1 g3:.5 bb3 r:1 bb3:.5 d4 | r:1 g3:.5 c4 r:1 c4:.5 eb4 | f#3:.5 a3 d3 f#3 a3:1 r | r:1 g3:.5 bb3 r:1 d4:.5 bb3 | r:1 g3:.5 bb3 r:1 bb3:.5 eb4 | r:1 c4:.5 a3 r:1 eb4:.5 c4 | a3:.5 c4 a3 f#3 c4 a3 f#3 d3',66)
S.walk(h,82); S.chop(h,58,58,70,n=1,who=('svp/b',),beats=(1.5,3.5)); S.go(h)
S.mark('window','A window with a light: bows'); S.slow(1,108); h=H('Eb Bb/D Cm Gm/Bb Ab Eb/G Am7b5 D7'); S.tempo+=[f'@{fmt(S.t)} 100',f'@{fmt(S.t+27)}~98',f'@{fmt(S.t+31.5)}~78',f'@{fmt(S.t+32)} 116']; S.bpm=116
S.bow('sv','g4:3 bb4:1 | d5:2 f5:1 d5 | eb5:3 d5:1 | bb4:4 | c5:2 eb5:1 c5 | bb4:3 g4:1 | c5:1 eb5 d5 c5 | d5:4',50,8,harm=h); S.bow('vla','eb4:2 g3 | f4:2 bb3 | g3:2 c4 | d4:2 g3 | ab3:2 c4 | bb3:4 | a3:2 eb4 | c4:2 a3',56,6,harm=h)
S.walk(h,60,beats=(0,2),lead=False); S.line('svp/b','r:3.5 bb4:.5 | r:3.5 f5:.5 | r:3.5 g4:.5 | r:3 g4:.5 bb4 | r:3.5 eb5:.5 | r:3.5 g4:.5 | r:3.5 a4:.5 | r:4',44); S.go(h)
S.mark('both','Both tunes'); h=H(A); S.bow('vla',TV,72,8,harm=h); S.bow('sv','r:2 g4:1 a4 | bb4:2 d5 | c5:1 eb5 g5:1.5 eb5:.5 | f#5:2 d5:1 c5 | bb4:2 d5:1 g5 | eb5:2 g5:1 bb5 | a5:1 g5 eb5 c5 | a4:1 c5 d5:2',56,9,harm=h); S.walk(h,80); S.chop(h,58,58,72,who=('svp/b','svp/a')); S.go(h)
S.mark('home','Down the stairs'); h=H('Gm Gm/Bb Cm D7'); S.line('svp/a',F1,62,line(0,-14,16)); S.walk(h,70,beats=(0,2)); S.chop(h,46,52,64,n=1,who=('vlap',),beats=(1.5,3.5)); S.go(h)
S.line('svp/a','g4:.5 bb4 d4 bb4 g4:1 r | g4:1 r r:2 | r:4',44); S.line('vlap','r:2 r:1 d4:1 | r:4 | r:4',42); S.line('vcp','g2:1 r r:1 r | r:1 d2:1 r r | r:4',54); S.t+=8
for w,n,v in (('svp/a','g4+bb4',62),('svp/b','d4',56),('vlap','bb3',58),('vcp','g2',74)): S.line(w,n+':2',v)
S.go(4); S.write(sys.argv[1],once=True)
