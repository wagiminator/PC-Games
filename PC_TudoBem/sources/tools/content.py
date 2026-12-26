"""Reads data/text/*.txt: the same rules as src/content.cpp. Used by check_content.py."""
import os,re
HERE=os.path.dirname(os.path.abspath(__file__)); DIR=HERE+'/../data/text/'
def lines(f):
    for n,l in enumerate(open(DIR+f,encoding='utf-8'),1):
        l=l.rstrip('\n')
        if l.strip() and not l.startswith('#'): yield n,l
def cells(s): return [c.strip() for c in split(s)]
def split(s):                                   # at | outside of {..|..}
    o=[''];d=0
    for ch in s:
        if ch=='{': d+=1
        if ch=='}': d-=1
        if ch=='|' and d==0: o.append('')
        else: o[-1]+=ch
    return o
def g(s,k): return re.sub(r'\{([^|{}]*)\|([^{}]*)\}',lambda m:m.group(k+1),s)      # k 0 masculine, 1 feminine
def shown(s): return s.replace('_',' ')
def tiles(s): return [re.sub(r'^[^\wÀ-ÿ]+|[^\wÀ-ÿ]+$','',w) for w in s.split()]
def scenes():
    out=[];cur=None;note=rep=None
    for st in range(1,9):
        for n,l in lines(f'station{st}.txt'):
            k,_,r=l.partition(' ')
            if k=='scene': c=cells(r); cur=dict(id=c[0],title=c[1],bg=c[2],who=c[3],goal=c[4],station=st,items=[]); out.append(cur); continue
            if k in('station','person','names'): continue
            if k in('ok','opt'):                 # "=": the note and the reply of the line before
                a,_,q=r.partition('||'); c=cells(a)
                if c[4:]==['=']: c[4]=note; q=q or rep
                note,rep=c[4],q; r=' | '.join(c)+(' || '+q.strip() if q else '')
            cur['items'].append((n,k,r))
    return out
def table(f,key): return [cells(l.partition(' ')[2]) for n,l in lines(f) if l.split(' ')[0]==key]
ONES='zero um dois três quatro cinco seis sete oito nove dez onze doze treze quatorze quinze dezesseis dezessete dezoito dezenove'.split(); TENS='- - vinte trinta quarenta cinquenta sessenta setenta oitenta noventa'.split(); HUND='- cento duzentos trezentos quatrocentos quinhentos seiscentos setecentos oitocentos novecentos'.split()
def number(n): return ONES[n] if n<20 else TENS[n//10]+(' e '+ONES[n%10] if n%10 else '')
def sums():
    price={}; o=[]
    for n,l in lines('padaria.txt'):
        k,_,r=l.partition(' '); c=cells(r)
        if k=='ware': price[c[0]]=int(c[4])
        if k=='order' and c[0]=='3': v=c[2].replace(',',' ').split(); o.append(sum(price[a]*int(b) for a,b in zip(v[::2],v[1::2])))
    return sorted(set(o))
def voices():
    """all lines to record: (speaker, text) with speaker lucia ivo bia, m f (the player) and the customers"""
    o=[]
    def add(s,t):
        t=shown(t)
        for k in (0,1):
            if (s,g(t,k)) not in o: o.append((s,g(t,k)))
    for sc in scenes():
        for n,k,r in sc['items']:
            if k in('say','hear','mumble'): add(sc['who'],cells(r)[1])
            if k in('ok','opt'):
                a,_,b=r.partition('||'); c=cells(a); t=shown(c[1])
                for j,s in enumerate('mf'):
                    if (s,g(t,j)) not in o: o.append((s,g(t,j)))
                if b: add(sc['who'],cells(b)[0])
    for n,l in lines('padaria.txt'):
        k,_,r=l.partition(' '); c=cells(r)
        if k=='order': add(c[1],c[3])
        if k in('danke','falsch'): add(c[0],c[1])
    for v in sums():
        for s in 'mf': o.append((s,f'São {number(v)} reais.'))
    for c in table('kueche.txt','task'): add('cida',c[1])
    for c in table('safari.txt','clue'): add('marina',c[2])
    for c in table('woche.txt','plan'): add('taina',c[1])
    for c in table('cordel.txt','verse'): add('severino',verse(c))
    for t in chunks(): add('chico',t)
    for t in ways(): add('neide',t)
    return o
def verse(c): return re.sub(r'\s*/\s*',', ',c[1]).replace(',,',',').replace('.,','.').replace('!”,','!”').replace(':,',':')+' '+c[2]+'.'
def chunks():
    """the numbers on Chico's telephone are put together from these"""
    d=ONES[:10]+['meia']; o=list(d)+ONES[10:20]+TENS[2:]+['e '+x for x in ONES[1:10]]+['cem']+HUND[1:]+['e '+x for x in TENS[2:]]
    h=['É uma hora','É uma']+[('São duas' if i==2 else 'São '+ONES[i]) +(' horas' if q else '') for i in range(2,12) for q in (1,0)]
    return o+h+['É meio-dia','e meia','e quinze','e dez','e vinte','da manhã','da tarde','da noite']
def ways():
    o=[]
    for a in ('','Depois '):
        for d in ('à direita','à esquerda'):
            for n in ('primeira','segunda','terceira'): o.append((a+f'vira {d} na {n} rua.')[0].upper()+(a+f'vira {d} na {n} rua.')[1:])
    return o+['A loja fica do lado direito.','A loja fica do lado esquerdo.','Segue reto.','Vai até o fim da rua.']
def verbs():
    o=[]
    for c in table('trommeln.txt','verb'):
        for f in c[3:7]:
            if f not in o: o.append(f)
    return o
def pairs(): return [cells(l.partition(' ')[2]) for n,l in lines('ohr.txt') if l.startswith('pair')]
def words(): return [cells(l) for n,l in lines('woerter.txt')]
ARTICLE=re.compile(r'^(o|a|os|as|um|uma|eu) ')
def covers(w):
    """the single words that an entry of the notebook stands for: "o filho / a filha" -> filho, filha"""
    o=set()
    for p in w.split(' / '):
        p=re.sub(r'^[^\wÀ-ÿ]+|[^\wÀ-ÿ]+$','',p.lower()); o|={p,ARTICLE.sub('',p)}
    return {p for p in o if ' ' not in p}
def isname(de): return '(Name)' in de or '(Kurzform' in de
def loose():
    """words with a meaning that no entry of the notebook covers: they need a recording of their own for "Meine Wörter" """
    have=set().union(*(covers(w[1]) for w in words()))
    return [c[0] for c in (cells(l) for n,l in lines('glossar.txt')) if c[0].lower() not in have and not isname(c[1])]
