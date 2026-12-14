#!/usr/bin/env python3
"""Rank spawn.js mob units by how far their C port drifts from the JS (turn 344).

For every unit of spawn.js (a mob type: `name(x, y, ...) { ... }`) it collects the C functions named
`<unit>_*` / `spawn_<unit>` in src/spawn.c (plus the static helpers they call, one level) and compares:

  calls    mob methods the JS calls on `this` / `me` (checkStatus, attraction, seePlayerByHistory ...) with no
           C call whose name contains the method's name
  numbers  numeric literals of the JS that the C never mentions, and C literals the JS never mentions
           (an invented behaviour brings its own numbers)
  colors   canvas colour strings of the JS missing from the C

It is a screen, not a proof: a high score means "read this one", a zero means the vocabulary matches, not that
the logic does. Usage:
  python3 tools/audit_mob_units.py            ranked table, bosses first
  python3 tools/audit_mob_units.py NAME       the detail for one unit
  python3 tools/audit_mob_units.py --json     tools/mob_audit.json
"""
import os, re, sys, json
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import measure_port as mp

ROOT = os.path.join(HERE, '..')
JS = os.path.join(ROOT, 'reference', 'ngon-baseline', 'spawn.js')
C = os.path.join(ROOT, 'src', 'spawn.c')
NUM = re.compile(r'(?<![\w.])(\d+\.\d+(?:e-?\d+)?|\.\d+|\d+(?:e-?\d+)?)(?![\w.]|\.\d)')
TRIVIAL = {0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0, 0.5, 100.0}
C_NOISE = {16.0, 24.0, 32.0, 40.0, 44.0, 48.0, 64.0, 80.0, 96.0, 128.0, 256.0, 512.0, 1e30, 1e18, 1e17, 17.0, 1e-9, 1e-12}
GENERIC_C = ('spawn_', 'mob_', 'mobs_', 'v_', 'simulation_', 'powerups_', 'query_', 'dq_', 'm_', 'b_', 'vec2', 'js_', 'body_', 'level_', 'tech_', 'vertex_', 'srnd', 'cosmetic_')
SKIP_CALL = {'do', 'onDeath', 'onDamage', 'onHit', 'death', 'fire', 'push', 'damage'}

def strip_c(s):
    s = re.sub(r'/\*.*?\*/', ' ', s, flags=re.S); return re.sub(r'//[^\n]*', ' ', s)
def strings(s, q): return set(re.findall(q, s))
def nums(s):
    s = re.sub(r'"[^"\n]*"|\'[^\'\n]*\'|`[^`]*`', ' ', s)
    out = set()
    for t in NUM.findall(s):
        try: out.add(float(t))
        except ValueError: pass
    return out
def has(v, pool): return any(abs(v - p) <= 1e-9 * max(1.0, abs(v)) for p in pool)
def colors(s): return {re.sub(r'\s+', '', c.lower()) for c in re.findall(r'["\'`]((?:rgba?|hsla?)\([^"\'`$]*\)|#[0-9a-fA-F]{3,8})["\'`]', s)}

def audit():
    raw = open(JS, encoding='utf-8', errors='replace').read().replace('\r', '')
    lines = mp.strip_js(raw).split('\n')
    units = [u for u in mp.js_units(JS, 'spawn.js') if u['owner'] == 'spawn' and u['code']]
    cf = mp.c_functions(C); byname = {}
    for f in cf: byname.setdefault(f['name'], f)
    rows = []
    for u in units:
        body = '\n'.join(lines[u['a']:u['b']])
        if 'mobs.spawn(' not in body: continue
        mine = [f for f in cf if f['name'].startswith(u['name'] + '_') or f['name'] in ('spawn_' + u['name'], u['name'])]
        # a longer unit name owns its own functions: laserBoss_ must not take laserBossX_
        longer = [v['name'] for v in units if v['name'] != u['name'] and v['name'].startswith(u['name'])]
        mine = [f for f in mine if not any(f['name'].startswith(n + '_') or f['name'] == 'spawn_' + n for n in longer)]
        # plus everything those reach in spawn.c (doFn = X, stage = X, shared helpers), three levels deep; not the
        # spawners of other mobs and not the generic mob / vector / engine layer
        seen = {f['name'] for f in mine}; front = list(mine)
        for _ in range(3):
            nxt = []
            for f in front:
                for h in set(re.findall(r'\b([A-Za-z_]\w+)\b', strip_c(f['body']))):
                    if h in byname and h not in seen and not h.startswith(GENERIC_C): seen.add(h); nxt.append(byname[h])
            mine += nxt; front = nxt
        ctext = strip_c('\n'.join(f['head'].split('/*')[0] + f['body'] for f in mine)); htext = ''
        ccalls = {mp.norm(c) for c in re.findall(r'\b(\w+)\(', ctext + htext)}
        jcalls = {c for c in re.findall(r'\b(?:this|me)\.(\w+)\(', body) if c not in SKIP_CALL}
        own = set(re.findall(r'\bme\.(\w+)\s*=\s*(?:function|\()', body))          # the unit's own methods
        missing_calls = sorted(c for c in jcalls - own if not any(mp.norm(c) in k for k in ccalls)
                               and not (c.startswith('healthBar') and any('healthbar' in k for k in ccalls)))
        jn = nums(body) - TRIVIAL; cn = nums(ctext + htext) - TRIVIAL - C_NOISE
        miss = sorted(v for v in jn if not has(v, cn)); extra = sorted(v for v in cn if not has(v, jn))
        jc = colors(body); cc = colors(ctext + htext)
        misscol = sorted(jc - cc)
        do_lines = len([l for l in body.split('\n') if l.strip()])
        score = 4 * len(missing_calls) + len(miss) + len(extra) + len(misscol)
        rows.append({'unit': u['name'], 'boss': bool(re.search(r'\bme\.isBoss\s*=\s*true', body)), 'js_lines': do_lines, 'c_functions': [f['name'] for f in mine],
                     'missing_calls': missing_calls, 'missing_numbers': miss, 'extra_numbers': extra, 'missing_colors': misscol, 'score': score,
                     'not_ported': 'NOT PORTED' in '\n'.join(f['head'] + f['body'] for f in mine)})
    return rows

def selftest():
    assert nums('a = 0.0036; b = 13 + 5 * x; c[2]; "rgba(1,2,3,0.5)"') == {0.0036, 13.0, 5.0, 2.0}
    assert has(0.1 + 0.2, {0.3}) and not has(0.31, {0.3})
    assert colors('"rgba(255, 0, 76, 0.1)" \'#5bc\'') == {'rgba(255,0,76,0.1)', '#5bc'}

if __name__ == '__main__':
    selftest()
    rows = audit(); rows.sort(key=lambda r: (-r['boss'], -r['score']))
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    if '--json' in sys.argv:
        json.dump(rows, open(os.path.join(HERE, 'mob_audit.json'), 'w'), indent=1); print('wrote tools/mob_audit.json')
    if args:
        for r in rows:
            if r['unit'] in args: print(json.dumps(r, indent=1))
        sys.exit(0)
    print('%-22s %4s %5s %5s  %s' % ('unit', 'boss', 'JS', 'score', 'calls missing | numbers missing / extra | colours missing'))
    for r in rows:
        print('%-22s %4s %5d %5d  %s | %d / %d | %d%s' % (r['unit'], 'B' if r['boss'] else '', r['js_lines'], r['score'], ','.join(r['missing_calls']) or '-',
              len(r['missing_numbers']), len(r['extra_numbers']), len(r['missing_colors']), '' if r['c_functions'] else '   (no C function by name)'))
    b = [r for r in rows if r['boss']]
    print('\n%d mob units, %d bosses; bosses with score 0: %d, score > 15: %d' % (len(rows), len(b), sum(r['score'] == 0 for r in b), sum(r['score'] > 15 for r in b)))
