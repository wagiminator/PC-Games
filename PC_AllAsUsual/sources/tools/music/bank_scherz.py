"""Bank scherz: a burglar who has to make the music himself, and other jokes. Kazoo, humming, a mouth that plays the double bass, tongue clicks, whistling,
jew's harp and slide whistle. All computed. Writes banks/scherz.*"""
import os; from makebank import *; from scipy.signal import butter,sosfilt
here=os.path.dirname(os.path.abspath(__file__)); rng=np.random.default_rng(5); b=Bank(); hz=lambda m:440*2**((m-69)/12)
def flt(x,lo=None,hi=None,o=2): return sosfilt(butter(o,[lo,hi] if lo and hi else (lo or hi),'band' if lo and hi else 'high' if lo else 'low',fs=SR,output='sos'),x)
def voice(f,n,formants,tilt=1.0,ph0=0):                                 # harmonics through the resonances of a mouth; f may move
    f=np.full(n,f) if np.ndim(f)==0 else f; p=2*np.pi*np.cumsum(f)/SR+ph0; y=np.zeros(n); top=int(9000/f.max())
    for k in range(1,max(2,top)+1):
        fk=k*f; a=sum(g/(1+((fk-c)/w)**2) for c,w,g in formants); y+=a/k**tilt*np.sin(k*p+k*k*.3)
    return y
def loop(fn,m,L=2.0,vib=5.5,depth=.010):                                # whole numbers of periods and of vibrato waves: repeats without a seam
    n=int(L*SR); t=np.arange(n)/SR; f0=round(hz(m)*L)/L; v=round(vib*L)/L; return fn(f0*(1+depth*np.sin(2*np.pi*v*t)),n)
b.inst('kzo',vol=.42,pan=0,send=.18,att=.02,rel=.07,bright=12000)
for m in (50,56,62,68,74,80):
    def k(f,n):
        y=voice(f,n,((420,160,1),(1150,260,.7),(2700,700,.45)),.75); y/=abs(y).max(); buzz=np.tanh(5*(y+.25))-np.tanh(1.25); y=.45*y+.8*buzz; Y=np.fft.rfft(y); fr=np.fft.rfftfreq(n,1/SR); Y*=(fr>150)*(1+1.6*np.exp(-((fr-1500)/600)**2)+1.0*np.exp(-((fr-3400)/900)**2))/(1+(fr/5200)**4); return np.fft.irfft(Y,n)
    b.wave(loop(k,m,depth=.013),m)
b.inst('hum',vol=.5,pan=0,send=.2,att=.05,rel=.12,bright=6000)
for m in (40,46,52,58,64): b.wave(loop(lambda f,n: voice(f,n,((230,130,1),(900,300,.10),(2300,400,.03)),1.1),m,depth=.008),m)
b.inst('bom',vol=.8,pan=0,send=.12,att=.001,rel=.08,bright=9000)
for m in (31,37,43,49):
    n=int(.5*SR); t=np.arange(n)/SR; f=hz(m)*(1+.35*np.exp(-t/.018)); y=voice(f,n,((330,140,1),(800,220,.5),(2400,400,.06)),.9); y=y/abs(y).max()*np.minimum(1,t/.006)*np.exp(-t/.17)+.35*flt(rng.standard_normal(n),90,500)*np.exp(-t/.02); b.add(fade(y,.12),m)
b.inst('whi',vol=.30,pan=0,send=.3,att=.05,rel=.09,bright=14000)
for m in (72,80,88):
    def w(f,n): p=2*np.pi*np.cumsum(f)/SR; Y=np.fft.rfft(rng.standard_normal(n)); fr=np.fft.rfftfreq(n,1/SR); Y*=np.exp(-((fr-f.mean())/(f.mean()*.16))**2); a=np.fft.irfft(Y,n); return np.sin(p)+.05*np.sin(2*p)+.10*a/abs(a).max()
    b.wave(loop(w,m,depth=.012),m)
b.inst('tsk',vol=.75,pan=0,send=.2,att=.0005,rel=.05,bright=16000)        # c4 tock, d4 tick, e4 ts, f4 k (tongue and teeth)
for note,(f,q,noise) in {60:(820,.013,.15),62:(1350,.010,.15)}.items():
    n=int(.16*SR); t=np.arange(n)/SR; y=np.sin(2*np.pi*f*t*(1+.25*np.exp(-t/.01)))*np.exp(-t/q)+.5*np.sin(2*np.pi*f*2.3*t)*np.exp(-t/(q*.5))+noise*rng.standard_normal(n)*np.exp(-t/.003); b.add(fade(y,.05),note)
n=int(.13*SR); t=np.arange(n)/SR; b.add(fade(flt(rng.standard_normal(n),4200,11000)*np.minimum(1,t/.004)*np.exp(-t/.028),.05),64)
n=int(.12*SR); t=np.arange(n)/SR; b.add(fade(flt(rng.standard_normal(n),900,3800)*np.exp(-t/.012),.05),65)
b.inst('boing',vol=.6,pan=0,send=.2,att=.001,rel=.2,bright=12000)
for m in (43,50):
    n=int(1.1*SR); t=np.arange(n)/SR; c=700+900*np.sin(2*np.pi*7*t*np.exp(-t/2)); f=np.full(n,hz(m)); p=2*np.pi*np.cumsum(f)/SR; y=sum(np.sin(k*p)*(.12+np.exp(-((k*hz(m)-c)/220)**2))/k**.3 for k in range(1,int(5000/hz(m)))); b.add(fade(y*np.exp(-t/.45),.3),m)
b.inst('swan',vol=.5,pan=0,send=.25,att=.005,rel=.05,bright=14000)         # slide whistle: c4 up, d4 down
for note,s in ((60,1),(62,-1)):
    n=int(.62*SR); t=np.arange(n)/SR; u=t/t[-1]; u=u if s>0 else 1-u; f=620*2**(1.5*u**1.2); y=np.sin(2*np.pi*np.cumsum(f*(1+.012*np.sin(2*np.pi*7*t)))/SR)+.03*rng.standard_normal(n); b.add(fade(y*np.minimum(1,t/.02),.06),note)
b.write(here+'/../banks/scherz',4,'Scherz bank: kazoo, humming, mouth bass, tongue clicks, whistling, jew\'s harp, slide whistle. Computed for this library')
