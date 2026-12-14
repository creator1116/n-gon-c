"""Every `X.collisionFilter.mask = V` in spawn.js / mob.js with its owning
top-level function, the target expression, and the mask value (turn 145)."""
import re, sys
out = []
for f in ['spawn.js', 'mob.js']:
    lines = open('/mnt/project/' + f, errors='ignore').read().replace('\r', '').split('\n')
    owner = '?'
    for i, l in enumerate(lines, 1):
        m = re.match(r'^    ([A-Za-z0-9_]+)\s*\(', l) or re.match(r'^    ([A-Za-z0-9_]+)\s*:\s*function', l)
        if m: owner = m.group(1)
        for mm in re.finditer(r'([\w\.\[\]\- ]+?)\.collisionFilter\.mask\s*=\s*([^;/\n]+)', l):
            if l.strip().startswith('//'): continue
            tgt = mm.group(1).strip().split(' ')[-1]
            val = re.sub(r'\s+', '', mm.group(2)).rstrip(',')
            out.append((f, i, owner, tgt, val))
for r in out: print('%-8s %5d  %-22s %-24s %s' % r)
print(len(out), 'sites')
