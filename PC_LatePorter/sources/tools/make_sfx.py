#!/usr/bin/env python3
"""Calculates all sounds of the game: python3 tools/make_sfx.py (needs numpy, scipy, ffmpeg)."""
import subprocess, os
import numpy as np
from scipy.signal import butter, sosfilt, fftconvolve
R=48000; out=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','data','sfx'); os.makedirs(out,exist_ok=True); rng=np.random.default_rng(7)
t=lambda s: np.arange(int(s*R))/R
def bp(x,lo,hi,o=2): return sosfilt(butter(o,[lo,hi],'band',fs=R,output='sos'),x)
def lp(x,f,o=2): return sosfilt(butter(o,f,'low',fs=R,output='sos'),x)
noise=lambda s: rng.standard_normal(int(s*R))
def env(n,a,d): x=np.arange(n)/R; return np.minimum(1,x/max(a,1e-4))*np.exp(-np.maximum(0,x-a)/d)
def tone(f,s,h=((1,1),)): return sum(a*np.sin(2*np.pi*f*k*t(s)) for k,a in h)
def glide(pts,s): ts,fs=zip(*pts); return np.sin(2*np.pi*np.cumsum(np.interp(t(s),ts,fs))/R)
# a hall with marble floor
room=[bp(rng.standard_normal(int(1.1*R)),180,4800)*np.exp(-np.arange(int(1.1*R))/R/.22) for _ in range(2)]; room=[r/np.sqrt((r**2).sum()) for r in room]
def hall(x,w=.2): y=np.array([fftconvolve(x,r) for r in room])*w; y[:,:len(x)]+=x; return y
def put(dst,x,at): i=int(at*R); n=min(len(x),len(dst)-i); dst[i:i+n]+=x[:n]
def save(name,y,peak=.8,fade=.03):
    y=np.atleast_2d(y).astype(float); y=np.vstack([y,y]) if len(y)==1 else y; a=np.abs(y).max(0); k=np.nonzero(a>a.max()*.002)[0]; y=y[:,:k[-1]+1]; n=min(int(fade*R),y.shape[1]); y[:,-n:]*=np.linspace(1,0,n); y*=peak/np.abs(y).max()
    subprocess.run(['ffmpeg','-v','error','-y','-f','s16le','-ar',str(R),'-ac','2','-i','-','-c:a','libvorbis','-q:a','3',f'{out}/{name}.ogg'],input=(np.clip(y.T,-1,1)*32767).astype('<i2').tobytes(),check=True); print(name,round(y.shape[1]/R,2),end='  ')
def bell(f,s,d,bright=1): return sum(a*np.sin(2*np.pi*f*r*t(s))*np.exp(-t(s)/(d*q)) for r,a,q in((1,1,1),(2.0,.45,.7),(2.76,.4*bright,.45),(5.4,.22*bright,.2),(8.9,.1*bright,.1)))*np.minimum(1,t(s)/.0008)
thud=lambda f,d,s=.3: tone(f,s)*env(int(s*R),.001,d)
click=lambda lo,hi,d,s=.06: bp(noise(s),lo,hi)*env(int(s*R),.0005,d)
def mix(s,*q): x=np.zeros(int(s*R)); [put(x,a,at) for a,at in q]; return x
soft=((1,1),(2,.3),(3,.12))
# the machine: coils, rubber, wood
save('flip',hall(mix(.2,(click(700,4200,.006)*2.2,0),(thud(92,.028)*1.6,0),(click(300,1400,.012)*1.2,.012)),.1),.6)
save('wall',hall(mix(.14,(click(500,2600,.007)*2,0),(thud(230,.014)*.7,0)),.08),.6)
save('sling',hall(mix(.25,(click(900,5200,.008)*2.4,0),(thud(150,.035)*1.5,0),(tone(410,.18)*env(int(.18*R),.001,.03)*.4,.004)),.12),.6)
for i,f in enumerate((1318.5,1174.7,1568)): save(f'bell{i}',hall(mix(1.3,(bell(f,1.2,.32),0),(click(1500,7000,.004)*1.2,0),(thud(120,.02)*.8,0)),.22),.6)
save('lane',hall(mix(.6,(bell(1046.5,.5,.12,.4),0)),.2),.4)
s=.42; x=np.zeros(int(s*R)); [put(x,click(1200,4200,.004)*(1-k*.13),k*.055+k*k*.004) for k in range(6)]; save('spinner',hall(x,.12),.45)
save('outlane',hall(glide(((0,520),(.5,190)),.5)*env(int(.5*R),.02,.2)+bp(noise(.5),300,1600)*env(int(.5*R),.03,.12)*.3),.45)
save('launch',hall(mix(.7,(click(300,3000,.012)*2,0),(thud(80,.05)*1.8,0),(sum(np.sin(2*np.pi*f*t(.6))*np.exp(-t(.6)/.12) for f in(310,467,702))*.35,.0),(bp(noise(.5),600,3500)*np.sin(np.pi*t(.5)/.5)**2*.25,.05)),.15),.7)
save('nudge',hall(mix(.3,(thud(62,.06)*2,0),(click(150,900,.03,.15),0)),.15),.6)
save('tick',hall(click(700,3500,.006,.04),.1),.4)
s=.34; save('page',hall(bp(noise(s),900,5200)*np.sin(np.pi*t(s)/s)**2*(.6+.4*np.sin(2*np.pi*7*t(s))),.1),.4)
# the house
kn=lambda v: mix(.2,(thud(185,.03,.18)*1.5*v,0),(click(250,1500,.014)*1.6*v,0))
save('knock',hall(mix(.75,(kn(1),0),(kn(.8),.15),(kn(1.05),.31)),.3),.75)
s=1.1; f=np.interp(t(s),(0,.3,.7,s),(210,320,260,390)); cr=np.sign(np.sin(2*np.pi*np.cumsum(f*(1+.03*lp(noise(s),18)*9))/R)); save('door',hall(mix(1.5,(thud(120,.04)*1.2,0),(click(800,3000,.01)*1.2,.01),(bp(cr,500,2600)*np.sin(np.pi*np.minimum(1,t(s)/s))*.35*(.6+.4*np.abs(lp(noise(s),14)*8)),.06)),.3),.6,.1)
x=np.zeros(int(1.5*R)); [put(x,mix(.12,(thud(150+20*(k%2),.02,.1),0),(click(300,1700,.01),0))*(.5+.09*k),k*.105) for k in range(8)]; save('stairs',hall(x,.32),.6)
s=1.4; save('lift',hall(mix(2.3,(lp(np.sign(np.sin(2*np.pi*np.cumsum(np.interp(t(s),(0,.4,s),(38,84,80)))/R)),420)*np.minimum(1,t(s)/.1)*np.minimum(1,(s-t(s))/.25)*.5,0),(bell(1760,.9,.3,.5)*.9,1.32)),.25),.6)
save('cellar',hall(mix(1.2,(glide(((0,300),(.35,95)),.4)*env(int(.4*R),.01,.2),0),(thud(70,.09,.4)*1.6,.34),(bp(noise(.6),250,2200)*env(int(.6*R),.01,.12)*np.clip(lp(np.abs(noise(.6)),40)*2,0,1)*1.6,.36)),.4),.65)
x=mix(1.1,(bell(2093,.7,.16,.7)*.6,0),(bell(2489,.7,.16,.7)*.5,.09),(bp(noise(.5),500,2500)*np.sin(np.pi*t(.5)/.5)**2*np.abs(lp(noise(.5),9)*8)*.4,.2)); save('bar',hall(x,.2),.5)
save('desk',hall(mix(2,(bell(1864.7,1.8,.55),0),(click(2000,8000,.003)*1.4,0)),.3),.65,.2)
x=np.zeros(int(2.4*R)); [put(x,tone(f,1.6,((1,1),(2,.4),(3,.2)))*env(int(1.6*R),.012,.42)*a,at) for f,at,a in((392,0,.8),(466.2,.12,.8),(587.3,.24,.9),(740,.40,1),(196,.0,.7))]; save('clue',hall(x,.4),.55,.3)
x=np.zeros(int(1.6*R)); [put(x,lp(np.tanh(tone(f,.5,((1,1),(2,.5),(3,.35)))*1.5),1500)*np.minimum(1,t(.5)/.02)*np.minimum(1,(.5-t(.5))/.1),at) for f,at in((233,0),(220,.3),(174.6,.6))]; save('wrong',hall(x,.3),.55)
save('chime',hall(mix(3.6,(bell(293.7,3.4,1.1,.8),0),(bell(146.8,3.4,1.3,.4)*.6,0),(thud(90,.05),0)),.5),.6,.5)
# the ghost
def boo(s,pts,v=.05): vib=1+v*np.sin(2*np.pi*5.2*t(s)); ts,fs=zip(*pts); ph=2*np.pi*np.cumsum(np.interp(t(s),ts,fs)*vib)/R; y=sum(a*np.sin(k*ph) for k,a in((1,1),(2,.5),(3,.18),(4,.08))); return (y+bp(noise(s),400,1500)*.5)*np.sin(np.pi*np.minimum(1,t(s)/s))**.6
save('boo',hall(mix(1.9,(boo(1.5,((0,230),(.35,470),(1.5,250))),0),(kn(1.3),0),(kn(1.1),.2)),.6),.75,.2)
save('fall',hall(mix(1.6,(boo(1.3,((0,480),(1.3,120))),0)),.55),.55,.2)
save('save',hall(mix(1.1,(boo(.7,((0,220),(.7,520)),.03)*.6,0),(bell(1318.5,.7,.2,.4)*.6,.45)),.35),.5)
# morning
def crow(): 
    x=np.zeros(int(2.3*R))
    for at,d,pts in((0,.16,((0,560),(.16,760))),(.2,.16,((0,700),(.16,820))),(.42,.24,((0,760),(.12,1000),(.24,900))),(.72,1.15,((0,900),(.18,1130),(.6,1040),(1.15,560)))):
        s=d; ts,fs=zip(*pts); ph=2*np.pi*np.cumsum(np.interp(t(s),ts,fs)*(1+.02*np.sin(2*np.pi*31*t(s))))/R; y=sum(np.sin(k*ph)*a for k,a in((1,.6),(2,1),(3,.8),(4,.5),(5,.35),(6,.2))); put(x,np.tanh(y*1.2)*np.minimum(1,t(s)/.02)*np.minimum(1,(s-t(s))/.05),at)
    return bp(x,500,5200)
save('rooster',hall(crow(),.35),.5,.2)
x=np.zeros(int(3.6*R)); [put(x,tone(f,2.2,((1,1),(2,.45),(3,.22),(4,.1)))*env(int(2.2*R),.012,.6)*.7,at) for f,at in((196,0),(246.9,0),(293.7,0),(392,.16),(493.9,.32),(587.3,.48),(784,.66),(987.8,.84),(392,1.1),(587.3,1.1),(987.8,1.1))]; save('win',hall(x,.4),.6,.4); print()
# the train
for i,f in enumerate((196,220,261.6)): save(f'buffer{i}',hall(mix(1.1,(sum(a*np.sin(2*np.pi*f*r*t(1))*np.exp(-t(1)/d) for r,a,d in((1,1,.12),(2.32,.7,.2),(4.25,.45,.16),(6.63,.25,.09))),0),(click(900,5000,.006)*1.6,0),(thud(85,.04)*1.6,0)),.2),.6)
x=np.zeros(int(1.3*R)); [put(x,bell(f,.35,.05,1.4)*a,at) for f,at,a in((2480,0,.8),(3120,.07,.6),(2210,.16,.9),(3560,.21,.5),(2790,.33,.7),(3300,.41,.5),(2350,.55,.6),(2950,.62,.4))]; save('dishes',hall(x,.18),.42)
s=1.5; w=bp(noise(s),250,1500)*(.6+.4*np.sin(2*np.pi*1.7*t(s)))*np.sin(np.pi*t(s)/s)**1.3; rails=np.zeros(int(s*R)); [put(rails,mix(.2,(thud(95,.03),0),(click(300,1600,.01),0)),at) for at in(.1,.2,.55,.65,1.0,1.1)]; save('wind',hall(w*.9+rails*.8,.1),.55)
x=np.zeros(int(1.0*R)); [put(x,mix(.16,(click(500,3500,.006),0),(thud(160,.03,.1)*.8,0)),at) for at in(0,.17)]; put(x,bp(noise(.35),300,1800)*np.sin(np.pi*t(.35)/.35)*.5,.3); put(x,mix(.3,(thud(105,.05)*1.8,0),(click(250,1800,.014)*1.4,0)),.62); save('unpack',hall(x,.18),.65)
s=1.7; f=np.interp(t(s),(0,.2,1.3,s),(1750,2350,2050,1300)); ph=2*np.pi*np.cumsum(f*(1+.004*lp(noise(s),30)*8))/R; sq=(np.sin(ph)+.5*np.sin(2.51*ph)+.3*np.sin(3.9*ph))*np.minimum(1,t(s)/.15)*np.minimum(1,(s-t(s))/.4); save('brake',hall(sq*.3+bp(noise(s),1500,6000)*np.sin(np.pi*t(s)/s)*.3,.2),.4)
s=1.6; en=np.minimum(1,t(s)/.12)*np.minimum(1,(s-t(s))/.3); wh=sum(np.sin(2*np.pi*np.cumsum(np.interp(t(s),(0,.15,1.3,s),(f*.93,f,f,f*.95))*(1+.004*np.sin(2*np.pi*6*t(s))))/R)*a for f,a in((554,1),(698.5,.8),(831,.7),(1108,.25))); save('whistle',hall((wh*.4+bp(noise(s),900,4500)*.22)*en,.45),.5,.2)
x=mix(2.6,(bell(1174.7,2,.5,.5),0),(bell(932.3,2,.6,.5),.32),(bp(noise(1.4),400,6000)*np.sin(np.pi*np.minimum(1,t(1.4)/1.4))**.7*.4,.7)); save('station',hall(x,.35),.5,.3)
# the theatre
for i,f in enumerate((98,123.5,146.8)): save(f'drum{i}',hall(mix(1.2,(sum(a*np.sin(2*np.pi*np.cumsum(np.interp(t(1.1),(0,.05),(f*r*1.06,f*r)))/R)*np.exp(-t(1.1)/d) for r,a,d in((1,1,.3),(1.5,.6,.22),(1.98,.4,.16),(2.44,.25,.1))),0),(click(200,1600,.01)*1.4,0)),.28),.7)
s=1.5; ap=np.zeros(int(s*R)); [put(ap,bp(noise(.03),700+rng.random()*600,3800)*env(int(.03*R),.0005,.006)*rng.uniform(.3,1),float(rng.random()**.8*(s-.2))) for _ in range(150)]; save('applause',hall(ap*np.minimum(1,t(s)/.15)*np.minimum(1,(s-t(s))/.6),.35),.5)
s=1.2; f=np.interp(t(s),(0,.4,.8,s),(120,180,150,220)); cr=np.sign(np.sin(2*np.pi*np.cumsum(f*(1+.05*lp(noise(s),14)*9))/R)); x=bp(cr,400,2200)*(.4+.6*np.abs(np.sin(2*np.pi*2.2*t(s))))*.3; x+=bp(noise(s),300,1400)*np.abs(np.sin(2*np.pi*2.2*t(s)))*.25; save('ropes',hall(x*np.sin(np.pi*t(s)/s)**.5,.2),.5)
save('trapdoor',hall(mix(1.3,(click(500,3000,.01)*1.5,0),(glide(((0,340),(.3,110)),.35)*env(int(.35*R),.01,.15)*.7,.05),(thud(75,.09,.5)*2,.36),(click(150,1200,.03,.2)*1.5,.36)),.4),.7)
x=np.zeros(int(.9*R)); [put(x,mix(.09,(click(900,4500,.004)*1.4,0),(tone(520,.08)*env(int(.08*R),.0005,.012)*.6,0)),k*.075) for k in range(9)]; save('crank',hall(x,.15),.5)
s=1.5; ru=lp(noise(s),160)*(1+.5*np.sin(2*np.pi*7*t(s)))*np.sin(np.pi*t(s)/s)**.7; f=np.interp(t(s),(0,s),(90,110)); cr=bp(np.sign(np.sin(2*np.pi*np.cumsum(f*(1+.06*lp(noise(s),10)*9))/R)),300,1200)*.05*np.sin(np.pi*t(s)/s); save('stage',hall(ru*1.6+cr,.15),.5)
save('lights',hall(mix(1.4,(click(300,2600,.02)*2,0),(thud(60,.09,.5)*2,.0),(tone(100,1,((1,1),(2,.4),(3,.3)))*np.exp(-t(1)/.35)*.25,.02)),.45),.65)
print()
