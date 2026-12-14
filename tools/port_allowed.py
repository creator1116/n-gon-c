"""port_allowed.py (turn 295): the 86 tech allowed() the generator left as `return true;` -> n-gon's expression."""
import re, sys
J = open('/mnt/project/tech.js', encoding='utf-8').read().replace('\r', '')
C = open('src/tech.c', encoding='utf-8').read()
def body(src, start):
    i = src.index('{', start); d = 0
    for k in range(i, len(src)):
        if src[k] == '{': d += 1
        elif src[k] == '}':
            d -= 1
            if d == 0: return src[i+1:k]
t0 = C.index('TechDef techList[TECH_COUNT] = {')
names = [m.group(1).encode().decode('unicode_escape').encode('latin-1').decode('utf-8') if '\\u' in m.group(1) else m.group(1)
         for m in re.finditer(r'\n    \{ "((?:[^"\\]|\\.)*)", ', C[t0:])]   # the C table's names, in n-gon's order
def jsallowed(nm):
    i = J.find('name: "%s"' % nm)
    if i < 0: return None
    seg = J[i:]; e = seg.find('\n        name: "', 10); seg = seg[:e if e > 0 else len(seg)]
    a = re.search(r'\n\s{8}allowed\(\)\s*\{(.*?)\n\s{8}\}', seg, re.S)
    if not a: return None
    lines = [l.strip() for l in a.group(1).split('\n') if l.strip() and not l.strip().startswith('//')]
    t = ' '.join(lines)
    t = re.sub(r'//[^\n]*$', '', t).strip()
    m = re.fullmatch(r'return (.+?);?', t)
    return m.group(1) if m else None
def tr(e, idx):
    e = re.sub(r'\bthis\.count\b', 'techList[%d].count' % idx, e)
    e = re.sub(r'tech\.haveGunCheck\("([^"]+)"\)', r'tech_haveGunCheck("\1", true)', e)
    e = re.sub(r'tech\.haveGunCheck\("([^"]+)",\s*(true|false)\)', r'tech_haveGunCheck("\1", \2)', e)
    e = e.replace('b.inventory.length', 'b.inventoryLen').replace('b.guns.length', 'b.gunCount')
    e = e.replace('powerUps.research.count', 'powerUps.researchCount').replace('player.scale', 'm.scale')
    e = e.replace('===', '==').replace('!==', '!=')
    e = re.sub(r'\bbuild\.isExperimentSelection\b', 'false', e)
    if re.search(r'["\'`](?![^"]*", (true|false)\))', e.replace('tech_haveGunCheck("', 'X(')) or re.search(r'\bthis\.|=>|\.(includes|some|filter|find|length)\b|\bfunction\b', e): return None
    for o, n in re.findall(r'\b([A-Za-z_]\w*)\.(\w+)', e):
        if o not in ('m', 'tech', 'b', 'level', 'simulation', 'powerUps', 'techList') and not o.startswith('techList'): return None
    return e
done, manual, out = 0, [], C
for m in list(re.finditer(r'static bool (t(\d+)_([A-Za-z0-9_]+)_allowed)\(void\) \{', C)):
    b = body(C, m.start())
    if 'not translated' not in b: continue
    idx = int(m.group(2)); nm = names[idx]
    js = jsallowed(nm); ce = tr(js, idx) if js else None
    if ce is None: manual.append('%s: %s' % (nm, (js or '?')[:120])); continue
    old = C[m.start(): C.index('\n}\n', m.start()) + 3]
    new = 'static bool %s(void) {   /* (turn 295: n-gon\'s allowed(); the generator returned true) */\n    return %s;\n}\n' % (m.group(1), ce)
    out = out.replace(old, new, 1); done += 1
print('translated', done, ' manual', len(manual))
for x in manual: print('  MANUAL', x)
if '--apply' in sys.argv: open('src/tech.c', 'w', encoding='utf-8').write(out); print('applied')
