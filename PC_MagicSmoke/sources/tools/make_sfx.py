#!/usr/bin/env python3
"""Calculates all sounds of the game: python3 tools/make_sfx.py (needs numpy, scipy, ffmpeg)."""
import subprocess, os
import numpy as np
from scipy.signal import butter, sosfilt, fftconvolve
R=48000; out=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','data','sfx'); os.makedirs(out,exist_ok=True); rng=np.random.default_rng(11)
t=lambda s: np.arange(int(s*R))/R
def bp(x,lo,hi,o=2): return sosfilt(butter(o,[lo,hi],'band',fs=R,output='sos'),x)
def lp(x,f,o=2): return sosfilt(butter(o,f,'low',fs=R,output='sos'),x)
noise=lambda s: rng.standard_normal(int(s*R))
def env(n,a,d): x=np.arange(n)/R; return np.minimum(1,x/max(a,1e-4))*np.exp(-np.maximum(0,x-a)/d)
def tone(f,s,h=((1,1),)): return sum(a*np.sin(2*np.pi*f*k*t(s)) for k,a in h)
room=[bp(rng.standard_normal(int(.4*R)),200,5200)*np.exp(-np.arange(int(.4*R))/R/.07) for _ in range(2)]; room=[r/np.sqrt((r**2).sum()) for r in room]
def hall(x,w=.22): y=np.array([fftconvolve(x,r) for r in room])*w; y[:,:len(x)]+=x; return y
def put(dst,x,at): i=int(at*R); n=min(len(x),len(dst)-i); dst[i:i+n]+=x[:n]
def save(name,y,peak=.8,fade=.02):
    y=np.atleast_2d(y).astype(float); y=np.vstack([y,y]) if len(y)==1 else y; a=np.abs(y).max(0); k=np.nonzero(a>a.max()*.0015)[0]; y=y[:,:k[-1]+1]; n=min(int(fade*R),y.shape[1]); y[:,-n:]*=np.linspace(1,0,n); y*=peak/np.abs(y).max()
    subprocess.run(['ffmpeg','-v','error','-y','-f','s16le','-ar',str(R),'-ac','2','-i','-','-c:a','libvorbis','-q:a','3',f'{out}/{name}.ogg'],input=(np.clip(y.T,-1,1)*32767).astype('<i2').tobytes(),check=True); print(name,round(y.shape[1]/R,2),'s')
soft=((1,1),(2,.32),(3,.12),(4,.05))
# the meter: one beep per fault; the note goes up with the number
for n,f in enumerate((659.3,784,880,987.8,1174.7)):
    x=np.zeros(int(.75*R)); 
    for k in range(max(1,n)): s=.13 if n else .3; q=tone(f,s,soft)*np.minimum(1,t(s)/.004)*np.minimum(1,(s-t(s))/.03)*(1 if n else np.exp(-t(s)/.12)); put(x,q,k*.12)
    save(f'beep{n}',hall(x),.42)
x=np.zeros(int(.9*R)); 
for k,f in enumerate((784,987.8,1318.5)): put(x,tone(f,.5,soft)*env(int(.5*R),.004,.11),k*.055)
save('led_ok',hall(x),.42)
x=np.zeros(int(.6*R)); 
for k in(0,.13): s=.1; put(x,np.tanh(tone(196,s,((1,1),(3,.5),(5,.25)))*1.4)*np.minimum(1,t(s)/.004)*np.minimum(1,(s-t(s))/.02),k)
save('led_bad',hall(lp(x,2600)),.42)
x=np.zeros(int(1*R)); 
for k,f in enumerate((523,659,784,1046,1318)): put(x,tone(f,.4,((1,1),(2,.2)))*env(int(.4*R),.003,.09)*(1-k*.1),k*.045)
save('open',hall(x,.35),.35)
# the smoke: a crack, a fizz, a long breath
s=2.6; n=int(s*R); x=np.zeros(n); put(x,np.tanh(lp(noise(.25),3000)*env(int(.25*R),.0005,.03)*6),0); put(x,tone(70,.4)*env(int(.4*R),.001,.07)*1.5,0)
fz=bp(noise(s),2500,9000)*np.exp(-t(s)/.55)*np.clip(lp(np.abs(noise(s)),30)*2.2-1.1,0,None)*3; br=bp(noise(s),300,1500)*np.minimum(1,t(s)/.3)*np.exp(-t(s)/.8)*.35; save('burn',hall(x+fz+br),.85,.3)
x=np.zeros(int(2.6*R)); 
for k,(a,f) in enumerate(((0,392),(.28,370),(.56,349),(.84,329.6))): d=.26 if k<3 else 1.3; q=tone(f,d,((1,1),(2,.5),(3,.35),(4,.2)))*np.minimum(1,t(d)/.02)*np.minimum(1,(d-t(d))/.06)*(1+.25*np.sin(2*np.pi*5.5*t(d))*(k==3)); put(x,lp(q,1800),a)
save('fail',hall(x,.3),.55,.1)
def rip(s,f0,f1): return bp(noise(s),f0,f1)*(.4+.6*np.abs(lp(noise(s),160))*7)*np.minimum(1,t(s)/.01)*np.minimum(1,(s-t(s))/.03)
save('tape',hall(np.concatenate([rip(.17,1200,6500),bp(noise(.03),200,1500)*env(int(.03*R),.001,.008)*3])),.42); save('untape',hall(rip(.2,900,4800)[::-1]),.36)
save('tick',hall(bp(noise(.04),700,3500)*env(int(.04*R),.0007,.006)),.4)
x=np.zeros(int(.3*R)); [put(x,tone(147,.08)*env(int(.08*R),.002,.03),a) for a in(0,.1)]; save('deny',hall(x),.5)
s=.34; save('page',hall(bp(noise(s),900,5200)*np.sin(np.pi*t(s)/s)**2*(.6+.4*np.sin(2*np.pi*7*t(s)))),.4)
s=1.25; x=bp(noise(s),3200,9500)*np.minimum(1,t(s)/.05)*np.exp(-t(s)/.5)*(.5+.5*np.clip(lp(noise(s),40)*9,0,1)); x[:int(.02*R)]+=bp(noise(.02),1000,4000)*2; save('solder',hall(x),.4,.1)
# current: a relay, a hum that rises, a warm chord
s=2.6; x=np.zeros(int(s*R)); put(x,bp(noise(.05),400,3000)*env(int(.05*R),.0008,.01)*4,0); hum=sum(np.sin(2*np.pi*50*k*t(s))/k for k in(1,2,3,5))*np.minimum(1,t(s)/.5)*np.minimum(1,(s-t(s))/.8)*.35; x+=hum
for k,f in enumerate((261.6,329.6,392,523.3,659.3)): put(x,tone(f,1.9,soft)*env(int(1.9*R),.03,.6)*.42,.3+k*.13)
save('power',hall(x,.35),.7,.3)
# ---- the devices wake up
bell=lambda f,s,d: sum(a*np.sin(2*np.pi*f*r*t(s))*np.exp(-t(s)/(d*q)) for r,a,q in((1,1,1),(2.0,.5,.7),(2.76,.35,.45),(5.4,.18,.2),(.5,.25,1.2)))*np.minimum(1,t(s)/.001)
x=np.zeros(int(2.8*R)); put(x,bell(784,2,.6),0); put(x,bell(622,2.2,.8),.55); save('d_bell',hall(x,.3),.8,.2)
x=np.zeros(int(1.7*R)); [put(x,bp(noise(.02),1500,5000)*env(int(.02*R),.0005,.004)*(.5),k*.11) for k in range(6)]; put(x,tone(110,.25)*env(int(.25*R),.001,.05)*2+bp(noise(.25),500,3500)*env(int(.25*R),.0006,.018)*3,.72); put(x,bell(1568,.9,.25)*.6,.74); save('d_toaster',hall(x),.8,.1)
# a radio finds its station
s=4.2; n=int(s*R); st=bp(noise(s),500,4200)*np.interp(t(s),(0,.9,1.4,s),(1,.8,.10,.04)); wh=np.sin(2*np.pi*np.cumsum(np.interp(t(s),(0,.5,1.0,1.35,s),(2600,900,1900,420,420)))/R)*np.interp(t(s),(0,.1,1.2,1.4,s),(0,.35,.25,0,0)); m=np.zeros(n)
for k,(a,f,d) in enumerate(((0,392,.3),(.3,523.3,.3),(.6,659.3,.3),(.9,784,.45),(1.35,659.3,.15),(1.5,698.5,.3),(1.8,587.3,.3),(2.1,523.3,.6))): q=tone(f,d,((1,1),(2,.6),(3,.4),(4,.3)))*np.minimum(1,t(d)/.02)*np.minimum(1,(d-t(d))/.03); put(m,q,1.35+a)
for k in range(6): put(m,tone((130.8,196)[k%2],.3,((1,1),(2,.4)))*env(int(.3*R),.005,.12)*1.1,1.35+k*.45)
save('d_radio',hall(bp(st*.8+wh+m*.55*np.interp(t(s),(0,1.3,1.5,s),(0,0,1,1)),280,3800)),.7,.3)
x=np.zeros(int(2.8*R)); s=1.5; mo=lp(np.sign(np.sin(2*np.pi*np.cumsum(np.interp(t(s),(0,.5,s),(60,165,160)))/R)),900)*np.minimum(1,t(s)/.1)*np.minimum(1,(s-t(s))/.3)*.4; put(x,mo,0)
for a,f0,f1,d in((1.45,900,1500,.12),(1.62,1500,1100,.10),(1.80,1200,2100,.2)): put(x,np.sin(2*np.pi*np.cumsum(np.linspace(f0,f1,int(d*R)))/R)*np.sin(np.pi*t(d)/d)[:int(d*R)],a)
[put(x,bp(noise(.13),1500,7000)*np.sin(np.pi*t(.13)/.13)*.5,.3+k*.27) for k in range(4)]; save('d_robot',hall(x),.7,.1)
s=3.6; x=np.zeros(int((s+.6)*R)); st=.125
for k in range(26):
    f=130.8*2**(([0,7,12,15,19,15,12,7][k%8]+(5 if 8<=k<16 else 0))/12); d=.2; ph=(f*t(d))%1; saw=2*ph-1+2*((f*1.006*t(d))%1)-1; c=600+2600*np.sin(np.pi*min(1,k/25)); q=lp(lp(saw,c),c*1.4)*env(len(saw),.003,.09); put(x,q,k*st)
save('d_synth',hall(x,.45),.7,.4)
