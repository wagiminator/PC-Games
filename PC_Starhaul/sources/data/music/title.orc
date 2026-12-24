; An original piece for this library. Notes: name octave (c4 = middle C), :length in beats, + chord, . short, _ joined, ! accent,
; <ff:8 louder over 8 beats, ( )x4 repeat, | only for the eye.
title The Long Road
bank orchestra
tempo 104 @80 108 @112 108 @120~96
hall 2.8 0.36 1.4 0.60
loop 16 120
gain 0.80

; bars 1-4: out of the silence
cb: pp d2:16
vc: @0 pp <mp:14 d3+a3:16
choir: @0 pp <mp:12 d4+a4:16
timp: @0 pp ( d2*8:2 r:2 )x2 p ( d2*12:3 r:1 )x2
harp: @0 mp d2:.5 a2 d3 f3 a3 d4 f4 a4 r:4 d2:.5 a2 d3 e3 a3 d4 e4 a4 r:4
ob: @4 mp a4_:1.5 g4_:.5 f4:2 r:4 a4_:1.5 c5_:.5 d5:2
; bars 5-12: the theme in the horns over a restless pulse
vcs: @16 mp d3.!:.5 d3.:.25 d3. a3.:.5 d3. f3.!:.5 d3.:.25 d3. a3.:.5 f3. | bb2.!:.5 bb2.:.25 bb2. f3.:.5 bb2. d3.!:.5 bb2.:.25 bb2. f3.:.5 d3. | f3.!:.5 f3.:.25 f3. c4.:.5 f3. a3.!:.5 f3.:.25 f3. c4.:.5 a3. | c3.!:.5 c3.:.25 c3. g3.:.5 c3. e3.!:.5 c3.:.25 c3. g3.:.5 e3. | d3.!:.5 d3.:.25 d3. a3.:.5 d3. f3.!:.5 d3.:.25 d3. a3.:.5 f3. | bb2.!:.5 bb2.:.25 bb2. f3.:.5 bb2. d3.!:.5 bb2.:.25 bb2. f3.:.5 d3. | g2.!:.5 g2.:.25 g2. d3.:.5 g2. bb2.!:.5 g2.:.25 g2. d3.:.5 bb2. | a2.!:.5 a2.:.25 a2. e3.:.5 a2. c#3.!:.5 a2.:.25 a2. e3.:.5 c#3. |
vlas: @32 mp d3.!:.5 d3.:.25 d3. a3.:.5 d3. f3.!:.5 d3.:.25 d3. a3.:.5 f3. | bb2.!:.5 bb2.:.25 bb2. f3.:.5 bb2. d3.!:.5 bb2.:.25 bb2. f3.:.5 d3. | g2.!:.5 g2.:.25 g2. d3.:.5 g2. bb2.!:.5 g2.:.25 g2. d3.:.5 bb2. | a2.!:.5 a2.:.25 a2. e3.:.5 a2. c#3.!:.5 a2.:.25 a2. e3.:.5 c#3. |
cbs: @16 mp d2.!:1.5 d2.:.5 d2.!:2 | bb1.!:1.5 bb1.:.5 bb1.!:2 | f2.!:1.5 f2.:.5 f2.!:2 | c2.!:1.5 c2.:.5 c2.!:2 | d2.!:1.5 d2.:.5 d2.!:2 | bb1.!:1.5 bb1.:.5 bb1.!:2 | g1.!:1.5 g1.:.5 g1.!:2 | a1.!:1.5 a1.:.5 a1.!:2
hrn: @16 mf d4_:1.5 e4_:.5 f4_:1 a4_ | g4_:1.5 f4_:.5 d4:2 | c4_:1 f4_ g4_:.5 a4:1.5 | g4:3 e4:1 | d4_:1.5 e4_:.5 f4_:1 a4_ | d5_:1.5 c5_:.5 bb4:2 | bb4_:1 a4_ g4_ f4_ | e4_:2 a4:2
cl: @32 mp a4:4 | bb4 | bb4 | a4:2 e4:2
choir: @32 p <mf:14 f4+a4+d5:4 | f4+bb4+d5:4 | g4+bb4+d5:4 | e4+a4+c#5:4
timp: @16 mp ( d2!:1 r:3 | r:4 | r:4 | r:2 d2*4:1 a1*4:1 )x2
snr: @44 pp <f:4 c4*32:4
; bars 13-20: everybody
fl+12: @48 f d4_:1.5 e4_:.5 f4_:1 a4_ | g4_:1.5 f4_:.5 d4:2 | c4_:1 f4_ g4_:.5 a4:1.5 | g4:3 e4:1 | d4_:1.5 e4_:.5 f4_:1 a4_ | d5_:1.5 c5_:.5 bb4:2 | bb4_:1 a4_ g4_ f4_ | e4_:2 a4:2
vln+12: @48 f d4_:1.5 e4_:.5 f4_:1 a4_ | g4_:1.5 f4_:.5 d4:2 | c4_:1 f4_ g4_:.5 a4:1.5 | g4:3 e4:1 | d4_:1.5 e4_:.5 f4_:1 a4_ | d5_:1.5 c5_:.5 bb4:2 | bb4_:1 a4_ g4_ f4_ | e4_:2 a4:2
hrn: @48 f a3:2 d4 | d4 f4 | c4 a3 | c4 g3 | a3 d4 | f4 d4 | d4 bb3 | c#4 e4
tpt: @64 mf d4_:1.5 e4_:.5 f4_:1 a4_ | d5_:1.5 c5_:.5 bb4:2 | bb4_:1 a4_ g4_ f4_ | e4_:2 a4:2
tbn: @48 f d3+a3:4 | bb2+f3:4 | f3+c4:4 | c3+g3:4 | d3+a3:4 | bb2+f3:4 | g2+d3:4 | a2+e3:4
tuba: @48 f d2:4 | bb1:4 | f2:4 | c2:4 | d2:4 | bb1:4 | g1:4 | a1:4
cb: @48 f d2:4 | bb1:4 | f2:4 | c2:4 | d2:4 | bb1:4 | g1:4 | a1:4
vcs: @48 f d3.!:.5 d3.:.25 d3. a3.:.5 d3. f3.!:.5 d3.:.25 d3. a3.:.5 f3. | bb2.!:.5 bb2.:.25 bb2. f3.:.5 bb2. d3.!:.5 bb2.:.25 bb2. f3.:.5 d3. | f3.!:.5 f3.:.25 f3. c4.:.5 f3. a3.!:.5 f3.:.25 f3. c4.:.5 a3. | c3.!:.5 c3.:.25 c3. g3.:.5 c3. e3.!:.5 c3.:.25 c3. g3.:.5 e3. | d3.!:.5 d3.:.25 d3. a3.:.5 d3. f3.!:.5 d3.:.25 d3. a3.:.5 f3. | bb2.!:.5 bb2.:.25 bb2. f3.:.5 bb2. d3.!:.5 bb2.:.25 bb2. f3.:.5 d3. | g2.!:.5 g2.:.25 g2. d3.:.5 g2. bb2.!:.5 g2.:.25 g2. d3.:.5 bb2. | a2.!:.5 a2.:.25 a2. e3.:.5 a2. c#3.!:.5 a2.:.25 a2. e3.:.5 c#3.
vlas: @48 f d4.!:.25 f4. a4. f4. d4. f4. a4. f4. d4.! f4. a4. f4. d4. a4. f4. a4. | bb3.!:.25 d4. f4. d4. bb3. d4. f4. d4. bb3.! d4. f4. d4. bb3. f4. d4. f4. | f4.!:.25 a4. c5. a4. f4. a4. c5. a4. f4.! a4. c5. a4. f4. c5. a4. c5. | c4.!:.25 e4. g4. e4. c4. e4. g4. e4. c4.! e4. g4. e4. c4. g4. e4. g4. | d4.!:.25 f4. a4. f4. d4. f4. a4. f4. d4.! f4. a4. f4. d4. a4. f4. a4. | bb3.!:.25 d4. f4. d4. bb3. d4. f4. d4. bb3.! d4. f4. d4. bb3. f4. d4. f4. | g3.!:.25 bb3. d4. bb3. g3. bb3. d4. bb3. g3.! bb3. d4. bb3. g3. d4. bb3. d4. | a3.!:.25 c#4. e4. c#4. a3. c#4. e4. c#4. a3.! c#4. e4. c#4. a3. e4. c#4. e4.
choir: @48 mf f4+a4+d5:4 | f4+bb4+d5:4 | f4+a4+c5:4 | e4+g4+c5:4 | f4+a4+d5:4 | f4+bb4+d5:4 | g4+bb4+d5:4 | e4+a4+c#5:4
timp: @48 f ( d2!:1 r:1 d2:.5 d2 r:1 | bb1!:1 r:3 | r:4 | c2!:1 r:1 c2*8:2 )x2
bd: @48 f ( c4:4 )x7 r:4
gong: @48 f c4:8
snr: @48 mf ( c4!:1 c4*2:.5 c4:.5 c4!:1 c4*4:1 )x7 <ff:4 c4*32:4
; bars 21-28: over the ridge
tpt: @80 ff d5!:2 f5_:1 d5_ | c5:3 a4:1 | g5!:2 e5_:1 c5_ | f5_:1.5 e5_:.5 d5:2 | d5_:1 f5_ bb5!:2 | a5_:2 g5_:.5 f5_ c5:1 | d5_:1 g5_ f5_ e5_ | e5_:2 c#5:2
vln: @80 ff d5!:2 f5_:1 d5_ | c5:3 a4:1 | g5!:2 e5_:1 c5_ | f5_:1.5 e5_:.5 d5:2 | d5_:1 f5_ bb5!:2 | a5_:2 g5_:.5 f5_ c5:1 | d5_:1 g5_ f5_ e5_ | e5_:2 c#5:2
vln+12: @80 f d5!:2 f5_:1 d5_ | c5:3 a4:1 | g5!:2 e5_:1 c5_ | f5_:1.5 e5_:.5 d5:2 | d5_:1 f5_ bb5!:2 | a5_:2 g5_:.5 f5_ c5:1 | d5_:1 g5_ f5_ e5_ | e5_:2 c#5:2
hrn: @80 ff bb3+d4:4 | a3+c4 | c4+e4 | d4+f4 | d4+f4 | c4+f4 | bb3+d4 | a3+c#4
tbn: @80 ff bb2+f3:4 | f3+c4:4 | c3+g3:4 | d3+a3:4 | bb2+f3:4 | f3+c4:4 | g2+d3:4 | a2+e3:4
tuba: @80 ff bb1:4 | f2:4 | c2:4 | d2:4 | bb1:4 | f2:4 | g1:4 | a1:4
cb: @80 ff bb1:4 | f2:4 | c2:4 | d2:4 | bb1:4 | f2:4 | g1:4 | a1:4
vcs: @80 ff bb2.!:.5 bb2.:.25 bb2. f3.:.5 bb2. d3.!:.5 bb2.:.25 bb2. f3.:.5 d3. | f3.!:.5 f3.:.25 f3. c4.:.5 f3. a3.!:.5 f3.:.25 f3. c4.:.5 a3. | c3.!:.5 c3.:.25 c3. g3.:.5 c3. e3.!:.5 c3.:.25 c3. g3.:.5 e3. | d3.!:.5 d3.:.25 d3. a3.:.5 d3. f3.!:.5 d3.:.25 d3. a3.:.5 f3. | bb2.!:.5 bb2.:.25 bb2. f3.:.5 bb2. d3.!:.5 bb2.:.25 bb2. f3.:.5 d3. | f3.!:.5 f3.:.25 f3. c4.:.5 f3. a3.!:.5 f3.:.25 f3. c4.:.5 a3. | g2.!:.5 g2.:.25 g2. d3.:.5 g2. bb2.!:.5 g2.:.25 g2. d3.:.5 bb2. | a2.!:.5 a2.:.25 a2. e3.:.5 a2. c#3.!:.5 a2.:.25 a2. e3.:.5 c#3.
vlas: @80 ff bb3.!:.25 d4. f4. d4. bb3. d4. f4. d4. bb3.! d4. f4. d4. bb3. f4. d4. f4. | f4.!:.25 a4. c5. a4. f4. a4. c5. a4. f4.! a4. c5. a4. f4. c5. a4. c5. | c4.!:.25 e4. g4. e4. c4. e4. g4. e4. c4.! e4. g4. e4. c4. g4. e4. g4. | d4.!:.25 f4. a4. f4. d4. f4. a4. f4. d4.! f4. a4. f4. d4. a4. f4. a4. | bb3.!:.25 d4. f4. d4. bb3. d4. f4. d4. bb3.! d4. f4. d4. bb3. f4. d4. f4. | f4.!:.25 a4. c5. a4. f4. a4. c5. a4. f4.! a4. c5. a4. f4. c5. a4. c5. | g3.!:.25 bb3. d4. bb3. g3. bb3. d4. bb3. g3.! bb3. d4. bb3. g3. d4. bb3. d4. | a3.!:.25 c#4. e4. c#4. a3. c#4. e4. c#4. a3.! c#4. e4. c#4. a3. e4. c#4. e4.
vla: @80 f f4+bb4+d5:4 | f4+a4+c5:4 | e4+g4+c5:4 | f4+a4+d5:4 | f4+bb4+d5:4 | f4+a4+c5:4 | g4+bb4+d5:4 | e4+a4+c#5:4
choir: @80 f f4+bb4+d5:4 | f4+a4+c5:4 | e4+g4+c5:4 | f4+a4+d5:4 | f4+bb4+d5:4 | f4+a4+c5:4 | g4+bb4+d5:4 | e4+a4+c#5:4
timp: @80 ff bb1!:1 r:3 | f2!:1 r:3 | c2!:1 r:1 c2*8:2 | d2!:1 r:3 | bb1!:1 r:3 | f2!:1 r:3 | g2!:1 r:1 g2:1 g2 | a1*16:4
bd: @80 ff ( c4:4 )x8
gong: @80 ff c4:8 r:8 c4:8
snr: @80 f ( c4!:.75 c4:.25 c4!:.5 c4*2:.5 c4!:1 c4*4:1 )x7 <fff:4 c4*32:4
glock: @80 f d6:2 f6:1 d6 | c6:4 | g6:2 e6:1 c6 | f6:2 d6 | r:16
; bars 29-30: arrival, and back into the dark
vln,vln-12: @112 ff >pp:8 d5+f5+a5:8
hrn: @112 ff >p:7 d4+a4:8
tpt: @112 ff >p:3 a4+d5:3
tbn: @112 ff >pp:6 d3+a3:6
tuba,cb: @112 ff >pp:8 d2:8
vc: @112 ff >p:8 d3+a3:8
choir: @112 ff >p:8 d4+f4+a4:8
timp: @112 ff d2!:1 r:1 >pp:6 d2*24:6
bd: @112 fff c4:4
gong: @112 fff c4:8
harp: @114 mf d2:.25 a2 d3 f3 a3 d4 f4 a4 d5 f5 a5:1
