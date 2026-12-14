# turn 479: the C's pause LEFT column (NGON_PGL_DUMP) against Chrome 153 (pgl_chrome_probe.py): header, every details module, every row, the cards
import json, sys, math
Rn=lambda v: math.floor(v+.5)
ch=json.load(open(sys.argv[1])); L=[l.rstrip('\n') for l in open(sys.argv[2])]
ok=tot=0; ex=[]
def eq(name,a,b,exact=False):
    global ok,tot; tot+=1
    good = abs(a-b)<1e-9 if exact else Rn(a)==b
    ok+=good
    if not good: ex.append((name,a,b))
h=L[0].split(); hd=ch['header']
eq('header height',ch['mods'][0][3],float(h[1]),True); eq('PAUSED row',hd['base'][0],int(h[2])); eq('button top',hd['button'][1],float(h[3]),True); eq('button row',hd['base'][2],int(h[4]))
for k in range(2): eq(f'checkbox {k} top',hd['boxes'][k][1],float(h[5+2*k]),True); eq(f'label {k} row',hd['base'][3+k],int(h[6+2*k]))
D=[l.split() for l in L[1:] if l.startswith('D')]
ORD={'simulation-variables-details':'0','difficulty-parameters-details':'1','constraints-details':'3','console-log-details':'2'}
cd=[d for d in ch['details']]
assert len(D)==len(cd),(len(D),len(cd))
for d,c in zip(D,cd):
    n=c['id'][:10]; assert ORD[c['id']]==d[1]
    eq(n+' top',c['details'][1],float(d[2]),True); eq(n+' summary row',c['sbase'],int(d[3]))
    if c['box']:
        eq(n+' box top',c['box'][1],float(d[4]),True); eq(n+' box height',c['box'][3],float(d[5]),True)
        rows=[int(v) for v in d[6:]]; cl=[Rn(v) for v in c['lines']]
        tot+=1; ok+= rows==cl
        if rows!=cl: ex.append((n+' rows',cl,rows))
C=[l.split(' |')[0].split() for l in L if l.startswith('C ')]
assert len(C)==len(ch['cards'])
for c,a in zip(C,ch['cards']):
    eq(a['t'][:12]+' top',a['ct'][1],float(c[3]),True); eq(a['t'][:12]+' title',a['title'],int(c[4]))
    rows=[int(v) for v in c[5:]]; cl=[Rn(v) for v in a['lines']]; tot+=1; ok+=rows==cl
    if rows!=cl: ex.append(('card rows',cl,rows))
print(f'{ok} of {tot} equal'); [print(e) for e in ex[:12]]
