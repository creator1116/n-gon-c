"""level_calls.py (turn 299): per level, n-gon's spawn./level./powerUps. call counts against the C level function's."""
import re, sys, collections
J = open('/mnt/project/level.js', encoding='utf-8', errors='replace').read().replace('\r', '')
C = open('src/level.c', encoding='utf-8', errors='replace').read()
def jsbody(name):                     # to the next level function at the same indentation (n-gon's strings hold braces)
    m = re.search(r'\n    %s\(\) \{' % re.escape(name), J); s = m.end()
    n = re.search(r'\n    [A-Za-z_]\w*\([^)]*\) \{', J[s:])
    return J[s: s + n.start()] if n else J[s:]
def cfuncs(prefix):
    out = ''
    for m in re.finditer(r'\n(?:static )?[a-zA-Z_ \*]+\b(%s[A-Za-z0-9_]*)\([^;{]*\)\s*\{' % re.escape(prefix), C):
        a = m.end(); d = 1; i = a
        while d and i < len(C):
            d += {'{': 1, '}': -1}.get(C[i], 0); i += 1
        out += C[a:i]
    return out
def counts(txt, js):
    txt = re.sub(r'//[^\n]*', '', txt) if js else re.sub(r'/\*.*?\*/', '', txt, flags=re.S)
    pat = r'\b(spawn|level|powerUps)\.([A-Za-z_]\w*)\(' if js else r'\b(spawn|level|powerups)_([A-Za-z_]\w*)\('
    c = collections.Counter()
    for o, n in re.findall(pat, txt): c[('powerUps' if o == 'powerups' else o) + '.' + n] += 1
    return c
for lv, pre in [(a.split(':')[0], a.split(':')[1]) for a in sys.argv[1:]]:
    js = counts(jsbody(lv), True); cc = counts(cfuncs(pre), False)
    fewer = [(k, js[k], cc.get(k, 0)) for k in js if cc.get(k, 0) < js[k]]
    fewer.sort(key=lambda x: -(x[1] - x[2]))
    print('%-10s n-gon %d calls, C %d; fewer in C: %s' % (lv, sum(js.values()), sum(cc.values()), ', '.join('%s %d/%d' % f for f in fewer[:12])))
