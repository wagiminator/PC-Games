"""Renders the music to wav for listening and measuring: render_music.py <folder with .orc> [names]"""
import subprocess,sys,os
import numpy as np, wave
G=os.environ.get('SOUNDGEN','gen'); D=sys.argv[1]; want=sys.argv[2:]
TARGET=dict(lead=-20,deco=-24.5,drum=-25.5,bass=-22.5,box=-22.5)
def act(x):
    n=9600; e=np.array([(x[i:i+n]**2).mean() for i in range(0,len(x)-n,n)])/32768**2; e=e[e>max(1e-6,e.max()*.01)]; return 10*np.log10(e.mean()+1e-9) if len(e) else -90
GA={}
LAY=('lead','deco','drum','bass','box')
def gen(a,b,s):
    o=subprocess.run([G,a,b,str(s)],capture_output=True,text=True); t=(o.stdout+o.stderr)
    for l in t.splitlines():
        if any(w in l.lower() for w in ('err','unknown','warn','not found')): print(a,l)
def load(f):
    w=wave.open(f); x=np.frombuffer(w.readframes(w.getnframes()),np.int16).astype(np.float32).reshape(-1,w.getnchannels()); return x,w.getframerate()
def save(f,x,r):
    w=wave.open(f,'w'); w.setnchannels(x.shape[1]); w.setsampwidth(2); w.setframerate(r); w.writeframes(np.clip(x,-32767,32767).astype(np.int16).tobytes()); w.close()
def one(r):
    b,m,n=open(f'{D}/{r}.cho').readline().split(); L=float(n)*60/float(b); X={}
    for l in LAY: gen(f'{D}/{r}_{l}.orc',f'{D}/{r}.{l}.wav',L); X[l],rate=load(f'{D}/{r}.{l}.wav')
    k=min(len(x) for x in X.values()); lev={l:act(x) for l,x in X.items()}; old={l:float(next(q.split()[1] for q in open(f'{D}/{r}_{l}.orc') if q.startswith('gain '))) for l in LAY}; ga={l:round(float(old[l])*10**((TARGET[l]-lev[l])/20).item(),2) for l in LAY}
    s=sum(x[:k] for l,x in X.items() if l!='box'); peak=20*np.log10(np.abs(s).max()/32768); save(f'{D}/_{r}.wav',s,rate); save(f'{D}/_{r}_end.wav',X['bass'][:k]*.7+X['box'][:k],rate); [os.remove(f'{D}/{r}.{l}.wav') for l in LAY]; print(r,f'{L:.0f} s, peak {peak:.1f} dB',{l:round(float(v),1) for l,v in lev.items()},flush=True); return r,ga
import glob; from concurrent.futures import ThreadPoolExecutor
NAMES=sorted(os.path.basename(f)[:-4] for f in glob.glob(D+'/*.cho'))
GA=dict(ThreadPoolExecutor(os.cpu_count()).map(one,[r for r in NAMES if not want or r in want]))
print('GAIN='+repr(GA).replace(' ',''))
for s,L in dict(title=130,clock=41,j_won=14,j_over=12,j_go=8,j_life=6,j_bye=18,finale=155).items():
    if (not want or s in want) and os.path.exists(f'{D}/{s}.orc'): gen(f'{D}/{s}.orc',f'{D}/_{s}.wav',L)
