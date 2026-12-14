# turn 478: the C's pause right column (NGON_PG_DUMP) against Chrome 153 (pg_chrome_probe.py): the sort box, card border tops, title and line rows
import json, sys, math
Rn=lambda v: math.floor(v+.5)
ch=json.load(open(sys.argv[1])); L=[l.rstrip('\n') for l in open(sys.argv[2])]
s=L[0].split(); ok_s = abs(float(s[1])-ch['sort'][1])<1e-9 and abs(float(s[2])-ch['sort'][3])<1e-9
cards=[l.split(' |')[0].split() for l in L[1:]]
assert len(cards)==len(ch['cards']), (len(cards), len(ch['cards']))
bt=bt_ok=tr=lr=0; ex=[]
for a,c in zip(ch['cards'],cards):
    if c[0]=='C': top=float(c[3]); t=int(c[4]); lines=[int(v) for v in c[5:]]
    else: top=float(c[1]); t=int(c[2]); lines=[int(v) for v in c[3:]]
    ctop = a['ct'][1]
    bt_ok += abs(top-ctop)<1e-9; tr += Rn(a['title'])==t; cl=[Rn(v) for v in a['lines']]; lr += cl==lines
    if abs(top-ctop)>=1e-9 or Rn(a['title'])!=t or cl!=lines: ex.append((a['title_text'][:30], ctop, top, Rn(a['title']), t, cl, lines))
n=len(cards)
print(f"sort box {'exact' if ok_s else 'DIFFERS'} ({ch['sort'][3]} vs {s[2]}); {n} cards: border tops {bt_ok}, title rows {tr}, line rows {lr}")
for e in ex[:10]: print(e)
