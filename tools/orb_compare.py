# turn 486: compare orb_W.json (tools/orb_chrome_probe.py) with the C's NGON_ORB_DUMP file, card by card. Usage: python3 tools/orb_compare.py orb_1600.json od.txt [n examples]
import json, sys, collections
ch=json.load(open(sys.argv[1])); cd=collections.defaultdict(list)
for l in open(sys.argv[2]):
    k,i,x,y,w,bw=l.split(); cd[(int(k),int(i))].append((float(x),float(y),float(w),int(bw)))
KM={'field':0,'gun':1,'tech':2}
tot=ok=okx=oky=okw=0; nlen=0; bad=collections.Counter(); ex=[]
for c in ch:
    kd,ix=c['id'].split('-'); key=(KM[kd],int(ix))
    a=[i for i in c['icons']]; b=cd.get(key,[])
    if len(a)!=len(b): nlen+=1; ex.append(('len',c['id'],[i['cls'] for i in a],len(b))); continue
    for i,j in zip(a,b):
        tot+=1; dx=abs(i['r'][0]-j[0]); dy=abs(i['r'][1]-j[1]); dw=abs(i['r'][2]-j[2])
        okx+=dx<1e-6; oky+=dy<1e-6; okw+=dw<1e-6
        if dx<1e-6 and dy<1e-6 and dw<1e-6: ok+=1
        else: bad[i['cls']]+=1; ex.append((c['id'],i['cls'],[round(v,4) for v in i['r'][:3]],[round(v,4) for v in j[:3]]))
print(f'{len(ch)} cards, {nlen} with a different icon count; {tot} icons: {ok} exact (x {okx}, y {oky}, w {okw})'); print(bad)
for e in ex[:int(sys.argv[3]) if len(sys.argv)>3 else 25]: print(e)
