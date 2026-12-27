#!/usr/bin/env python3
"""Tudo bem?: writes the verb tables data/text/verben.txt and data/text/en/verben.txt.
Regular forms follow the rules of -ar, -er and -ir including the changes of spelling; what is irregular stands below.
The sentences with a gap (lines "gap") are written by hand in tools/verb_gaps.txt."""
import os, re
HERE = os.path.dirname(os.path.abspath(__file__)); OUT = HERE + '/../data/text/'
# infinitive | German | English ; ! = only "it" (rain, happen), * = first page of the list
LIST = '''
*ser | sein (dauerhaft) | to be (lasting)
*estar | sein (gerade, irgendwo) | to be (right now, somewhere)
*ter | haben | to have
*ir | gehen, fahren | to go
*fazer | machen, tun | to do, to make
*querer | wollen, mögen | to want
*poder | können, dürfen | can, may
*vir | kommen | to come
*ver | sehen | to see
*dizer | sagen | to say
*saber | wissen, können | to know (facts), to know how
*dar | geben | to give
*pôr | setzen, stellen, legen | to put
*trazer | bringen, mitbringen | to bring
*ler | lesen | to read
*sair | hinausgehen, losfahren | to go out, to leave
!haver | geben (es gibt) | there to be
abaixar | sich ducken, senken | to duck, to lower
abraçar | umarmen | to hug
abrir | öffnen | to open
acabar | enden, alle sein | to end, to run out
achar | finden, glauben | to find, to think
!acontecer | geschehen, passieren | to happen
acordar | aufwachen, wecken | to wake up
acreditar | glauben | to believe
adorar | lieben, sehr mögen | to love, to like a lot
ajudar | helfen | to help
almoçar | zu Mittag essen | to have lunch
andar | gehen, laufen | to walk
anotar | aufschreiben | to write down
apagar | löschen, ausmachen | to put out, to switch off
aprender | lernen | to learn
beber | trinken | to drink
brilhar | leuchten, glänzen | to shine
buscar | holen, suchen | to fetch, to look for
caber | hineinpassen | to fit in
caçar | jagen | to hunt
*cair | fallen | to fall
cantar | singen | to sing
chamar | rufen, nennen | to call
chegar | ankommen | to arrive
chorar | weinen | to cry
!chover | regnen | to rain
colocar | stellen, legen, hineingeben | to put, to add
comer | essen | to eat
começar | anfangen | to begin
comprar | kaufen | to buy
conhecer | kennen, kennenlernen | to know, to meet
consertar | reparieren | to repair
continuar | weitermachen, weitergehen | to go on
convidar | einladen | to invite
correr | rennen | to run
cortar | schneiden | to cut
costurar | nähen | to sew
cozinhar | kochen | to cook
cuidar | aufpassen, sich kümmern | to look after
custar | kosten | to cost
dançar | tanzen | to dance
deixar | lassen, zurücklassen | to let, to leave
depender | abhängen, darauf ankommen | to depend
derreter | schmelzen | to melt
descansar | sich ausruhen | to rest
*dormir | schlafen | to sleep
encontrar | treffen, finden | to meet, to find
ensinar | lehren, beibringen | to teach
entender | verstehen | to understand
entrar | hereinkommen, eintreten | to come in, to enter
esconder | verstecken | to hide
escrever | schreiben | to write
!escurecer | dunkel werden | to get dark
escutar | zuhören | to listen
espalhar | verbreiten, verteilen | to spread
esperar | warten, hoffen | to wait, to hope
esquecer | vergessen | to forget
esquentar | erhitzen, aufwärmen | to heat up
falar | sprechen | to speak
faltar | fehlen | to be missing
ficar | bleiben, werden | to stay, to become
fugir | weglaufen, fliehen | to run away
girar | drehen | to turn, to spin
gostar | mögen | to like
guardar | aufbewahren, behalten | to keep
jogar | spielen (Spiele) | to play (games)
lavar | waschen, spülen | to wash
lembrar | sich erinnern | to remember
levantar | aufstehen, heben | to get up, to lift
levar | mitnehmen, dauern | to take along, to last
mexer | rühren, bewegen | to stir, to move
misturar | mischen | to mix
morar | wohnen | to live (somewhere)
morder | beißen | to bite
morrer | sterben | to die
mostrar | zeigen | to show
mudar | ändern, umziehen | to change, to move
nadar | schwimmen | to swim
namorar | zusammen sein (als Paar) | to date
olhar | schauen, ansehen | to look
pagar | bezahlen | to pay
parar | anhalten, aufhören | to stop
parecer | scheinen, aussehen wie | to seem, to look like
partir | fortgehen, abreisen | to leave, to depart
passar | vorbeigehen, verbringen | to pass, to spend (time)
*pedir | bitten, bestellen | to ask for, to order
pegar | nehmen, greifen | to take, to grab
pensar | denken | to think
*perder | verlieren, verpassen | to lose, to miss
perguntar | fragen | to ask
pescar | fischen, angeln | to fish
pisar | treten | to step
precisar | brauchen | to need
prestar | leihen, taugen (prestar atenção: aufpassen) | to lend, to be of use (prestar atenção: to pay attention)
procurar | suchen | to look for
provar | probieren, beweisen | to try, to taste, to prove
pular | springen | to jump
quebrar | zerbrechen, kaputtgehen | to break
rimar | sich reimen | to rhyme
sambar | Samba tanzen | to dance samba
*seguir | folgen, weitergehen | to follow, to go on
segurar | festhalten | to hold on to
sentar | sich setzen | to sit down
*sentir | fühlen | to feel
significar | bedeuten | to mean
soprar | wehen, pusten | to blow
*subir | hinaufsteigen, einsteigen | to go up, to climb
sumir | verschwinden | to disappear
tentar | versuchen | to try
terminar | beenden, enden | to finish
tirar | herausziehen, wegnehmen | to take out, to take off
tocar | spielen (Musik), berühren | to play (music), to touch
tomar | nehmen, trinken | to take, to drink
topar | mitmachen, einverstanden sein | to be up for it
trabalhar | arbeiten | to work
trocar | tauschen, wechseln | to swap, to change
valer | wert sein, gelten | to be worth, to count
viajar | reisen | to travel
virar | abbiegen, umdrehen, werden | to turn, to become
visitar | besuchen | to visit
viver | leben | to live
voar | fliegen | to fly
voltar | zurückkehren | to come back
'''
# infinitive: present / past / used to, for eu, você, nós, vocês ; gerund. "-" = regular
IRR = {
 'ser': 'sou é somos são / fui foi fomos foram / era era éramos eram / -',
 'estar': 'estou está estamos estão / estive esteve estivemos estiveram / - / -',
 'ter': 'tenho tem temos têm / tive teve tivemos tiveram / tinha tinha tínhamos tinham / -',
 'ir': 'vou vai vamos vão / fui foi fomos foram / ia ia íamos iam / indo',
 'fazer': 'faço faz fazemos fazem / fiz fez fizemos fizeram / - / -',
 'querer': 'quero quer queremos querem / quis quis quisemos quiseram / - / -',
 'poder': 'posso pode podemos podem / pude pôde pudemos puderam / - / -',
 'vir': 'venho vem vimos vêm / vim veio viemos vieram / vinha vinha vínhamos vinham / vindo',
 'ver': 'vejo vê vemos veem / vi viu vimos viram / - / -',
 'dizer': 'digo diz dizemos dizem / disse disse dissemos disseram / - / -',
 'saber': 'sei sabe sabemos sabem / soube soube soubemos souberam / - / -',
 'dar': 'dou dá damos dão / dei deu demos deram / - / -',
 'pôr': 'ponho põe pomos põem / pus pôs pusemos puseram / punha punha púnhamos punham / pondo',
 'trazer': 'trago traz trazemos trazem / trouxe trouxe trouxemos trouxeram / - / -',
 'ler': 'leio lê lemos leem / - / - / -',
 'haver': 'hei há havemos hão / houve houve houvemos houveram / - / -',
 'caber': 'caibo cabe cabemos cabem / coube coube coubemos couberam / - / -',
 'valer': 'valho vale valemos valem / - / - / -',
 'perder': 'perco perde perdemos perdem / - / - / -',
 'pedir': 'peço pede pedimos pedem / - / - / -',
 'dormir': 'durmo dorme dormimos dormem / - / - / -',
 'sentir': 'sinto sente sentimos sentem / - / - / -',
 'seguir': 'sigo segue seguimos seguem / - / - / -',
 'subir': 'subo sobe subimos sobem / - / - / -',
 'sumir': 'sumo some sumimos somem / - / - / -',
 'fugir': 'fujo foge fugimos fogem / - / - / -',
 'sair': 'saio sai saímos saem / saí saiu saímos saíram / saía saía saíamos saíam / -',
 'cair': 'caio cai caímos caem / caí caiu caímos caíram / caía caía caíamos caíam / -',
}
END = {'ar': (['o', 'a', 'amos', 'am'], ['ei', 'ou', 'amos', 'aram'], ['ava', 'ava', 'ávamos', 'avam'], 'ando'),
       'er': (['o', 'e', 'emos', 'em'], ['i', 'eu', 'emos', 'eram'], ['ia', 'ia', 'íamos', 'iam'], 'endo'),
       'ir': (['o', 'e', 'imos', 'em'], ['i', 'iu', 'imos', 'iram'], ['ia', 'ia', 'íamos', 'iam'], 'indo')}
def join(inf, e):
    s = inf[:-2]; k = inf[-2:]
    if k == 'ar' and e[0] in 'eé': s = s[:-1] + 'qu' if s.endswith('c') else s + 'u' if s.endswith('g') else s[:-1] + 'c' if s.endswith('ç') else s     # fiquei, cheguei, comecei
    if k != 'ar' and e[0] in 'oa': s = s[:-1] + 'ç' if s.endswith('c') else s[:-1] + 'j' if s.endswith('g') else s                                      # conheço, fujo
    return s + e
def regular(inf):
    if inf == 'pôr': return None
    a, b, c, g = END[inf[-2:]]; return [[join(inf, e) for e in t] for t in (a, b, c)] + [inf[:-2] + g]
def table(inf):
    r = regular(inf); irr = IRR.get(inf)
    if not irr: return r
    p = [x.strip() for x in irr.split(' / ')]
    return [r[i] if p[i] == '-' else p[i].split() for i in range(3)] + [r[3] if p[3] == '-' else p[3]]
def verbs():
    for l in sorted(LIST.strip().split('\n'), key=lambda l: l[0] != '*'):
        inf, de, en = [x.strip() for x in l.split(' | ')]; flag = inf[0] if inf[0] in '*!' else ''
        yield inf.lstrip('*!'), flag, de, en
if __name__ == '__main__':
    gaps = [l.rstrip('\n') for l in open(HERE + '/verb_gaps.txt', encoding='utf-8') if l.strip() and l[0] != '#'] if os.path.exists(HERE + '/verb_gaps.txt') else []
    for d, col, gcol in (('', 0, 5), ('en/', 1, 6)):
        o = ['# the verb tables, written by tools/make_verbs.py. verb kind | infinitive | meaning | today | yesterday | in the old days (eu, você, nós, vocês) | gerund ; kind: 1 first page, 0 others, 2 only "it"',
             '# gap infinitive | tense 0..2 | person 0..3 | voice | sentence | meaning ; the form stands in [ ]']
        for v in verbs():
            t = table(v[0]); o.append(f'verb {dict([("*", 1), ("", 0), ("!", 2)])[v[1]]} | {v[0]} | {v[2 + col]} | ' + ' | '.join(' '.join(x) for x in t[:3]) + f' | {t[3]}')
        for l in gaps: c = [x.strip() for x in l.split('|')]; o.append('gap ' + ' | '.join(c[:5] + [c[gcol]]))
        open(OUT + d + 'verben.txt', 'w', encoding='utf-8').write('\n'.join(o) + '\n')
    print(len(list(verbs())), 'verbs,', len(gaps), 'sentences')
