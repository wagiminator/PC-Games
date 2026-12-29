#!/usr/bin/env python3
"""Calculates all effects of the game: python3 tools/make_sfx.py (needs numpy, scipy, ffmpeg)."""
import subprocess, os
import numpy as np
from scipy.signal import butter, sosfilt, fftconvolve
R=48000; out=os.path.join(os.path.dirname(__file__),'..','data','sfx'); os.makedirs(out,exist_ok=True)
rng=np.random.default_rng(7)
t=lambda s: np.arange(int(s*R))/R
def bp(x,lo,hi,o=2): return sosfilt(butter(o,[lo,hi],'band',fs=R,output='sos'),x)
def lp(x,f,o=2): return sosfilt(butter(o,f,'low',fs=R,output='sos'),x)
def hp(x,f,o=2): return sosfilt(butter(o,f,'high',fs=R,output='sos'),x)
def noise(s): return rng.standard_normal(int(s*R))
def sweep(f0,f1,s,curve=1): x=t(s)/s; f=f0+(f1-f0)*x**curve; return np.sin(2*np.pi*np.cumsum(f)/R)
def env(n,a,d,p=1): x=np.arange(n)/R; return np.minimum(1,x/max(a,1e-4))*np.exp(-np.maximum(0,x-a)/d*p)
def tail(sec,hi,lo=120,early=0.0):                       # the sea as a hall: long, dark, a little wide
    n=int(sec*R); x=np.arange(n)/n; o=[]
    for c in range(2):
        y=bp(rng.standard_normal(n),lo,hi)*np.exp(-6.5*x)*np.minimum(1,x*30+early); o.append(y/np.sqrt((y**2).sum()))
    return np.array(o)
def hall(x,h,wet,dry=1.0): 
    y=np.array([fftconvolve(x,c) for c in h])*wet; y[:,:len(x)]+=x*dry; return y
def save(name,y,peak=0.9,fade=0.03):
    y=np.atleast_2d(y).astype(float); 
    if y.shape[0]==1: y=np.vstack([y,y])
    a=np.abs(y).max(0); k=np.nonzero(a>a.max()*0.0012)[0]; y=y[:,:k[-1]+1]; n=min(int(fade*R),y.shape[1]); y[:,-n:]*=np.linspace(1,0,n); y*=peak/np.abs(y).max()
    raw=(np.clip(y.T,-1,1)*32767).astype('<i2').tobytes()
    subprocess.run(['ffmpeg','-v','error','-y','-f','s16le','-ar',str(R),'-ac','2','-i','-','-c:a','libvorbis','-q:a','3',f'{out}/{name}.ogg'],input=raw,check=True)
    print(f'{name:12s} {y.shape[1]/R:5.2f} s  rms {20*np.log10(np.sqrt((y**2).mean())):.1f} dB')
sea=tail(4.2,2600); far=tail(5.0,1100); room=tail(0.35,3500,200,0.5)
# ---- sonar
x=sweep(1480,1440,0.55)*env(int(.55*R),0.004,0.22)+0.25*sweep(2960,2880,.55)*env(int(.55*R),0.003,0.07); save('ping',hall(x,sea,0.55,0.8),0.85)
x=sweep(1470,1445,0.35)*env(int(.35*R),0.012,0.14); save('echo',hall(lp(x,2600),far,0.6,0.55),0.6)
n=int(.9*R); ring=sum(a*np.sin(2*np.pi*f*t(.9))*np.exp(-t(.9)/d) for f,a,d in((1210,1,.30),(1816,.4,.16),(2437,.25,.10),(605,.3,.25))); ring*=np.minimum(1,t(.9)/.002); clank=bp(noise(.05),1500,5000)*env(int(.05*R),.001,.012)*.6; ring[:len(clank)]+=clank; save('pinged',hall(ring,sea,0.5,1),0.95)
# ---- torpedoes
s=2.2; hiss=bp(noise(s),500,5200)*env(int(s*R),0.03,0.32); thud=sweep(90,42,s,.5)*env(int(s*R),0.004,0.16)*2.4; bub=np.zeros(int(s*R))
for k in range(46):
    a=int(rng.uniform(.25,1.9)*R); L=int(rng.uniform(.03,.09)*R); f=rng.uniform(260,800); q=np.sin(2*np.pi*np.cumsum(np.linspace(f,f*1.7,L))/R)*np.hanning(L)*rng.uniform(.05,.22)*np.exp(-a/R*.8); bub[a:a+L]+=q[:max(0,len(bub)-a)]
launch=hiss*1.1+thud+bub; save('launch',hall(launch,room,0.3,1),0.9)
save('launch_far',hall(lp(hiss*0.7+thud*1.4+bub*.8,700),far,0.7,0.5),0.75)
def bang(s,cut,sub,seed): 
    b=lp(noise(s),cut)*env(int(s*R),0.006,s*0.13)*2.2; b2=lp(noise(s),120)*env(int(s*R),0.03,s*0.28)*5; k=sweep(sub*2,sub*.6,s,.35)*env(int(s*R),0.003,s*.12)*3
    r=np.zeros(int(s*R))
    for _ in range(9): a=int(rng.uniform(.15,s*.6)*R); L=int(.5*R); q=lp(rng.standard_normal(L),260)*env(L,.02,.12)*rng.uniform(.6,2)*np.exp(-a/R); r[a:a+L]+=q[:len(r)-a]
    return b+b2+k+r
save('boom',hall(np.tanh(bang(3.2,900,48,1)*.6),far,0.8,0.8),0.9)
def metal(s,fs,dec): return sum(rng.uniform(.4,1)*np.sin(2*np.pi*f*t(s)+rng.uniform(0,6))*np.exp(-t(s)/(dec*rng.uniform(.5,1.2))) for f in fs)
h=np.tanh(bang(3.4,3800,55,2)*.8); m=metal(3.4,[137,211,318,454,611,873,1290,1711],.5)*.35; h[:len(m)]+=m; 
for k in range(14): a=int(rng.uniform(.3,2.4)*R); L=int(.25*R); q=bp(rng.standard_normal(L),900,5000)*env(L,.002,.04)*rng.uniform(.1,.4); h[a:a+L]+=q[:len(h)-a]
save('hit',hall(h,room,0.4,1),0.97)
# ---- a boat goes down: a bang, groaning steel, silence
s=6.5; y=np.zeros(int(s*R)); b=np.tanh(bang(4,1200,45,3)*.7); y[:len(b)]+=b
def groan(s,f0,f1,rough): 
    x=t(s)/s; f=f0+(f1-f0)*x+6*np.interp(x,np.linspace(0,1,12),rng.standard_normal(12)); p=2*np.pi*np.cumsum(f)/R; w=sum(np.sin(p*k)/k**.8 for k in(1,2,3,4,5,7)); return bp(w*(1+rough*lp(rng.standard_normal(len(x)),60)*8),80,1500)*np.sin(np.pi*x)**.7
for a,l,f0,f1,g in((1.3,1.5,190,95,.55),(2.6,1.9,140,210,.45),(4.0,2.2,170,60,.5)): q=groan(l,f0,f1,.4)*g; i=int(a*R); y[i:i+len(q)]+=q[:len(y)-i]
for a in(2.2,3.5,4.4): L=int(.7*R); q=np.tanh(lp(rng.standard_normal(L),500)*env(L,.004,.09)*3)*.6; i=int(a*R); y[i:i+L]+=q[:len(y)-i]
save('sunk',hall(y,far,0.75,0.6),0.92,1.2)
# ---- inside the boat
bell=lambda f,s=1.1: metal(s,[f,f*2.01,f*2.76,f*5.4],.32)*np.minimum(1,t(s)/.001)
x=np.zeros(int(1.5*R)); b=bell(1050); x[:len(b)]+=b; i=int(.16*R); x[i:i+len(b)]+=b*.85; save('telegraph',hall(x,room,0.35,1),0.5)
s=2.6; x=bp(noise(s),180,2400)*np.minimum(1,t(s)/.25)*np.exp(-np.maximum(0,t(s)-1.1)/.5)*.8+lp(noise(s),130)*np.sin(np.pi*t(s)/s)*3.2; save('ballast',hall(x,room,0.3,1),0.6)
x=np.zeros(int(.7*R)); L=int(.12*R); x[:L]+=bp(noise(.12),200,2600)*env(L,.001,.02); x+=metal(.7,[180,322,512,890],.09)*.4; i=int(.17*R); x[i:i+L]+=bp(noise(.12),300,3400)*env(L,.001,.014)*.7; save('loaded',hall(x,room,0.35,1),0.6)
s=1.15; x=t(s); g=((x<.42)|((x>.55)&(x<.97))).astype(float); g=lp(g,40,1); a=np.sign(np.sin(2*np.pi*233*x))*.5+np.sin(2*np.pi*466*x)*.5; save('alarm',hall(lp(a*g,1500),room,0.3,1),0.6)
for i,(f0,f1,l) in enumerate(((210,150,1.5),(120,175,2.0),(310,240,1.0)),1): save(f'creak{i}',hall(groan(l,f0,f1,.9),room,0.5,1),0.5)
def scratch(s,k): x=bp(noise(s),1600,6500)*(0.55+0.45*np.sin(2*np.pi*k*t(s)))*np.minimum(1,t(s)/.02)*np.minimum(1,(s-t(s))/.06); return x
save('pencil',scratch(.34,9),0.35)
L=int(.05*R); save('tick',hall(bp(noise(.05),900,4200)*env(L,.0008,.006)+metal(.05,[1400,2300],.012)*.3,room,.15,1),0.4)
x=np.zeros(int(.3*R)); 
for a in(0,.11): i=int(a*R); L=int(.07*R); x[i:i+L]+=np.sin(2*np.pi*150*t(.07))*env(L,.002,.03)
save('deny',hall(x,room,.3,1),0.5)
x=np.zeros(int(1.4*R)); 
for a,f in((0,660),(.13,880)): i=int(a*R); q=bell(f,1.1)[:len(x)-i]; x[i:i+len(q)]+=q
save('done',hall(x,room,.4,1),0.4)
