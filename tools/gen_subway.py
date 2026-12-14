"""gen_subway.py (turn 301): level.subway's stations 1-9 (level.js:4330-5330) -> C. Geometry, mob branches, the
cleared guard, soft-boss / placement choices, tier loops and devices are translated; stationCustom /
stationCustomTopLayer bodies are replaced by hand-written C (CUSTOM below)."""
import re, sys
L = open('/mnt/project/level.js', encoding='utf-8', errors='replace').read().replace('\r', '').split('\n')
starts = [4329, 4457, 4577, 4686, 4781, 4911, 5024, 5096, 5172, 5330]   # 0-based line of each "() => { //name"
def join(lines):                                   # join multi-line statements (parentheses / braces of literals)
    out, cur, d = [], '', 0
    for l in lines:
        t = re.sub(r'\s*//.*$', '', l).strip()
        if not t: continue
        cur = (cur + ' ' + t).strip() if cur else t
        d = cur.count('(') - cur.count(')')
        if d <= 0: out.append(cur); cur = ''
    if cur: out.append(cur)
    return out
def X(e):                                          # a JS expression -> C
    e = e.replace('Math.random()', 'level_rnd()').replace('Math.PI', 'M_PI').replace('Math.floor', 'floor').replace('===', '==').replace('!==', '!=')
    e = e.replace('stationNumber', 'subwayStationNumber')
    return e
def pt(s):                                         # {x: A, y: B} -> vec2(A, B)
    return re.sub(r'\{\s*x:\s*([^,]+),\s*y:\s*([^}]+)\}', lambda m: 'vec2(%s, %s)' % (X(m.group(1).strip()), X(m.group(2).strip())), s)
BOSS = {'centipedeBoss': 'spawn_centipedeBoss', 'caterpillarBoss': 'spawn_caterpillarBoss', 'larvaBoss': 'spawn_larvaBoss',
        'roundwormBoss4': 'spawn_roundwormBoss4', 'hydraBoss2': 'spawn_hydraBoss2', 'bounceBoss': 'spawn_bounceBoss', 'tetherBoss4': 'spawn_tetherBoss4'}
def tr(t, st):
    """one joined JS statement -> C (or None = skipped, or 'FAIL ...')."""
    m = re.fullmatch(r'spawn\.mapRect\((.+)\);?', t)
    if m: return 'map_rect(%s);' % X(m.group(1))
    m = re.fullmatch(r'spawn\.mapVertex\((.+), ("[^"]*")\);?', t)
    if m: return 'spawn_mapVertex(%s, %s);' % (X(m.group(1)), m.group(2))
    m = re.fullmatch(r'spawn\.bodyRect\((.+)\);?', t)
    if m:
        a = [x.strip() for x in split(m.group(1))]
        if len(a) == 4: a.append('1')
        return 'spawn_bodyRect(%s);' % ', '.join(X(x) for x in a[:5])
    m = re.fullmatch(r'spawn\.randomMob\((.+)\);?', t)
    if m:
        a = [x.strip() for x in split(m.group(1))]
        if len(a) == 2: a.append('1')
        return 'spawn_randomMob(%s);' % ', '.join(X(x) for x in a)
    m = re.fullmatch(r'if \((.+)\) spawn\.mapRect\((.+)\);?', t)
    if m: return 'if (%s) map_rect(%s);' % (X(m.group(1)), X(m.group(2)))
    m = re.fullmatch(r'spawn\.(%s)\((.+)\);?' % '|'.join(BOSS), t)
    if m:
        a = [x.strip() for x in split(m.group(2))]
        n = m.group(1)
        if n in ('centipedeBoss', 'caterpillarBoss', 'larvaBoss') and len(a) == 5: a.append('false')
        if n == 'hydraBoss2': a = a[:3]                  # (n-gon's 4th argument is ignored: hydraBoss2(x, y, radius))
        return '%s(%s);' % (BOSS[n], ', '.join(X(pt(x)) for x in a))
    m = re.fullmatch(r'spawn\.myriapodsBoss\(\[(.+)\]\);?', t)
    if m:
        pts = re.findall(r'\{\s*x:\s*([^,]+),\s*y:\s*([^}]+)\}', m.group(1))
        return '{ const Vec2 w_[] = { %s }; spawn_myriapodsBossAt(w_, %d, 0, 0, 0); }' % (', '.join('{ %s, %s }' % (X(a.strip()), X(b.strip())) for a, b in pts), len(pts))
    if re.fullmatch(r'if \(!stationsCleared\[Math\.abs\(stationNumber % totalStations\)\]\) \{', t): return 'if (!subwayStationsCleared[abs(subwayStationNumber % 3)]) {'
    m = re.fullmatch(r'if \((Math\.random\(\) < [0-9.]+)\) \{', t)
    if m: return 'if (%s) {' % X(m.group(1))
    if t in ('} else {',): return '} else {'
    if t in ('}', '},', '})', '});', '},]'): return '}'
    m = re.fullmatch(r'const (softBoss|mobPlacement) = \[\(\) => \{', t)
    if m: return '{ const int pick_ = -1; (void)pick_; switch (-2) { case 0: {   /* %s */' % m.group(1)
    if t in ('}, () => {', '},() => {'): return '} break; case __NEXT__: {'
    m = re.fullmatch(r'(softBoss|mobPlacement)\[floor\((\w+)\.length \* Math\.random\(\)\)\]\(\)|(softBoss|mobPlacement)\[Math\.floor\((?:(\w+)\.length \* Math\.random\(\)|Math\.random\(\) \* (\w+)\.length)\)\]\(\)', t)
    if m: return '__PICK__'
    if re.fullmatch(r'for \(let i = 0; i < mob\.length; i\+\+\) \{', t): return 'for (int i = 0; i < mobCount; i++) { if (!mob[i].alive) continue;'
    m = re.fullmatch(r'mob\[i\]\.tier = (\d+)', t)
    if m: return 'mob[i].tier = %s;' % m.group(1)
    if t == 'if (mob[i].isBoss) {': return 'if (mob[i].isBoss) {'
    if t == '} else if (mob[i].swordVertex) {': return '} else if (mob[i].swordVertex) {'
    m = re.fullmatch(r'mob\[i\]\.damageReduction = ([0-9.]+)', t)
    if m: return 'mob[i].damageReduction = %s;' % m.group(1)
    m = re.fullmatch(r'mob\[i\]\.accelMag \*= ([0-9.]+)', t)
    if m: return 'mob[i].accelMag *= %s;' % m.group(1)
    return 'FAIL ' + t
def split(s):
    out, d, cur = [], 0, ''
    for ch in s:
        if ch in '([{': d += 1
        if ch in ')]}': d -= 1
        if ch == ',' and d == 0: out.append(cur); cur = ''
        else: cur += ch
    if cur.strip(): out.append(cur)
    return out
DEVICE = re.compile(r'level\.(portal|doorMap|boost|hazard|drip|mover|elevator)\(|stationCustom|Matter\.Body\.setAngle|simulation\.(zoomTransition|removeEphemera)|^(const|let) (isSlimeRiseUp|drip|movers|portals|boosts|moverDirection) |^boosts = \[\]')
def translate(stm, k):
    out, fails, devices = [], [], []
    arrays = {}; i = 0; skip = 0
    while i < len(stm):
        t = stm[i]; i += 1
        if skip:
            skip += t.count('{') - t.count('}')
            continue
        if re.match(r'stationCustom(TopLayer)? = \(\) => \{', t):
            if not t.rstrip().endswith('{ }'): skip = 1
            continue
        m = re.fullmatch(r'const (softBoss|mobPlacement) = \[(\(\) => \{)?', t)
        if m:                                        # collect the options
            name = m.group(1); opts = [[]]; d = 1 if m.group(2) else 0
            if not m.group(2):                       # mobPlacement = [ then "() => {"
                t2 = stm[i]; i += 1; assert t2 == '() => {', t2; d = 1
            while True:
                t2 = stm[i]; i += 1
                if re.fullmatch(r'\},?\s*\(\) => \{', t2) and d == 1: opts.append([]); continue
                if t2 == '},' and d == 1 and stm[i] == '() => {': i += 1; opts.append([]); continue
                if (t2 in ('}]', '},]', '}, ]') or (t2 in ('}', '},') and stm[i] == ']')) and d == 1:
                    if stm[i] == ']': i += 1
                    break
                d += t2.count('{') - t2.count('}')
                opts[-1].append(t2)
            arrays[name] = opts
            continue
        m = re.fullmatch(r'(softBoss|mobPlacement)\[.*\]\(\)', t)
        if m:
            opts = arrays[m.group(1)]
            out.append('{ const int pick_ = (int)floor(level_rnd() * %d);   /* %s[Math.floor(... Math.random())]() */' % (len(opts), m.group(1)))
            out.append('switch (pick_) {')
            for j, o in enumerate(opts):
                sub, f2, d2 = translate(o, k)
                fails += f2; devices += d2
                out.append('case %d: {' % j); out += sub; out.append('} break;')
            out.append('} }')
            continue
        if DEVICE.search(t) or t == ']':
            d_ = dev(t, k)
            if d_ is None: continue
            if d_.startswith('FAIL'): fails.append(d_[5:]); continue
            devices.append(t); out.append(d_); continue
        c = tr(t, k)
        if c.startswith('FAIL'): fails.append(c[5:]); continue
        out.append(c)
    return out, fails, devices
PORTAL_N = {}
def dev(t, k):
    if t == ']' or re.fullmatch(r'(const )?(movers|portals|drip|boosts) = \[\]', t): return None
    m = re.fullmatch(r'(?:const portal(\d) = |portals\.push\()level\.portal\((\{[^}]+\}), ([^,]+), (\{[^}]+\}), ([^)]+?)\)\)?', t)
    if m:
        c = 'level_portal(%s, %s, %s, %s);' % (pt(m.group(2)), X(m.group(3)), pt(m.group(4)), X(m.group(5)))
        if k == 4 and m.group(1) == '1': c += '   levelField[levelFieldCount - 1].b3 = levelField[levelFieldCount - 2].b3 = true;   /* query(true): isRemoveBlocks */'
        return c
    m = re.fullmatch(r'const door(\d) = level\.doorMap\((.+), false\)', t)
    if m: return 'subwayDoor[%d] = level_doorMap(%s);' % (int(m.group(1)) - 1, X(m.group(2)))
    m = re.fullmatch(r'(?:const boost\d = |boosts\.push\()level\.boost\(([^)]+)\)\)?', t)
    if m:
        a = [x.strip() for x in split(m.group(1))]
        if len(a) == 3: a.append('M_PI / 2')
        return 'level_boost(%s);' % ', '.join(X(x) for x in a)
    m = re.fullmatch(r'const hazard1 = level\.hazard\((.+)\)', t)
    if m: return 'subwayHazard = level_hazard(%s, 0.0025, HAZARD_POOL);' % X(m.group(1))
    if t == 'let isSlimeRiseUp = false': return 'subwaySlimeRiseUp = false;'
    m = re.fullmatch(r'drip\.push\(level\.drip\((.+)\)\)', t)
    if m: return '{ const double dx_ = %s; level_drip(dx_, %s); }' % (X(split(m.group(1))[0].strip()), ', '.join(X(x.strip()) for x in split(m.group(1))[1:]))
    m = re.fullmatch(r'movers\.push\(level\.mover\((.+)\)\)', t)
    if m: return 'level_mover(%s, 0);' % X(m.group(1))
    m = re.fullmatch(r'const elevator(\d) = level\.elevator\(([^{]+), \{ up: ([0-9.]+), down: ([0-9.]+) \}\)', t)
    if m: return '{ const int e_ = level_elevator(%s, %s, %s, false); levelField[e_].fn = elevator_moveOnTouch; }   /* elevator%s.moveOnTouch() */' % (X(m.group(2).rstrip(', ')), m.group(3), m.group(4), m.group(1))
    if t.startswith('Matter.Body.setAngle(map[map.length - 1]'): return 'subway_rotateLastMap(-M_PI / 4);'
    m = re.fullmatch(r'const moverDirection = (.+)', t)
    if m: return 'const double moverDirection = %s;' % X(m.group(1))
    if t.startswith('simulation.removeEphemera("zoom"'): return 'simulation_removeZoomEphemera();'
    m = re.fullmatch(r'simulation\.zoomTransition\((.+)\)', t)
    if m: return 'simulation_zoomTransition(%s);' % m.group(1).replace('level.defaultZoom', 'level.defaultZoom')
    return 'FAIL ' + t
res = {}
for k in range(1, 10):
    out, fails, devices = translate(join(L[starts[k - 1] + 1: starts[k]]), k)
    res[k] = (out, devices, fails)
if __name__ == '__main__':
    for k, (out, dev, fails) in res.items():
        print('station %d: %d C lines, %d device lines, %d untranslated' % (k, len(out), len(dev), len(fails)))
        for f in fails[:6]: print('    FAIL', f[:120])
        if '--dev' in sys.argv:
            for d in dev: print('    DEV', d[:150])
