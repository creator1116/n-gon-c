import json,sys,collections
L=sys.argv[1]; E=int(sys.argv[2]); tol=float(sys.argv[3]) if len(sys.argv)>3 else 0
s=json.loads(json.loads(open(f'/tmp/t422/J_{L}.json').read()))
C=collections.defaultdict(lambda: {'body':[], 'mob':[], 'player':None})
for l in open(f'/tmp/t422/C_{L}.txt'):
    w=l.split()
    if not w: continue
    if w[0]=='T': C[int(w[1])]['player']=[float(w[5]),float(w[6])]
    if w[0]=='B': C[int(w[1])]['body'].append([float(w[2]),float(w[3]),float(w[4]),int(w[5])])
    if w[0]=='M': C[int(w[1])]['mob'].append([float(w[2]),float(w[3]),float(w[4]),int(w[5]),int(w[6]),float(w[7])])
for t in range(0,E+1):
    J=s.get(f't{t}')
    if J is None: continue
    c=C[t]; out=[]
    pd=max(abs(a-b) for a,b in zip(J['player'],c['player']))
    if pd>tol: out.append(f'player {pd:.3g}')
    for kind in ('body','mob'):
        if len(J[kind])!=len(c[kind]): out.append(f'{kind} count JS {len(J[kind])} C {len(c[kind])}')
        for i,(a,b) in enumerate(zip(J[kind],c[kind])):
            d=max(abs(a[0]-b[0]),abs(a[1]-b[1]),abs(a[2]-b[2]))
            if d>tol: out.append(f'{kind}#{i} id J{a[3]}/C{b[3]} d={d:.3g} JS {a[:3]} C {b[:3]}')
    if out:
        print(f't{t}: {len(out)} diffs'); [print('  ',x) for x in out[:12]]
        if '-all' not in sys.argv: break
else: print('no diffs through', E)
