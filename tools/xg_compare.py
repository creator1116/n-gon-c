# turn 477: the C's experiment grid (NGON_XG_DUMP) against Chrome 153's layout (probe.py): card border tops and every text row
import json, sys, math
ch=json.load(open(sys.argv[1]))['cards']; c=[l.split(' |')[0].split() for l in open(sys.argv[2])]; D=[l.split(' |',1)[1].strip() if ' |' in l else '' for l in open(sys.argv[2])]
Rn=lambda v: math.floor(v+.5)
assert len(ch)==len(c), (len(ch),len(c))
bad_top=bad_t=bad_l=nl=0; ex=[]
for k,(a,b) in enumerate(zip(ch,c)):
    top=float(b[2]); t=int(b[3]); lines=[int(v) for v in b[4:]]
    if abs(top-a['ct'][1])>1e-9: bad_top+=1; ex.append(('top',a['id'],a['ct'][1],top))
    if Rn(a['title'])!=t: bad_t+=1; ex.append(('title',a['id'],a['title'],t))
    cl=[Rn(v) for v in a['lines']]
    nl+=len(cl)
    if cl!=lines: bad_l+=1; ex.append(('lines',a['id'],cl,lines,D[k][:160]))
print(f'{len(ch)} cards: border tops {len(ch)-bad_top} exact, title rows {len(ch)-bad_t}, description rows {len(ch)-bad_l} cards ({nl} lines)')
for e in ex[:40]: print(e)
