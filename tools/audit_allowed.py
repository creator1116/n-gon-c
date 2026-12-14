"""audit_allowed.py (turn 475): every tech's allowed() in tech.js against its C function; prints the pairs that differ after a loose normalisation."""
import re, sys
J = open('reference/ngon-baseline/tech.js', encoding='utf-8').read().replace('\r', '')
C = open('src/tech.c', encoding='utf-8').read()
def block(src, i):
    i = src.index('{', i); d = 0
    for k in range(i, len(src)):
        if src[k] == '{': d += 1
        elif src[k] == '}':
            d -= 1
            if d == 0: return src[i+1:k]
js = {}
for m in re.finditer(r'\n        name: "((?:[^"\\]|\\.)*)",', J):
    seg = J[m.end():]; e = seg.find('\n        name: "'); seg = seg[:e if e > 0 else len(seg)]
    a = re.search(r'\n\s*allowed\(\)\s*\{', seg); r0 = re.search(r'\n\s*allowed\s*:\s*\(\)\s*=>', seg)
    if a and (not r0 or a.start() < r0.start()): js[m.group(1)] = block(seg, a.start())   # the first allowed in the tech's own text
    else:   # turn 476: the arrow form, allowed: () => expression,  (turn 475 missed these 30 techs)
        r = re.search(r'\n\s*allowed\s*:\s*\(\)\s*=>\s*', seg)
        if not r: js[m.group(1)] = None
        elif seg[r.end()] == '{': js[m.group(1)] = block(seg, r.end())
        else:
            e = re.search(r',\s*(//[^\n]*)?\n\s*(\w+\s*:|\w+\s*\(|\})', seg[r.end():])
            js[m.group(1)] = 'return ' + seg[r.end():r.end() + e.start()]
cf = {}
for m in re.finditer(r'static bool (t\d+_\w+?)_allowed\(void\)\s*\{', C):
    cf[m.group(1)] = block(C, m.start())
import os
STRICT = os.environ.get('STRICT')
def norm(s):
    if s is None: return ''
    s = re.sub(r'\b(b|tech|m|powerUps|simulation|level|build)_(\w+)\(', r'\1.\2(', s)
    s = s.replace('player.scale', 'm.scale').replace('localSettings.techHistory&&localSettings.techHistory.length', 'localSettings.nTechHistory').replace('localSettings.techHistory && localSettings.techHistory.length', 'localSettings.nTechHistory')
    for i, f in enumerate(('field emitter','standing wave','perfect diamagnetism','negative mass','molecular assembler','plasma torch','time dilation','metamaterial cloaking','pilot wave','wormhole','grappling hook')):
        s = s.replace('m.fieldUpgrades[m.fieldMode].name !== "%s"' % f, 'm.fieldMode != %d' % i).replace('m.fieldUpgrades[m.fieldMode].name === "%s"' % f, 'm.fieldMode == %d' % i)
    if STRICT: return strict(s)
    s = re.sub(r'//[^\n]*|/\*.*?\*/', '', s, flags=re.S)
    s = re.sub(r'\bthis\.count\b|techList\[\d+\]\.count', 'COUNT', s)
    s = s.replace('inventory.length','inventoryLen').replace('b.guns.length','gunCount').replace('research.count','researchCount').replace('totalBots()','totalBots').replace('hasBotUpgrade()','hasBotUpgrade').replace('duplicationChance()','duplicationChance').replace('_totalBots','totalBots').replace('_hasBotUpgrade','hasBotUpgrade').replace('_duplicationChance','duplicationChance')
    s = re.sub(r'haveGunCheck\(("[^"]+"),true\)', r'haveGunCheck(\1)', s.replace(' ',''))
    s = s.replace('tech_haveGunCheck','tech.haveGunCheck')
    s = s.replace('tech.', '').replace('simulation.', '').replace('m.', '').replace('b.', '').replace('build.', '').replace('level.', '')
    s = s.replace('&&', ' and ').replace('||', ' or ').replace('===', '==').replace('!==', '!=')
    s = re.sub(r'\b(true|false)\b', lambda x: x.group(1), s)
    s = re.sub(r'[\s;()_{}.]+', '', s)
    return s.lower()
def strict(s):
    # turn 476: keeps parentheses, operators, case and literals; only spelling differences between the JS and the C are folded
    s = re.sub(r'//[^\n]*|/\*.*?\*/', '', s, flags=re.S)
    s = re.sub(r'\bthis\.count\b|techList\[\d+\]\.count', 'COUNT', s)
    for a, b in (('b.inventory.length','INV'),('b.inventoryLen','INV'),('b.guns.length','GUNS'),('GUN_COUNT','GUNS'),('powerUps.research.count','RES'),('powerUps_research_count()','RES'),('powerUps.research.count','RES'),
                 ('===','=='),('!==','!='),('tech_','tech.'),('b_','b.'),('m_','m.'),('powerUps_','powerUps.'),('simulation_','simulation.'),('level_','level.'),('build_','build.')):
        s = s.replace(a, b)
    s = re.sub(r'haveGunCheck\(("[^"]+"),\s*true\)', r'haveGunCheck(\1)', s)
    s = re.sub(r'\s+|;', '', s)
    s = re.sub(r'^return', '', s)
    return s
print(len(js), 'js techs,', sum(1 for v in js.values() if v), 'with allowed(),', len(cf), 'C functions')
for k, v in cf.items(): pass
open('/tmp/allowed_js.txt', 'w').write('\n'.join('%s\t%s' % (k, re.sub(r'\s+', ' ', v or '-')) for k, v in js.items()))
open('/tmp/allowed_c.txt', 'w').write('\n'.join('%s\t%s' % (k, re.sub(r'\s+', ' ', v)) for k, v in cf.items()))
t0 = C.index('TechDef techList[TECH_COUNT] = {')
bad = 0; n = 0
for m in re.finditer(r'\n    \{ "((?:[^"\\]|\\.)*)",.*?(t\d+_\w+?)_allowed,', C[t0:]):
    nm = m.group(1).encode().decode('unicode_escape').encode('latin-1').decode('utf-8') if '\\u' in m.group(1) else m.group(1)
    nm = nm.replace('\\"', '"')
    j = js.get(nm); c = cf.get(m.group(2)); n += 1
    if j is None and nm not in js: print('NO JS', nm); continue
    a, b = norm(j), norm(c)
    jr = re.sub(r'^return', '', a); cr = re.sub(r'^return', '', b)
    if a == b or (not STRICT and jr.replace('true','') == cr.replace('true','')): continue
    bad += 1; print('--', nm, '\n JS:', re.sub(r'\s+', ' ', j or '-')[:230], '\n C :', re.sub(r'\s+', ' ', c or '-')[:230])
print(n, 'techs,', bad, 'differ')
