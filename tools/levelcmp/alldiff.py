import json,sys
L=sys.argv[1]
J=json.loads(json.loads(open(f'/tmp/t423/x_Jall_{L}.json').read()))
C={};cur=None
for l in open(f'/tmp/t423/x_Call_{L}.txt'):
    w=l.split()
    if w[0]=='AS': cur=int(w[1]); C[cur]=[]
    else: C[cur].append([int(w[1])]+[float(x) for x in w[2:]])
nm=['x','y','px','py','a','ap','pix','piy']
fr=[]
for t,lst in J:
    c=sorted(C.get(t,[]),key=lambda r:r[0])
    if len(lst)!=len(c): fr.append((t,'count')); continue
    mx=0;who=None
    for a,b in zip(lst,c):
        for n,p,q in zip(nm,a[1:9],b[1:9]):
            d=abs(float(p)-float(q))
            if d>mx: mx=d; who=(a[0],b[0],n)
    if mx>0: fr.append((t,mx,who))
print(L,'differing frames',len(fr),'of',len(J)); [print(' ',f) for f in fr[:6]]; print('  last',fr[-1] if fr else None)
