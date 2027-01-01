"""Writes long orchestra pieces (.orc) from tunes, chord names and accompaniment patterns. See starhaul_music.py for how it is used.
A tune is text like 'd5:1.5 c5:.5 bb4:1 f4 | c5:3 a4:1' (| separates bars), a harmony like 'Bb F/A Gm Cm7,F7' (one word a bar, a comma shares the bar)."""
import re
PC=dict(c=0,d=2,e=4,f=5,g=7,a=9,b=11); FLAT='c db d eb e f gb g ab a bb b'.split()
QUAL={'':(0,4,7),'m':(0,3,7),'7':(0,4,7,10),'m7':(0,3,7,10),'maj7':(0,4,7,11),'sus4':(0,5,7),'7sus4':(0,5,7,10),'dim':(0,3,6),'dim7':(0,3,6,9),'m7b5':(0,3,6,10),'add9':(0,2,4,7),'6':(0,4,7,9),'m6':(0,3,7,9),'9':(0,2,4,7,10),'madd9':(0,2,3,7),'aug':(0,4,8),'5':(0,7),'7b9':(1,4,7,10)}
def pc(s): return (PC[s[0].lower()]+s.count('#')-s[1:].count('b'))%12
def num(s): m=re.match(r'([a-g])([#b]?)(-?\d)',s); return PC[m[1]]+(m[2]=='#')-(m[2]=='b')+12*(int(m[3])+1)
def nam(m): return f'{FLAT[m%12]}{m//12-1}'
class Chord:
    def __init__(s,t,tr=0):
        m=re.match(r'^([A-G][#b]?)([^/]*)(?:/([A-G][#b]?))?$',t); assert m and m[2] in QUAL,t; s.name=t; s.root=(pc(m[1])+tr)%12; s.iv=QUAL[m[2]]; s.pcs=[(s.root+i)%12 for i in s.iv]; s.bass=(pc(m[3])+tr)%12 if m[3] else s.root
        s.third=next(((s.root+i)%12 for i in s.iv if i in(3,4)),s.pcs[1]); s.fifth=next(((s.root+i)%12 for i in s.iv if i in(6,7,8)),s.root)
def near(p,lo): return lo+(p-lo)%12                              # the lowest note of this pitch class from lo upwards
def fmt(x): return f'{round(x,4):g}'
class Harm:
    """chords with their places, in beats from the start of the section"""
    def __init__(s,text,meter,tr=0):
        s.items=[]; t=0; s.meter=meter
        for w in text.split():
            cs=w.split(','); L=[float(c.split(':')[1]) if ':' in c else meter/len(cs) for c in cs]
            for c,l in zip(cs,L): s.items.append((t,l,Chord(c.split(':')[0],tr))); t+=l
        s.len=t
    def at(s,b):
        for t,l,c in s.items:
            if t<=b<t+l: return c
        return s.items[-1][2]
def tune(text,tr=0):
    o=[]; l=1
    for w in text.replace('|',' ').split():
        n,_,d=w.partition(':'); l=float(d) if d else l; o.append(([num(re.sub(r'[!._]+$','',x))+tr for x in n.split('+')] if n!='r' else None,l,''.join(re.findall(r'[!._]+$',n))))
    return o
class Score:
    def __init__(s,title,head,note=''): s.title=title; s.head=head; s.note=note; s.out=[]; s.tempo=[]; s.t=0; s.marks=[]; s.meter=4; s.warn=[]; s.lane={}; s.bank='orchestra'
    def speed(s,bpm,at=None): s.tempo.append(f'@{fmt(s.t if at is None else at)} {bpm}'); s.bpm=bpm
    def slow(s,beats,to,then=None):                              # slower over the beats before the present place
        s.tempo+= [f'@{fmt(s.t-beats)} {s.bpm}',f'@{fmt(s.t)}~{to}']+([f'@{fmt(s.t)} {then}'] if then else []); s.bpm=then or to
    def mark(s,name,text=''): s.marks.append((s.t,name)); s.out.append(f'\n; ---- {text or name}')
    def say(s,text): s.out.append('; '+text)
    def emit(s,ins,at,dyn,body): s.out.append(f'{ins}: @{fmt(s.t+at)} {dyn} {body}')
    def swell(s,dyn,arc,n):                                       # arc 'mf' : up to it and back again; '<f' or '>p' : one way
        if not arc: return dyn
        return f'{dyn} {arc}:{fmt(n)}' if arc[0] in '<>' else f'{dyn} <{arc}:{fmt(n*.55)} >{dyn}:{fmt(n*.45)}'
    def melody(s,who,text,dyn='mf',arc='',at=0,tr=0,oct=0,lane='',harm=None,touch='_'):
        n=tune(text,tr+12*oct); total=sum(l for _,l,_ in n); w=[]; b=0
        for i,(p,l,f) in enumerate(n):
            if p is None: w.append(f'r:{fmt(l)}')
            else:
                last=i+1==len(n) or n[i+1][0] is None or (l>=s.meter*.75 and i+1<len(n)); g=f or ('' if last else touch); w.append('+'.join(map(nam,p))+g+f':{fmt(l)}')
                if harm:
                    c=harm.at(b+at)
                    if l>=1 and any((x%12) not in c.pcs for x in p):
                        for x in p:
                            if (x-c.root)%12!=2 and any((x-q)%12 in (1,11) for q in c.pcs if (q-c.root)%12 not in (0,2) or (x-q)%12==1): s.warn.append(f'{s.title} beat {s.t+at+b:g} (bar {int(b//s.meter)+1}): {nam(x)} over {c.name}')
            b+=l
            if abs(b/s.meter-round(b/s.meter))<1e-6 and i+1<len(n): w.append('|')
        for q in who.split(','): s.emit(q+(f'/{lane}' if lane else ''),at,s.swell(dyn,arc,total),' '.join(w))
        return total
    # ---- accompaniment; every one gets the harmony of a section, h, and starts at the present place
    def voices(s,h,lo,hi,n,start=None):                          # chords whose voices move as little as possible
        import itertools; prev=start; o=[]
        for t,l,c in h.items:
            best=None
            cand=[m for m in range(lo,hi+1) if m%12 in c.pcs]
            for gap in ((2 if len(c.pcs)>3 else 3),2,1):                  # suspended chords have neighbours, they need the smaller gap
              if best: break
              for v in itertools.combinations(cand,n):
                if v[-1]-v[0]>16 or min((b-a for a,b in zip(v,v[1:])),default=9)<gap: continue
                ps={x%12 for x in v}; miss=(c.third not in ps)*7+(len(c.pcs)>3 and c.pcs[-1] not in ps and n>2)*3+(n>2 and len(ps)<3)*2+9*any(b-a in(1,13) for i,a in enumerate(v) for b in v[i+1:])
                move=sum(abs(a-b) for a,b in zip(v,prev)) if prev else abs(sum(v)/n-(lo+hi)/2)*n*.7
                k=miss+move+.05*abs(sum(v)/n-(lo+hi)/2)*n
                if best is None or k<best[0]: best=(k,v)
            prev=best[1]; o.append((t,l,prev))
        return o
    def held(s,who,v,dyn,arc='',tie=True):                       # v: [(t,l,notes)]; equal notes are tied over
        n=len(v[0][2]); total=v[-1][0]+v[-1][1]; lines=[[] for _ in range(n)]
        for t,l,ns in v:
            for i,m in enumerate(ns):
                if tie and lines[i] and lines[i][-1][0]==m and lines[i][-1][1]+l<=2*s.meter: lines[i][-1][1]+=l
                else: lines[i].append([m,l])
        for i,ln in enumerate(lines): s.emit(f'{who[i%len(who)]}/v{i}',v[0][0],s.swell(dyn,arc,total),' '.join(f'{nam(m)}:{fmt(l)}' for m,l in ln))
    def bass(s,h,dyn='p',arc='',who='cb',lo=28,cello=True,cdyn=None):
        s.held([who],[(t,l,(near(c.bass,lo),)) for t,l,c in h.items],dyn,arc)
        if cello: s.held(['vc'],[(t,l,(near(c.bass,near(c.bass,lo)+7),near(c.fifth if c.fifth!=c.bass else c.root,near(c.bass,near(c.bass,lo)+7)+3))) for t,l,c in h.items],cdyn or dyn,arc)
    def pad(s,h,dyn='p',arc='',who=('vla','vla','vln'),lo=55,hi=74,start=None): v=s.voices(h,lo,hi,len(who),start); s.held(who,v,dyn,arc); return v
    def figure(s,who,h,pat,step,dyn='mp',arc='',lo=41,touch='',lane='',skip=0):
        """broken chords: numbers in pat count chord notes from the bass upwards, '-' is a rest"""
        w=[]
        for t,l,c in h.items:
            if t<skip: w.append(f'r:{fmt(l)}'); continue
            b=near(c.bass,lo); ladder=[b]+[m for m in range(b+5,b+48) if m%12 in c.pcs]; n=int(round(l/step))
            w.append(' '.join(('r' if pat[i%len(pat)]=='-' else nam(ladder[pat[i%len(pat)]])+touch)+f':{fmt(step)}' for i in range(n)))
        s.emit(who+(f'/{lane}' if lane else ''),0,s.swell(dyn,arc,h.len),' | '.join(w))
    def comp(s,h,beats,who=('vlap','vlnp'),dyn='p',lo=55,hi=76,len_=.5,push=0,n=3):   # short chords on the given beats of a bar
        v=s.voices(h,lo,hi,n)
        for i in range(n):
            w=[]; 
            for t,l,ns in v:
                b=0
                for x in beats:
                    if x<l-1e-6: x2=x-push if x==1 else x; w.append(f'@{fmt(s.t+t+x2)} {dyn} {nam(ns[i])}:{fmt(len_)}')
            s.out.append(f'{who[i*len(who)//n]}/c{i}: '+' '.join(w))
    def plucks(s,h,pat,who=('cbp','vcp'),dyn='mp',lo=(33,45)):   # pat: [(beat,'r'|'5'|'o')]
        for q,(w,L) in enumerate(zip(who,lo)):
            o=[]
            for t,l,c in h.items:
                b=near(c.bass,L)
                for x,k in pat:
                    if x<l-1e-6: m=b if k=='r' else b+12 if k=='o' else near(c.fifth,b-5); o.append(f'@{fmt(s.t+t+x)} {dyn} {nam(m)}:.5')
            s.out.append(f'{w}/p{q}: '+' '.join(o))
    def below(s,who,text,h,dyn='mp',arc='',tr=0,oct=0,lane='second',gap=3):   # a second voice under the tune, in chord notes where it rests
        n=tune(text,tr+12*oct); b=0; w=[]
        for p,l,f in n:
            if p is None: w.append(f'r:{fmt(l)}')
            else:
                c=h.at(b); m=p[0]; k=next(x for x in range(m-gap,m-14,-1) if x%12 in c.pcs); w.append(f'{nam(k)}_:{fmt(l)}' if l<s.meter*.75 else f'{nam(k)}:{fmt(l)}')
            b+=l
        for q in who.split(','): s.emit(f'{q}/{lane}',0,s.swell(dyn,arc,b),' '.join(w))
    def hits(s,who,note,beats,dyn='p',l=1): s.out.append(f'{who}/h: '+' '.join(f'@{fmt(s.t+b)} {dyn} {note}:{fmt(l)}' for b in beats))
    def go(s,h): s.t+=h.len if isinstance(h,Harm) else h
    def write(s,path,loop=None,once=False,start=None):
        o=[f'; {s.note}' if s.note else '','title '+s.title,'bank '+s.bank,'tempo '+' '.join(s.tempo),*s.head]
        o+=['once'] if once else [f'loop {fmt((loop or (0,s.t))[0])} {fmt((loop or (0,s.t))[1])}']
        o+=[f'mark {fmt(t)} {n}' for t,n in s.marks]; open(path,'w').write('\n'.join(x for x in o if x)+'\n'+'\n'.join(s.out)+'\n')
        print(f'{path.split("/")[-1]}: {s.t:g} beats, {len(s.out)} lines'); [print('   ?',w) for w in dict.fromkeys(s.warn)]
