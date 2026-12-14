"""port_stub_gaps.py (turn 291): ports the common gameplay statements the tech generator dropped (see stub_gaps.py).
Shapes: a top-level statement, `if (cond) stmt`, and `if (cond) { ... }` whose lines are all missing and translatable.
Anything else leaves the stub for hand porting. Usage: port_stub_gaps.py [--apply]"""
import re, sys
sys.path.insert(0, 'tools')
J = open('/mnt/project/tech.js', encoding='utf-8').read().replace('\r', '')
C = open('src/tech.c', encoding='utf-8').read()
exec(open('tools/stub_gaps.py').read().split('res = []')[0])   # reuse body / stmts / names / c_has / DISPLAY
BOT = r'(nail|foam|sound|boom|laser|orbit|dynamo|plasma|missile)Bot'
def num(x):
    x = x.strip()
    return x if re.fullmatch(r'-?\d+(\.\d+)?', x) else None
def tr_cond(c, idx):
    c = c.strip()
    c = re.sub(r'\bthis\.count\b', 'techList[%d].count' % idx, c)
    if re.search(r'[^\w\s.\[\]&|!()<>=]', c): return None
    for o, n in re.findall(r'\b(\w+)\.(\w+)', c):
        if o not in ('techList', 'tech', 'm', 'level', 'simulation', 'b') and not o.startswith('techList'): return None
    return c.replace('===', '==').replace('!==', '!=')
def tr_stmt(t, idx, dmg):
    t = re.sub(r'\s*//.*$', '', t).strip().rstrip(';').strip()
    mm = re.fullmatch(r'm\.damageDone\s*(\*=|/=)\s*this\.damage', t)
    if mm: return ('m.damageDone %s %s;' % (mm.group(1), dmg)) if dmg else None
    if re.fullmatch(r'b\.setFireCD\(\)', t): return 'b_setFireCD();'
    if re.fullmatch(r'm\.setMaxEnergy\((false|true)?\)', t): return 'm_set_max_energy();'
    if re.fullmatch(r'm\.setFieldRegen\(\)', t): return 'm_setFieldRegen();'
    if re.fullmatch(r'm\.setMaxHealth\((false|true)?\)', t): return 'm_set_max_health();'
    mm = re.fullmatch(r'powerUps\.research\.changeRerolls\((-?\d+)\)', t)
    if mm: return 'powerups_research_changeRerolls(%s);' % mm.group(1)
    mm = re.fullmatch(r'powerUps\.research\.expend\((\d+)\)', t)
    if mm: return 'powerups_research_expend(%s);' % mm.group(1)
    mm = re.fullmatch(r'b\.%s\(\)' % BOT, t)
    if mm:
        f = 'b_%sBot' % mm.group(1)
        return '{ const double bx_ = m.position.x + 50 * (trnd() - 0.5); const double by_ = m.position.y + 50 * (trnd() - 0.5); %s(vec2(bx_, by_), true); }' % f
    mm = re.fullmatch(r'b\.convertBotsTo\("([a-z-]+)"\)', t)
    if mm: return 'b_convertBotsTo("%s");' % mm.group(1)
    mm = re.fullmatch(r'tech\.setBotTechFrequency\((\d*)\)', t)
    if mm: return 'tech_setBotTechFrequency(%s);' % (mm.group(1) or '0')
    mm = re.fullmatch(r'tech\.setTechFrequency\("([^"]+)",\s*(\d+(\.\d+)?)\)', t)
    if mm: return 'tech_setTechFrequency("%s", %s);' % (mm.group(1), mm.group(2))
    return None
out = []; manual = []; done = 0
for m in re.finditer(r'\n\s{8}name: "([^"]+)"', J):
    name = m.group(1)
    end = J.find('\n        name: "', m.end()); seg = J[m.end(): end if end > 0 else len(J)]
    dm = re.search(r'\n\s{8}damage: ([^,\n]+),', seg); dmg = num(dm.group(1)) if dm else None
    for kind in ('effect', 'remove'):
        k = re.search(r'\n\s{8}%s\(\)\s*\{' % kind, seg)
        if not k: continue
        slug = re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_')
        cm = re.search(r'static void (t(\d+)_%s_%s)\(void\) \{' % (re.escape(slug), kind), C)
        if not cm: continue
        cb = body(C, cm.start())
        if 'not translated' not in cb or 'turn 291: ported' in cb: continue
        idx = int(cm.group(2))
        lines = [l.strip() for l in body(seg, k.start()).split('\n') if l.strip() and not l.strip().startswith('//')]
        code = []; ok = True; depth = 0; blk = None; anymiss = False
        for t in lines:
            if DISPLAY.search(t) and not t.endswith('{') and t not in ('}',): continue
            missing = bool(names(t)) and not all(c_has(cb, o, n) for o, n in names(t))
            g = re.fullmatch(r'if \((.*)\)\s*\{', t)
            if g:
                if depth == 0: blk = {'cond': g.group(1), 'body': [], 'clean': True}
                depth += 1; continue
            if t.startswith('}'):
                depth -= 1
                if depth == 0 and blk is not None:
                    if blk['body']:
                        if not blk['clean']: ok = False
                        else:
                            c = tr_cond(blk['cond'], idx)
                            if c is None: ok = False
                            else: code.append('if (%s) { %s }' % (c, ' '.join(blk['body'])))
                    blk = None
                continue
            if depth > 0:
                if blk is None: continue
                if missing:
                    anymiss = True
                    s = tr_stmt(t, idx, dmg)
                    if s is None: ok = False
                    else: blk['body'].append(s)
                elif not DISPLAY.search(t) and names(t): blk['clean'] = False if blk['body'] else blk['clean']
                continue
            if not missing: continue
            anymiss = True
            g = re.fullmatch(r'if \((.*?)\)\s+(?!\{)(.+)', t)
            if g:
                c = tr_cond(g.group(1), idx); s = tr_stmt(g.group(2), idx, dmg)
                if c is None or s is None: ok = False
                else: code.append('if (%s) %s' % (c, s))
            else:
                s = tr_stmt(t, idx, dmg)
                if s is None: ok = False
                else: code.append(s)
        if not anymiss: continue
        if ok and code: out.append((cm.group(1), code))
        else: manual.append('%s.%s' % (name, kind))
print('auto-portable stubs:', len(out), ' statements:', sum(len(c) for _, c in out), '  manual stubs:', len(manual))
if '--apply' in sys.argv:
    for fn, code in out:
        cm = re.search(r'static void %s\(void\) \{' % fn, C); a = cm.start(); bb = C.index('\n}\n', a)
        C = C[:bb] + ''.join('\n    %s   /* (turn 291: ported; the generator dropped it) */' % c for c in code) + C[bb:]
    open('src/tech.c', 'w', encoding='utf-8').write(C); print('applied')
else:
    for fn, code in out[:12]: print('  %-40s %s' % (fn, ' | '.join(code))[:200])
    print('manual:', ', '.join(manual)[:1400])
