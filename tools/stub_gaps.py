"""stub_gaps.py (turn 291): for every tech effect / remove the C marks "not translated", list n-gon's gameplay
statements with no evidence in the C function (no matching tech. / m. / b. / powerUps. / simulation. / level. name)."""
import re, sys, json
J = open('/mnt/project/tech.js', encoding='utf-8').read().replace('\r', '')
C = open('src/tech.c', encoding='utf-8').read()
DISPLAY = re.compile(r'document\.|innerHTML|getElementById|\.style\.|ctx\.|inGameConsole|makeTextLog|console\.|build\.|localStorage|localSettings|simulation\.boldActiveGunHUD|simulation\.updateTechHUD|simulation\.updateGunHUD|setFillColors|m\.color\b|\bcolor\b|\.draw\b|addEventListener|removeEventListener|requestAnimationFrame\(\(\) => \{\s*\}\)')
def body(src, start):
    i = src.index('{', start); d = 0
    for k in range(i, len(src)):
        if src[k] == '{': d += 1
        elif src[k] == '}':
            d -= 1
            if d == 0: return src[i+1:k]
    return ''
def stmts(b):
    out = []
    for l in b.split('\n'):
        t = l.strip()
        if not t or t.startswith('//') or t in ('}', '{', '},', '})', '});', '} else {'): continue
        if DISPLAY.search(t): continue
        out.append(t)
    return out
def names(t):
    ns = set()
    for obj, nm in re.findall(r'\b(tech|m|b|powerUps|simulation|level|mobs|spawn)\.([A-Za-z_][A-Za-z0-9_]*)', t):
        ns.add((obj, nm))
    return ns
def c_has(cbody, obj, nm):
    low = cbody.lower()
    cands = {'tech': ['tech.' + nm, 'tech_' + nm], 'm': ['m.' + nm, 'm_' + nm], 'b': ['b.' + nm, 'b_' + nm],
             'powerUps': ['powerups.' + nm, 'powerups_' + nm], 'simulation': ['simulation.' + nm, 'simulation_' + nm],
             'level': ['level.' + nm, 'level_' + nm], 'mobs': ['mobs_' + nm, 'mobs.' + nm], 'spawn': ['spawn_' + nm]}[obj]
    snake = re.sub(r'([A-Z])', r'_\1', nm).lower()
    cands += [c.replace(nm, snake) for c in cands]
    return any(c.lower() in low for c in cands)
res = []
for m in re.finditer(r'\n\s{8}name: "([^"]+)"', J):
    name = m.group(1)
    end = J.find('\n        name: "', m.end()); seg = J[m.end(): end if end > 0 else len(J)]
    for kind in ('effect', 'remove'):
        k = re.search(r'\n\s{8}%s\(\)\s*\{' % kind, seg)
        if not k: continue
        jsb = body(seg, k.start())
        slug = re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_')
        cm = re.search(r'static void (t\d+_%s_%s)\(void\) \{' % (re.escape(slug), kind), C)
        if not cm: continue
        cb = body(C, cm.start())
        if 'not translated' not in cb: continue
        miss = []
        for t in stmts(jsb):
            ns = names(t)
            if not ns: continue
            if not all(c_has(cb, o, n) for o, n in ns): miss.append(t[:110])
        res.append((name, kind, cm.group(1), miss))
gaps = [r for r in res if r[3]]
print('partial stubs:', len(res), ' with gameplay statements lacking evidence:', len(gaps), ' (statements: %d)' % sum(len(r[3]) for r in gaps))
json.dump(gaps, open('/tmp/stub_gaps.json', 'w'))
if len(sys.argv) > 1:
    for n, k, fn, miss in gaps[:int(sys.argv[1])]:
        print('%-26s %-6s %s' % (n, k, ' || '.join(miss)[:230]))
