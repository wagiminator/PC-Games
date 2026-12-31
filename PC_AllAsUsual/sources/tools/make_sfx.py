"""The sounds the database did not have: a snore, two whooshes of a sleeve, a gasp of the violin strings. Computed. data/sfx/"""
import os,subprocess,numpy as np; from scipy.signal import butter,sosfilt
SR=44100; R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','data','sfx'); rng=np.random.default_rng(3)
def flt(x,lo,hi): return sosfilt(butter(2,[lo,hi],'band',fs=SR,output='sos'),x)
def out(n,x):
    x=x/abs(x).max()*.7; p=subprocess.Popen(['ffmpeg','-v','error','-y','-f','f32le','-ar',str(SR),'-ac','1','-i','-','-c:a','libvorbis','-q:a','4',f'{R}/{n}.ogg'],stdin=subprocess.PIPE); p.communicate(x.astype('f4').tobytes())
n=int(2.6*SR); t=np.arange(n)/SR; r=np.zeros(n)
rate=38+16*np.sin(np.pi*np.clip(t/1.1,0,1)); ph=np.cumsum(rate)/SR; pulse=np.exp(-((ph%1)*9)); r=flt(rng.standard_normal(n)*pulse+pulse*1.5,120,900)*np.sin(np.pi*np.clip(t/1.15,0,1))**.7
wh=t-1.35; f=900+900*np.clip(wh/.9,0,1)-500*np.clip((wh-.5)/.5,0,1); w=np.sin(2*np.pi*np.cumsum(f)/SR)*np.sin(np.pi*np.clip(wh/1.0,0,1))**1.5*(wh>0)*.16; out('snore',r/abs(r).max()+w+.05*flt(rng.standard_normal(n),900,4000)*np.sin(np.pi*np.clip(wh/1.0,0,1))*(wh>0))
for k,(a,b) in enumerate(((500,2600),(2400,600))):
    n=int(.24*SR); t=np.arange(n)/SR; u=t/t[-1]; x=rng.standard_normal(n); y=sum(flt(x,c*.7,c*1.4)*np.exp(-((np.log2(c)-np.log2(a+(b-a)*u))/.6)**2) for c in (400,700,1200,2000,3200)); out(f'swish{k}',y*np.sin(np.pi*u)**1.3)
# the parrot: two hoarse cries, the second one higher
import numpy as np, subprocess, os
def _parrot():
    from scipy.signal import butter, sosfilt
    sr=44100; rng=np.random.default_rng(3); out=np.zeros(int(sr*1.15))
    for t0,d,f0,f1 in ((0,.38,760,520),(.47,.55,980,560)):
        n=int(sr*d); t=np.arange(n)/sr; u=t/d; f=(f0+(f1-f0)*u+130*np.sin(np.pi*u))*(1+.05*np.sin(2*np.pi*31*t)); ph=2*np.pi*np.cumsum(f)/sr; x=sum(np.sin(k*ph+.4*k*k)/k**.55 for k in range(1,15)); x*=1+.75*np.sign(np.sin(2*np.pi*74*t))*.6; x+=rng.normal(0,.9,n)
        y=sum(g*sosfilt(butter(2,[c*.8,c*1.25],'band',fs=sr,output='sos'),x) for c,g in ((1250,1),(2500,1.3),(3900,.8))); y*=np.minimum(1,t/.012)*np.minimum(1,(d-t)/.09); i=int(t0*sr); out[i:i+n]+=y
    out/=np.abs(out).max()/.8; o=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../data/sfx/squawk.ogg'); subprocess.run(['ffmpeg','-v','error','-y','-f','f32le','-ar',str(sr),'-ac','1','-i','-','-c:a','libvorbis','-q:a','4',o],input=out.astype(np.float32).tobytes(),check=True)
_parrot()
