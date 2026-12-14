#!/usr/bin/env python3
"""(turn 472) Compares the C techList rows' nine positional flags (isJunk ... isBanished) with tech.js, skipping commented-out
properties. Prints each mismatch; expect "bad 0"."""
import re
js=open('reference/ngon-baseline/tech.js').read()
c=open('src/tech.c').read()
st=c.index('TechDef techList[TECH_COUNT] = {')
rows=re.findall(r'\n    \{ "((?:[^"\\]|\\.)*)", "(?:[^"\\]|\\.)*", ([^,]+), ([^,]+), ([^,]+), ([^,]+), (true|false), (true|false), (true|false), (true|false), (true|false), (true|false), (true|false), (true|false), (true|false),',c[st:])
FL=['isJunk','isLore','isInstant','isBadRandomOption','isGunTech','isFieldTech','isBotTech','isLost','isBanished']
blocks=[]
for m in re.finditer(r'\n {8}name: [`"](.+?)[`"],',js):
    blocks.append((m.group(1),m.start()))
bad=0
for k,(name,pos) in enumerate(blocks):
    end=blocks[k+1][1] if k+1<len(blocks) else len(js)
    seg=js[pos:end]
    seg='\n'.join(l for l in seg.split('\n') if not l.strip().startswith('//'))
    r=rows[k] if k<len(rows) else None
    if not r: break
    for fi,f in enumerate(FL):
        jv=bool(re.search(r'\n {8}'+f+r': true',seg))
        cv=r[5+fi]=='true'
        if jv!=cv: print(k,name,'| C row:',r[0],f,'js',jv,'c',cv); bad+=1
    mc=re.search(r'\n {8}maxCount: (\w+)',seg); 
    if mc and mc.group(1)!=r[1].strip() and not (mc.group(1)=='Infinity'): print(k,name,'maxCount',mc.group(1),r[1])
print('rows',len(rows),'js',len(blocks),'bad',bad)
