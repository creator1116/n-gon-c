import json,sys
J=json.loads(json.loads(open(sys.argv[1]).read()))
seen=set(); first={}
for t,l in J:
    for r in l:
        if r[0] not in seen: seen.add(r[0]); first[r[0]]=t
late=[i for i,t in first.items() if t>2]
print('ids',len(seen),'appearing after step 2:',len(late))
