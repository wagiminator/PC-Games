"""The sounds: some from the collection of effects, the rest computed here. make_sfx.py COLLECTION"""
import os,subprocess,sys,numpy as np
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); O=R+'/data/sfx/'; os.makedirs(O,exist_ok=True); DB=sys.argv[1]; SR=44100; rng=np.random.default_rng(5)
TAKE=dict(tick='Oberflaeche_Menue/garden-siege_tick',button='Oberflaeche_Menue/garden-siege_click',page='Gegenstaende/low-end_page',yawn1='Menschen/not-tired_yawn1',yawn2='Menschen/not-tired_yawn2',yawn_long='Menschen/not-tired_yawn_long',horn='Alarm_Signale/sunset-highway_horn',
  slurp='Komisches/pearl-panic_slurp',pop='Komisches/not-tired_plop',boing='Komisches/bedside-manor_boing',door='Gegenstaende/traps-manners_door',cheer='Menschen/sunset-highway_cheer',crowd='Menschen/low-end_crowd',clink='Gegenstaende/geoscope_clink',hug='Sammeln_Belohnung/not-tired_hug',giggle='Menschen/not-tired_giggle',
  crow='Tiere_Monster/the-late-porter_rooster',vacuum='Technik_Motoren/nothing-on-tonight_vacuum',blowout='Komisches/traps-manners_party',trapdoor='Gegenstaende/the-late-porter_trapdoor',gift='Gegenstaende/nothing-on-tonight_paper',clank='Treffer_Aufprall/feather-frenzy_clank',rust='Gegenstaende/cold-bearing_creak2',bat='Bewegung_Schritte/crane-dance_flap',still='Natur_Wetter/garden-siege_freeze')
def ogg(name,x,peak=.8):
    x=np.asarray(x,np.float64); x=x/max(1e-9,np.abs(x).max())*peak; p=subprocess.Popen(['ffmpeg','-v','error','-y','-f','f32le','-ar',str(SR),'-ac','1','-i','-','-c:a','libvorbis','-q:a','4',O+name+'.ogg'],stdin=subprocess.PIPE); p.communicate(x.astype(np.float32).tobytes())
def load(f,*a): return np.frombuffer(subprocess.run(['ffmpeg','-v','error',*a,'-i',f,'-ac','1','-ar',str(SR),'-f','f32le','-'],capture_output=True).stdout,np.float32).astype(np.float64)
for n,i in TAKE.items():
    f=next(f'{DB}/{i}.{e}' for e in ('ogg','wav','mp3') if os.path.exists(f'{DB}/{i}.{e}')); x=load(f); k=0 if n=='crowd' else np.nonzero(np.abs(x)>.01*np.abs(x).max())[0][0]; ogg(n,x[k:])
def t(s): return np.arange(int(s*SR))/SR
def env(s,a=.003,d=5): q=t(s); return np.minimum(q/a,1)*np.exp(-d*q)
def nz(s): return rng.standard_normal(int(s*SR))
def band(x,lo,hi): X=np.fft.rfft(x); f=np.fft.rfftfreq(len(x),1/SR); X*=1/(1+(lo/np.maximum(f,1))**4)*1/(1+(f/hi)**4); return np.fft.irfft(X,len(x))
def sweep(f): return np.sin(2*np.pi*np.cumsum(f)/SR)
def put(L,parts):
    x=np.zeros(int(L*SR))
    for a,p in parts: i=int(a*SR); p=p[:len(x)-i]; x[i:i+len(p)]+=p
    return x
def pipe(f,s,chiff=.5,vib=0,rough=0):                            # a small wooden pipe
    q=t(s); w=np.full(len(q),float(f))*(1+.006*vib*np.sin(2*np.pi*5.5*q))*(1+rough*band(nz(s),2,30)*3) if np.isscalar(f) else f; e=np.minimum(1,q/.03)*np.minimum(1,(s-q)/.06); return (sweep(w)+.18*sweep(2*w)+.14*sweep(3*w)+.05*sweep(5*w)+chiff*band(nz(s),900,5000)*(.10+.5*np.exp(-50*q)))*e
ogg('cuckoo',put(2.0,[(0,band(nz(.03),800,6000)*env(.03,.001,120)*1.2),(.08,pipe(783.99,.28)),(.46,pipe(622.25,.5)),(1.02,pipe(783.99,.28)),(1.40,pipe(622.25,.56))]),.85)                                            # the little door, and twice cuckoo
q=t(1.1); ogg('clockwork',put(1.1,[(i*.055,band(nz(.02),1500,8000)*env(.02,.0005,260)*(.5+.5*(i%2))) for i in range(18)])+.12*sweep(900+400*q)*env(1.1,.1,1),.45)
q=t(.24); ogg('recorder1',pipe(932*(1+.06*np.sin(2*np.pi*9*t(.5))*(t(.5)>.12)+.5*(t(.5)>.34)),.5,1.1),.62); ogg('recorder2',put(.62,[(0,pipe(740,.2,1,rough=.02)),(.19,pipe(1479*(1+.03*np.sin(2*np.pi*23*t(.4))),.4,1.2))]),.62); ogg('recorder3',put(.7,[(0,pipe(587*2**(t(.3)/.3*.9),.3,1)),(.28,pipe(1046*(1-.10*t(.4)/.4),.4,1.2))]),.62)   # three ways to miss a note
ogg('slide',put(.3,[(0,band(nz(.03),700,5000)*env(.03,.0006,130)*1.3),(.05,band(nz(.05),300,1800)*env(.05,.004,60)*.6),(.11,band(nz(.03),900,6500)*env(.03,.0006,150)),(.11,sweep(170-50*t(.1)/.1)*env(.1,.002,40)*.6)]),.6)    # clack, clack: the next picture
ogg('hit',put(.16,[(0,band(nz(.05),500,3200)*env(.05,.001,90)),(0,sweep(420-200*t(.12)/.12)*env(.12,.002,38)*.5)]),.5)
q=t(1.25); f=70+95*np.minimum(1,q/.25)-60*np.maximum(0,q-.8); mot=sum(np.sin(2*np.pi*k*np.cumsum(f)/SR+k)/k for k in range(1,14)); ogg('blower',(band(nz(1.25),350,3800)*np.minimum(1,q/.16)*1.3+mot*.45)*np.minimum(1,q/.05)*np.minimum(1,np.maximum(0,(1.25-q)/.4)),.7)
ogg('sprinkler',put(.62,[(i*.095,band(nz(.1),2200,9000)*env(.1,.006,34)*(1 if i<5 else .7)) for i in range(6)]),.45)
q=t(.6); ogg('pour',(band(nz(.6),500,2600)*.5+sum(sweep(f+60*q/.6)*np.maximum(0,np.sin(2*np.pi*r*q+r))**6*.5 for f,r in ((520,9),(700,13),(880,11),(1120,17))))*np.minimum(1,q/.05)*np.minimum(1,(.6-q)/.1),.5)
ogg('cup',put(.6,[(0,sum(np.sin(2*np.pi*f*t(.5))*env(.5,.0008,d)*a for f,d,a in ((2093,13,1),(3322,18,.5),(5274,26,.3)))),(.09,sum(np.sin(2*np.pi*f*t(.45))*env(.45,.0008,d)*a for f,d,a in ((2637,12,.8),(4186,20,.4))))]),.5)
ogg('place',put(.3,[(0,sweep(95+90*np.exp(-40*t(.2)))*env(.2,.002,20)),(0,band(nz(.06),300,2200)*env(.06,.001,60)*.7),(.06,band(nz(.05),2000,7000)*env(.05,.004,60)*.15)]),.75)
q=t(.3); ogg('no',put(.3,[(0,sweep(np.full(int(.12*SR),233.))*env(.12,.004,10)),(.13,sweep(np.full(int(.16*SR),185.))*env(.16,.004,9))])+0,.5)
q=t(2.3); w=np.abs(q-1.05); f=np.where(q<1.05,105,88)*(1+0*q); f=88+17/(1+np.exp((q-1.05)*9)); mot=sum(np.sin(2*np.pi*k*np.cumsum(f)/SR+k*k)/k**.9 for k in range(1,18)); ogg('taxi',(band(mot,80,1800)*.9+band(nz(2.3),150,1400)*.8)*np.exp(-(w/.62)**2),.8)
q=t(.9); ogg('phone',put(.9,[(i*.13,(np.sin(2*np.pi*f*t(.3))+.3*np.sin(2*np.pi*2*f*t(.3)))*env(.3,.003,12)) for i,f in enumerate((1318.5,1568,1174.7,1568,2093))]),.4)
q=t(.9); ogg('snooze',sweep(880*2**(-1.4*q/.9)+40*np.sin(2*np.pi*7*q))*np.minimum(1,q/.02)*(1-q/.9)**.7+.3*sweep(440*2**(-1.4*q/.9))*(1-q/.9),.5)
ogg('munch',put(.42,[(a,band(nz(.07),500,3000)*env(.07,.006,48)) for a in (0,.12,.25)]),.45)
def pluck(f,s): n=int(SR/f); b=rng.uniform(-1,1,n); y=np.zeros(int(s*SR)); y[:n]=b; 
def string(f,s):
    n=int(SR/f); y=np.zeros(int(s*SR)); y[:n]=band(rng.uniform(-1,1,n),80,3500)
    for i in range(n,len(y),n): k=min(n,len(y)-i); p=y[i-n:i]; y[i:i+k]=(.996*.5*(p+np.roll(p,1)))[:k]
    return y*env(s,.001,1.4)
ogg('strum',put(1.5,[(i*.022,string(f,1.4)) for i,f in enumerate((98,146.8,196,246.9,293.7,392))]),.6)
ogg('wave',put(1.0,[(i*.10,(np.sin(2*np.pi*f*t(.5))+.35*np.sin(2*np.pi*2*f*t(.5)))*env(.5,.003,7)) for i,f in enumerate((392,523.3,659.3,523.3,784))]),.5)
ogg('jacket',put(.8,[(0,sweep(660+440*t(.16)/.16)*env(.16,.005,8)),(.2,sweep(660+440*t(.16)/.16)*env(.16,.005,8)),(.4,sweep(660+660*t(.25)/.25)*env(.25,.005,6))]),.45)
ogg('split',put(.9,[(0,band(nz(.25),600,7000)*env(.25,.003,14)),(.05,sweep(300+500*t(.3)/.3)*env(.3,.01,8)*.6),(.32,sweep(1200-800*t(.4)/.4)*env(.4,.01,8)*.5)]),.6)
ogg('poof',band(nz(.4),300,2600)*env(.4,.01,14)+.3*sweep(240-120*t(.4)/.4)*env(.4,.01,12),.5)
# for the later parties: rockets, a dog, a gramophone that is stopped, a clock that runs backwards, and a vanishing trick
q=t(.62); ogg('rocket',(band(nz(.62),900,7000)*.5+sweep(900+1500*(q/.62)**1.4+30*np.sin(2*np.pi*31*q))*.35)*np.minimum(1,q/.02)*np.minimum(1,(.62-q)/.2),.5)
ogg('bang',put(1.1,[(0,band(nz(.5),60,2600)*env(.5,.001,13)*1.5),(0,sweep(150*np.exp(-9*t(.5))+45)*env(.5,.001,9))]+[(.12+.035*i+.02*rng.random(),band(nz(.05),2500,9000)*env(.05,.0008,120)*(.5-.02*i)) for i in range(22)]),.7)
def woof(f,s): q=t(s); w=sweep(f*(1+.55*np.sin(np.pi*np.minimum(1,q/s*1.15)))*(1+.03*band(nz(s),10,60)*3)); w=np.tanh(3*w+1.2*sweep(f*.5*np.ones(len(q)))); return (band(w,350,1500)*1.3+band(nz(s),500,2600)*.35)*np.minimum(1,q/.012)*np.minimum(1,(s-q)/.06)
ogg('bark',put(.95,[(0,woof(230,.15)),(.24,woof(265,.14)),(.52,woof(205,.2))]),.6)
q=t(.55); ogg('scratch',put(.75,[(0,band(nz(.55),500,6000)*(.3+.7*np.abs(np.sin(2*np.pi*(9*q-6*q*q))))*np.minimum(1,(.55-q)/.1)+.7*np.tanh(2*sweep(700*np.exp(-4*q)+90*np.sin(2*np.pi*7*q)+70))*np.minimum(1,(.55-q)/.1))]),.55)
q=t(1.2); ogg('rewind',put(1.35,[(a,band(nz(.02),1200,8000)*env(.02,.0005,240)*(.9 if i%2 else .6)) for i,a in enumerate(np.cumsum(np.linspace(.13,.035,15))-.1)]+[(0,.22*sweep(1300-900*q/1.2+25*np.sin(2*np.pi*12*q))*np.minimum(1,q/.1)*np.minimum(1,(1.2-q)/.2))]),.5)
ogg('magic',put(1.1,[(i*.045,(np.sin(2*np.pi*f*t(.6))+.3*np.sin(2*np.pi*3.01*f*t(.6)))*env(.6,.001,9)) for i,f in enumerate((523.3,659.3,784,987.8,1174.7,1318.5,1568,1975.5,2349.3))]+[(.1,band(nz(.6),3000,9000)*env(.6,.2,5)*.12)]),.45)
# a night without guests: crickets, without end
L=6.0; q=t(L); x=np.zeros(len(q))
for f,r,ph,a in ((4300,3,0,1),(4650,2.5,.4,.6),(3900,3.5,.7,.5)): r=round(r*L)/L; u=(q*r+ph)%1; x+=a*np.sin(2*np.pi*round(f*L)/L*q)*np.where(u<.34,np.sin(np.pi*u/.34)**2*(.5+.5*np.sin(2*np.pi*round(38*L)/L*q)),0)
ogg('crickets',x+.02*np.fft.irfft(np.fft.rfft(rng.standard_normal(len(q)))*(1/(1+(np.fft.rfftfreq(len(q),1/SR)/300)**2)),len(q)),.3)
print(len(os.listdir(O)),'sounds')
