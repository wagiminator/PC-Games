"""The sounds: some from the collection of effects, the dormice from their recording, the rest computed here. make_sfx.py COLLECTION"""
import os,subprocess,sys,numpy as np
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); O=R+'/data/sfx/'; os.makedirs(O,exist_ok=True); DB=sys.argv[1]; SR=44100; rng=np.random.default_rng(11)
TAKE=dict(tick='Oberflaeche_Menue/garden-siege_tick',button='Oberflaeche_Menue/garden-siege_click',land='Bewegung_Schritte/nest-duel_land',gulp='Komisches/garden-siege_gulp',ring='Sammeln_Belohnung/dreamhop_ring',laugh='Menschen/dreamhop_laugh',cheer='Menschen/dreamhop_cheer',thud='Treffer_Aufprall/dreamhop_thud',boing='Komisches/bedside-manor_boing',coin='Sammeln_Belohnung/pearl-panic_coin',
  tramp='Komisches/dreamhop_spring',splash='Natur_Wetter/nest-duel_splash',flush='Gegenstaende/bedside-manor_flush',drum='Gegenstaende/the-late-porter_drum1',gust='Natur_Wetter/nest-duel_gust',crack='Treffer_Aufprall/woolly-wallop_wood_break',whoosh='Bewegung_Schritte/feather-frenzy_whoosh',star='Sammeln_Belohnung/low-end_star',switch='Technik_Motoren/nothing-on-tonight_switch',pop='Komisches/feather-frenzy_pop')
def ogg(name,x,peak=.8):
    x=np.asarray(x,np.float64); x=x/max(1e-9,np.abs(x).max())*peak; p=subprocess.Popen(['ffmpeg','-v','error','-y','-f','f32le','-ar',str(SR),'-ac','1' if x.ndim==1 else '2','-i','-','-c:a','libvorbis','-q:a','4',O+name+'.ogg'],stdin=subprocess.PIPE); p.communicate(x.astype(np.float32).tobytes()); print(f'{name} {len(x)/SR:.2f}',end='  ')
def load(f,*a): return np.frombuffer(subprocess.run(['ffmpeg','-v','error',*a,'-i',f,'-ac','1','-ar',str(SR),'-f','f32le','-'],capture_output=True).stdout,np.float32).astype(np.float64)
for n,i in TAKE.items():
    f=next(f'{DB}/{i}.{e}' for e in ('ogg','wav','mp3') if os.path.exists(f'{DB}/{i}.{e}')); x=load(f); k=np.nonzero(np.abs(x)>.01*np.abs(x).max())[0][0]; ogg(n,x[k:])
for n,a,b in (('yawn_long',.22,3.5),('yawn1',5.1,6.15),('yawn2',7.9,8.9),('giggle',10.7,12.85),('squeak',14.66,15.27),('sigh',16.94,18.1),('hooray',21.0,22.28)):
    x=load(R+'/voice/mice.wav','-ss',str(a),'-t',str(b-a)); m=int(.03*SR); x[:m]*=np.linspace(0,1,m); x[-m:]*=np.linspace(1,0,m); ogg(n,x,.85)
def t(s): return np.arange(int(s*SR))/SR
def env(s,a=.003,d=5): q=t(s); return np.minimum(q/a,1)*np.exp(-d*q)
def nz(s): return rng.standard_normal(int(s*SR))
def band(x,lo,hi): X=np.fft.rfft(x); f=np.fft.rfftfreq(len(x),1/SR); X*=1/(1+(lo/np.maximum(f,1))**4)*1/(1+(f/hi)**4); return np.fft.irfft(X,len(x))
def sweep(f): return np.sin(2*np.pi*np.cumsum(f)/SR)
def put(L,parts):
    x=np.zeros(int(L*SR))
    for a,p in parts: i=int(a*SR); p=p[:len(x)-i]; x[i:i+len(p)]+=p
    return x
q=t(.22); ogg('plop',put(.3,[(0,sweep(330+900*(q/.22)**1.6)*env(.22,.002,16)),(0,band(nz(.02),900,7000)*env(.02,.0005,220)*.5),(.07,sweep(900+900*t(.1)/.1)*env(.1,.004,40)*.3)]),.85)        # a bubble bursts, like a cork
q=t(.26); ogg('jump',sweep(300+420*(q/.26)**.7)*env(.26,.006,13)*(1+.3*np.sin(2*np.pi*2*np.cumsum(300+420*(q/.26)**.7)/SR)),.5)
q=t(.55); ogg('puff',band(nz(.55),250,1700)*np.sin(np.pi*np.minimum(1,q/.55))**1.2*np.exp(-3*q)+.12*sweep(520-240*q/.55)*np.sin(np.pi*q/.55),.55)                                                     # a yawn leaves the mouth as a cloud
q=t(.4); ogg('poof',band(nz(.4),300,2600)*env(.4,.01,14)+.3*sweep(240-120*q/.4)*env(.4,.01,12),.5)
q=t(1.5); w=q/1.5; ogg('giant',(band(nz(1.5),120,900)*1.4*np.sin(np.pi*w)**.8+sweep(520*2**(-1.5*w)*(1+.02*np.sin(2*np.pi*6*q)))*np.sin(np.pi*w)**.7*.6+sweep(780*2**(-1.5*w))*np.sin(np.pi*w)*.25),.85)
q=t(.7); ogg('grow',sweep(250+500*(q/.7)**2+25*np.sin(2*np.pi*11*q))*np.sin(np.pi*q/.7)**.6,.4)                                                                                                       # the snore bubble swells
q=t(1.0); saw=sum(np.sin(2*np.pi*65.4*k*q+k)/k**.8 for k in range(1,26)); ogg('snore',band(saw*(.55+.45*np.sign(np.sin(2*np.pi*27*q)))*1.0+band(nz(1.0),200,1500)*.9*(.5+.5*np.sin(2*np.pi*27*q)),120,1500)*np.sin(np.pi*q/1.0)**1.3,.6)     # breathing in, on c
q=t(.9); f=1046.5*(1+.012*np.sin(2*np.pi*6.5*q)*np.minimum(1,q*4))*(1-.25*np.exp(-26*q)); ogg('whistle',(sweep(f)+.10*sweep(2*f)+.10*band(nz(.9),900,2500))*np.minimum(1,q/.05)*np.minimum(1,(.9-q)/.35),.45)   # and out, c6
ogg('hug',put(1.0,[(i*.07,(np.sin(2*np.pi*f*t(.6))+.35*np.sin(2*np.pi*2*f*t(.6)))*env(.6,.004,7)) for i,f in enumerate((523.3,659.3,784,1046.5,1318.5))]),.6)
ogg('bed',put(.5,[(0,sweep(80+70*np.exp(-30*t(.25)))*env(.25,.002,18)),(.05,band(nz(.2),250,1500)*env(.2,.01,22)*.5),(.12,sweep(620+120*np.sin(2*np.pi*9*t(.2)))*env(.2,.02,16)*.16),(.25,sweep(540+90*np.sin(2*np.pi*8*t(.2)))*env(.2,.02,16)*.10)]),.75)
ogg('wild',put(.8,[(a,sweep(f*(1+.5*t(.14)/.14))*env(.14,.004,12)) for a,f in ((0,500),(.12,640),(.24,820),(.36,1050),(.48,1300))]),.55)                                                             # wide awake again, and how
ogg('letter',put(1.1,[(i*.09,(np.sin(2*np.pi*f*t(.7))+.25*np.sin(2*np.pi*3*f*t(.7)))*env(.7,.003,6)) for i,f in enumerate((784,987.8,1174.7,1568))]),.55)
ogg('dream',put(.6,[(i*.055,np.sin(2*np.pi*f*t(.4))*env(.4,.003,10)) for i,f in enumerate((1046.5,1318.5,1568,2093))]),.5)
ogg('item',put(.7,[(i*.08,(np.sin(2*np.pi*f*t(.45))+.4*np.sin(2*np.pi*2*f*t(.45)))*env(.45,.003,9)) for i,f in enumerate((659.3,830.6,987.8,1318.5))]),.55)
q=t(.9); ogg('caught',sweep(880*2**(-1.4*q/.9)+40*np.sin(2*np.pi*7*q))*np.minimum(1,q/.02)*(1-q/.9)**.7+.3*sweep(440*2**(-1.4*q/.9))*(1-q/.9),.55)
ogg('page',put(.4,[(a,band(nz(.07),1800,9000)*env(.07,.005,45)*g) for a,g in ((0,.7),(.08,1),(.17,.6))]),.5)
ogg('stomp',put(1.0,[(0,sweep(40+60*np.exp(-16*t(1.0)))*env(1.0,.004,4.6)),(0,band(nz(.4),60,500)*env(.4,.002,12)*.6),(.05,sweep(140+50*np.sin(2*np.pi*7*t(.6)))*env(.6,.03,6)*.35)]),.9)
ogg('lamp',put(.3,[(0,band(nz(.02),900,5000)*env(.02,.001,160)*2),(.03,sweep(200-60*t(.2)/.2)*env(.2,.002,22)*.5)]),.6)                                                                          # the light goes out
ogg('step',band(nz(.06),200,1400)*env(.06,.004,70),.35)
ogg('toot',put(1.0,[(a,sum((np.sin(2*np.pi*f*t(d)*(1-.012*np.exp(-20*t(d))))+.3*np.sin(4*np.pi*f*t(d))) for f in (932.3,1174.7,1396.9))*np.minimum(1,t(d)/.03)*np.minimum(1,(d-t(d))/.06)+band(nz(d),1500,6000)*.5*np.minimum(1,(d-t(d))/.06)) for a,d in ((0,.22),(.3,.55))]),.42)                                   # the toy train whistles
ogg('chug',put(.5,[(a,band(nz(.1),300,3000)*env(.1,.006,38)*g) for a,g in ((0,1),(.12,.5),(.25,.8),(.37,.5))]),.3)
ogg('whump',put(.5,[(0,sweep(150-70*t(.3)/.3)*env(.3,.004,16)),(0,band(nz(.4),200,1400)*env(.4,.008,15)*.8)]),.75)                                                                                 # a pillow lands
ogg('trumpet',put(1.3,[(a,sum(np.sin(2*np.pi*f*k*t(d)*(1+.006*np.sin(2*np.pi*6*t(d))))/k**.9 for k in range(1,12))*np.minimum(1,t(d)/.03)*np.minimum(1,(d-t(d))/.08)) for a,d,f in ((0,.18,233.1),(.2,.18,293.7),(.4,.8,349.2))]),.6)
q=t(1.2); ogg('shadow',(sweep(90+60*np.sin(np.pi*q/1.2))+.5*band(nz(1.2),100,700))*np.sin(np.pi*q/1.2)**1.5,.7)
ogg('ray',put(1.2,[(i*.05,np.sin(2*np.pi*f*t(.9))*env(.9,.01,4.5)) for i,f in enumerate((523.3,784,1046.5,1318.5,1568,2093,2637))]),.5)
print()
