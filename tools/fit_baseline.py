# Blink's baseline row, recovered (turn 476): see the C helper xr_blinkBaseline
import json, math, itertools
F=math.floor; Rn=lambda v:F(v+.5)
U={'Arial':(1854,434),'mono':(1901,483)}
data=[('Arial',c) for sd in (1,2) for c in json.load(open(f'm_{sd}.json'))]+[('mono',c) for c in json.load(open('m_3.json'))]
def tdiv(a,b): q=abs(a)//b; return q if a>=0 else -q
lu={'rd':lambda v:Rn(v*64),'fl':lambda v:F(v*64),'ce':lambda v:math.ceil(v*64)}
sz={'fl':lambda s:F(s*64)/64,'rd':lambda s:Rn(s*64)/64,'raw':lambda s:s}
for kS,kL,kT in itertools.product(sz,lu,lu):
    bad=[]
    for fam,c in data:
        S=sz[kS](c['s']); A=Rn(U[fam][0]*S/2048); D=Rn(U[fam][1]*S/2048)
        lead=lu[kL](c['L'])-64*(A+D); h=F(tdiv(lead,2)/64)
        top=lu[kT](c['f'])/64
        if Rn(top+h+A)!=c['base']: bad.append((fam,c['s'],c['L'],c['f'],c['base']))
    print(kS,kL,kT,len(bad),bad[:3])
