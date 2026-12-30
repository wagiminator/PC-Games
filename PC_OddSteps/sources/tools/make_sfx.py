#!/usr/bin/env python3
"""Calculates all sounds of the game: python3 tools/make_sfx.py (needs numpy, scipy, ffmpeg)."""
import subprocess, os
import numpy as np
from scipy.signal import butter, sosfilt, fftconvolve
R=48000; out=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','data','sfx'); os.makedirs(out,exist_ok=True); rng=np.random.default_rng(3)
t=lambda s: np.arange(int(s*R))/R
def bp(x,lo,hi,o=2): return sosfilt(butter(o,[lo,hi],'band',fs=R,output='sos'),x)
def lp(x,f,o=2): return sosfilt(butter(o,f,'low',fs=R,output='sos'),x)
noise=lambda s: rng.standard_normal(int(s*R))
def env(s,a,d): x=t(s); return np.minimum(1,x/max(a,1e-4))*np.exp(-np.maximum(0,x-a)/d)
def sweep(pts,s): ts,fs=zip(*pts); return np.sin(2*np.pi*np.cumsum(np.interp(t(s),ts,fs))/R)
far=[bp(rng.standard_normal(int(2.2*R)),90,2600)*np.exp(-t(2.2)/.55) for _ in range(2)]; far=[r/np.sqrt((r**2).sum()) for r in far]   # the wide open: a long, dark echo
def wide(x,w): y=np.array([fftconvolve(x,r) for r in far])*w; y[:,:len(x)]+=x; return y
def put(dst,x,at): i=int(at*R); n=min(len(x),len(dst)-i); dst[i:i+n]+=x[:n]
def mix(s,*q): x=np.zeros(int(s*R)); [put(x,a,at) for a,at in q]; return x
def save(name,y,peak=.8,fade=.05,q='3'):
    y=np.atleast_2d(y).astype(float); y=np.vstack([y,y]) if len(y)==1 else y; a=np.abs(y).max(0); k=np.nonzero(a>a.max()*.002)[0]; y=y[:,:k[-1]+1].copy(); n=min(int(fade*R),y.shape[1]); 
    if n: y[:,-n:]*=np.linspace(1,0,n)
    y*=peak/np.abs(y).max(); subprocess.run(['ffmpeg','-v','error','-y','-f','s16le','-ar',str(R),'-ac','2','-i','-','-c:a','libvorbis','-q:a',q,f'{out}/{name}.ogg'],input=(np.clip(y.T,-1,1)*32767).astype('<i2').tobytes(),check=True); print(name,round(y.shape[1]/R,2),end='  ')
def grains(s,n,lo,hi,d=.004):                                    # thousands of grains that slide
    x=np.zeros(int(s*R))
    for _ in range(n): put(x,bp(rng.standard_normal(int(.02*R)),lo,min(hi,lo*3+rng.random()*hi))*np.exp(-t(.02)/d)*rng.uniform(.2,1),float(rng.beta(1.4,2.6))*(s-.03))
    return x
for i in range(4): s=.30; x=grains(s,70,900+80*i,6000)*env(s,.012,.085)*1.4+lp(noise(s),240)*env(s,.004,.045)*2.2+bp(noise(s),1500,6500)*env(s,.02,.05)*.35; save(f'step{i}',wide(x,.06),.5)
save('rockstep',wide(mix(.3,(bp(noise(.1),300,2600)*env(.1,.001,.02)*2,0),(bp(noise(.12),1800,7000)*env(.12,.002,.03)*.5,.02)),.18),.55)
s=1.5; boom=sum(a*np.sin(2*np.pi*np.cumsum(np.interp(t(s),(0,.08,s),(f*1.18,f,f*.97)))/R)*env(s,.006,d) for f,a,d in((62,1,.42),(93,.55,.3),(127,.35,.22),(188,.18,.14))); save('boom',wide(boom+grains(s,120,500,3500)*env(s,.03,.3)*.35,.45),.85,.2)
s=.8; save('heard',wide((sweep(((0,70),(.12,104),(s,58)),s)+.4*sweep(((0,140),(.12,207),(s,116)),s))*env(s,.03,.2),.5),.6,.1)
s=.55; save('hum',wide((np.sin(2*np.pi*82*t(s))+.45*np.sin(2*np.pi*123*t(s))+.25*np.sin(2*np.pi*164.6*t(s)))*np.sin(np.pi*t(s)/s)**2,.3),.6)
save('thump',wide(mix(.6,(sweep(((0,120),(.05,52),(.5,46)),.5)*env(.5,.002,.11)*1.4,0),(bp(noise(.08),500,2600)*env(.08,.001,.012)*1.1,0)),.35),.8)
save('plant',wide(mix(.9,(bp(noise(.12),300,2500)*env(.12,.002,.03)*1.6,0),(grains(.5,80,900,5000)*env(.5,.02,.12),.05),(bp(noise(.05),1500,6000)*env(.05,.001,.008)*1.4,.42),(bp(noise(.05),1500,6000)*env(.05,.001,.008)*1.4,.52)),.15),.6)
s=2.8; f=np.interp(t(s),(0,.5,1.1,2.0,s),(38,74,96,60,34)); vib=1+.06*np.sin(2*np.pi*27*t(s)); ph=2*np.pi*np.cumsum(f*vib)/R; ro=np.tanh((np.sin(ph)+.7*np.sin(2.02*ph)+.5*np.sin(3.1*ph)+.4*np.sin(5.3*ph))*2.2); ro=bp(ro,45,1500)*np.interp(t(s),(0,.4,1.0,2.0,s),(0,.6,1,.6,0)); horn=lp(np.tanh(np.sin(ph*1.5)*3),700)*np.interp(t(s),(0,.5,1.2,2.2,s),(0,.2,.7,.25,0)); sand=lp(noise(s),2600)*np.interp(t(s),(0,.3,.9,s),(0,.8,.9,0))*.8; save('roar',wide(ro+horn*.6+sand*.7,.5),.95,.4)
save('snap',wide(mix(1.1,(sweep(((0,160),(.06,44),(.9,34)),.9)*env(.9,.002,.2)*1.6,0),(lp(noise(.5),1800)*env(.5,.002,.07)*1.5,0),(grains(.9,140,600,4000)*env(.9,.05,.3)*.6,.08)),.4),.9,.2)
x=np.zeros(int(1.3*R)); [put(x,sweep(((0,f0),(.05,f0*1.7),(.09,f0*1.3)),.09)*env(.09,.006,.03)*a,at) for f0,at,a in((420,0,.7),(500,.13,.9),(380,.27,.8),(560,.40,.9),(450,.55,.7),(620,.68,.6))]; put(x,bp(noise(.7),700,3500)*np.sin(np.pi*t(.7)/.7)*.10,.05); save('drink',wide(x,.12),.5)
def pluck(f,s=2.4,b=.5):
    n=int(R/f); y=np.zeros(int(s*R)); buf=lp(rng.uniform(-1,1,n),5200); 
    for i in range(0,len(y),n): m=min(n,len(y)-i); y[i:i+m]=buf[:m]; buf=.996*(b*buf+(1-b)*np.roll(buf,1))
    return y
x=np.zeros(int(3.4*R)); [put(x,pluck(f)*a,at) for f,at,a in((146.8,0,.8),(220,.07,.7),(293.7,.15,.8),(349.2,.26,.7),(440,.42,.9),(587.3,.62,.8))]; save('win',wide(x,.35),.6,.5)
s=1.9; save('dry',wide((sweep(((0,300),(.6,230),(s,110)),s)*.5+bp(noise(s),400,1500)*.5)*np.sin(np.pi*np.minimum(1,t(s)/s))**.7,.4),.5,.3)
s=1.0; save('sink',wide(lp(noise(s),700)*np.abs(np.sin(2*np.pi*3.1*t(s)))*env(s,.05,.4)*1.6+sweep(((0,150),(s,58)),s)*env(s,.05,.4)*.6,.25),.6,.2)
save('tick',wide(bp(noise(.05),600,3200)*env(.05,.001,.008),.1),.4)
# the goat, the canyon and the tune (bleat.ogg and gust.ogg come from the collection of sounds: Dreamhop's sheep, a little higher, and Nest Duel's gust)
save('hoof',wide(mix(.35,(bp(noise(.07),700,2600)*env(.07,.001,.010)*1.5,0),(bp(noise(.07),900,3200)*env(.07,.001,.009)*1.1,.045),(sweep(((0,210),(.05,120)),.05)*env(.05,.001,.016)*.8,0),(grains(.25,24,1200,6000)*env(.25,.01,.05)*.6,.02)),.08),.5)
x=mix(1.8,*[(lp(noise(.12),1900-260*i)*env(.12,.004,.030)*1.4*.62**i+sweep(((0,190-14*i),(.1,96)),.12)*env(.12,.003,.03)*.6*.62**i,.16*i) for i in range(6)]); save('echo',wide(x,.75),.55,.4)
def oud(f,s=2.2):                                                 # a plucked double string in a wooden body
    y=pluck(f,s,.55)+.8*np.roll(pluck(f*1.0035,s,.55),260); y[:260]*=.6; return y+1.6*bp(y,170,330)+.5*bp(y,560,900)+np.concatenate([bp(noise(.03),1200,4200)*env(.03,.001,.006)*.5,np.zeros(len(y)-int(.03*R))])
save('oud',wide(oud(146.83),.22),.75,.4)
# without end: the last seconds are blended into the first ones
def endless(x,o=2.0): n=int(o*R); a=np.linspace(0,np.pi/2,n); y=x[:,:-n].copy(); y[:,:n]=y[:,:n]*np.sin(a)+x[:,-n:]*np.cos(a); return y
def slow(s,f,seed): g=np.random.default_rng(seed); k=int(s*f)+4; return np.interp(t(s)*f,np.arange(k),g.random(k))
s=22; w=np.array([sum(bp(noise(s),lo,hi)*(slow(s,.5,i*7+c)**2)*a for i,(lo,hi,a) in enumerate(((160,420,1.2),(420,900,.8),(900,2000,.35),(3000,7000,.10)))) for c in(1,2)]); wh=np.array([sweep([(i*2,430+260*v) for i,v in enumerate(np.random.default_rng(5).random(13))],s)*slow(s,.4,9+c)**4*.10 for c in(1,2)]); save('wind',endless(w+wh*np.abs(bp(noise(s),300,900))*2),.5,0,'2')
s=8; u=np.array([(lp(noise(s),90)*2.2+bp(noise(s),60,260)*.5)*(.6+.8*slow(s,2.2,c+30)) for c in(1,2)]); save('rumble',endless(u,1.5),.9,0,'2')
print()
