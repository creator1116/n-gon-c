#!/usr/bin/env python3
"""Reproducible port measurement, per n-gon file: gameplay % and drawing %, plus the PROJECT totals (turn 337).
Usage: python3 tools/measure_port.py [n-gon js dir] [--json out.json] [--units FILE.js] [--unattributed] [--gaps] [--selftest]

UNITS. Each JS file is cut into units: the methods / function-valued properties of its top-level objects
(`const m = {`, `const spawn = {` ...), the named entries of their arrays of objects (fieldUpgrades, guns,
tech: one unit per `name: "..."`), and its top-level functions. Each unit is measured on its live lines
(comments stripped):
  gameplay lines  lines with no ctx. / document. / .style / innerHTML
  draw emits      ctx.fill / stroke / fillRect / strokeRect / fillText / strokeText / drawImage / putImageData:
                  the calls that put pixels on the canvas (a path's moveTo/lineTo/arc only shape the next emit)

C SIDE. Every C function in src/*.c (not the tests, not the draw API itself) is attributed to a JS unit, in order:
  1. its name as <object>_<method> (`m_move` -> m.move, `level_door` -> level.door);
  2. a JS reference in the comment just above it or on its header line (`m.drawField`, `spawn.sucker`,
     `"plasma torch"`, a top-level function's bare name), resolved against the units of the file it names;
  3. its name again: the whole name or one of its `_` parts equal to a unit's name, a distinctive word of a named
     entry, or a uniquely-owned function nested in a unit (`sucker_do` -> spawn.sucker, `sw_harmonic3Phase` ->
     standing wave, `field_diamagnetism` -> perfect diamagnetism); `<entry>_x` prefers the entry (`laser_fireWideBeam`);
  4. its callers, when every caller is attributed and they agree.
A C draw emit is a call to the draw queue (dq_*), to the renderer's drawing calls (rd_*, main.c), to the vector
font, or to a local helper of those whose own calls own no unit (then its call sites count instead). Inside main.c's big
functions an emit takes the unit of the nearest JS reference in the comments above it. The levels' generated
decorations (level_decor_gen.h) count one emit per fill / stroke / fillRect / strokeRect, owned by their level.

SCORES. strict = gameplay, but a unit whose attributed C carries a NOT PORTED marker scores 0 (a lower bound).
gameplay % = lines of units that have at least one attributed C function / all gameplay lines (data-only
properties such as spawn.tier lists are left out: they are tables, ported under other names).
drawing  % = sum over units of min(JS emits, C emits attributed to the unit) / all JS emits.
tech.js gameplay is its 543 entries: an entry with an empty "not translated" effect/remove stub scores 0,
a partial one 0.5. PROJECT = gameplay weighted by gameplay lines, drawing by JS emits.
ponytail: presence and emit parity are proxies. A present unit can still be partly ported, and a matching emit
count does not prove the right shape was drawn; the per-unit list (--units) is where to look, not the total.
"""
import re, os, sys, glob, json

HERE = os.path.dirname(os.path.abspath(__file__)); SRC = os.path.join(HERE, '..', 'src')
FILES = ['spawn', 'level', 'player', 'bullet', 'mob', 'powerup', 'simulation', 'tech', 'lore', 'index', 'engine']
OBJ_FILE = {'m': 'player', 'player': 'player', 'b': 'bullet', 'bullet': 'bullet', 'mobs': 'mob', 'mob': 'mob', 'spawn': 'spawn',
            'powerUps': 'powerup', 'powerUp': 'powerup', 'simulation': 'simulation', 'level': 'level', 'tech': 'tech',
            'lore': 'lore', 'speechHandler': 'lore', 'build': 'index', 'input': 'index', 'Engine': 'engine'}
C_FILE = {'spawn.c': ['spawn'], 'level.c': ['level'], 'player.c': ['player'], 'bullet.c': ['bullet'], 'mob.c': ['mob'],
          'powerup.c': ['powerup'], 'simulation.c': ['simulation', 'index'], 'tech.c': ['tech'], 'lore.c': ['lore'],
          'physics.c': ['engine'], 'engine.c': ['engine'], 'main.c': FILES, 'storage.c': ['index', 'simulation'], 'zenith.c': ['level']}
GENERIC = {'do', 'draw', 'effect', 'remove', 'fire', 'move', 'query', 'onhit', 'ondeath', 'ondamage', 'hold', 'set', 'get',
           'init', 'reset', 'update', 'check', 'spawn', 'start', 'end', 'loop', 'the', 'a', 'and', 'of', 'to', 'mode', 'gun', 'field',
           'level', 'boss', 'mob', 'mobs', 'm', 'b', 'p', 'pu', 'dq', 'rd', 'fn', 'cb', 'probe', 'static', 'void', 'bool', 'int', 'new',
           'is', 'on', 'off', 'make', 'push', 'add', 'run', 'step', 'tick', 'apply', 'all', 'one', 'two', 'top', 'custom', 'touch',
           'default', 'in', 'out', 'up', 'down', 'left', 'right', 'x', 'y', 'i', 'k', 'n', 't', 'c', 's', 'e', 'f', 'g', 'h'}
EMIT_JS = re.compile(r'\bctx\.(fill|stroke|fillRect|strokeRect|fillText|strokeText|drawImage|putImageData)\s*\(')
EMIT_C = re.compile(r'\b(dq_(?!clear\b|next\b)\w+|rd_(?:fill\w*|thick_line|rect_outline|ui_\w+|line\w*|circle\w*|text\w*|draw\w*)|font_(?:drawString|strokeWord|fillWord))\s*\(')
NAV = re.compile(r'\b(document\.|innerHTML|\.style\b|ctx\.)')

def strip_js(t):                                         # comments out, strings and newlines kept (regex literals: rare, not handled)
    out = []; i = 0; n = len(t); q = None
    while i < n:
        ch = t[i]
        if q:
            out.append(ch)
            if ch == '\\' and i + 1 < n: out.append(t[i + 1]); i += 1
            elif ch == q: q = None
        elif t.startswith('//', i): i = t.find('\n', i); i = n if i < 0 else i; continue
        elif t.startswith('/*', i):
            j = t.find('*/', i + 2); j = n if j < 0 else j + 2; out.append('\n' * t.count('\n', i, j)); i = j; continue
        else:
            if ch in '"\'`': q = ch
            out.append(ch)
        i += 1
    return ''.join(out)
def norm(s): return re.sub(r'[^a-z0-9]', '', s.lower())

# ---------------- JS units ----------------
def js_units(path, fname):
    raw = open(path, encoding='utf-8', errors='replace').read().replace('\r', '')
    L = strip_js(raw).split('\n'); units = []; obj = None
    def add(name, a, b, owner, entry=False): units.append({'name': name, 'owner': owner, 'a': a, 'b': b, 'entry': entry})
    heads = []                                           # (line, indent, name, owner, kind)
    for i, l in enumerate(L):
        mo = re.match(r'(?:const|let|var) (\w+) = \{', l)
        if mo: obj = mo.group(1); heads.append((i, 0, None, obj, 'obj')); continue
        if re.match(r'\}', l): obj = None; heads.append((i, 0, None, None, 'close')); continue
        mf = re.match(r'(?:async )?function (\w+)\s*\(|([\w.]+)\s*=\s*(?:async )?(?:function\b|\([^)]*\)\s*=>|\w+\s*=>)', l)
        if mf and not l.startswith(' '):
            n = mf.group(1) or mf.group(2).split('.')[-1]; heads.append((i, 0, n, mf.group(2).split('.')[0] if mf.group(2) else '', 'fn')); continue
        if obj:
            mp = re.match(r'    (\w+)\s*(?:\(|:\s*(?:async\s+)?(?:function\b|\(|\w+\s*=>|\{|\[))', l)
            if mp and mp.group(1) not in ('if', 'for', 'while', 'switch', 'return', 'function', 'do', 'else', 'catch'):
                heads.append((i, 4, mp.group(1), obj, 'prop'))
    heads.append((len(L), 0, None, None, 'eof'))
    for k, (i, ind, n, owner, kind) in enumerate(heads[:-1]):
        if kind not in ('prop', 'fn'): continue
        j = heads[k + 1][0]
        body = L[i:j]
        names = [(i + q, re.search(r'name:\s*["\']([^"\']+)', x).group(1)) for q, x in enumerate(body)
                 if re.match(r'\s{8,12}(?:\{\s*)?name:\s*["\']', x) and (kind == 'prop')]
        if kind == 'prop' and len(names) >= 3 and re.search(r':\s*\[', L[i]):   # an array of named entries
            for q, (a, nm) in enumerate(names):
                add(nm, a, names[q + 1][0] if q + 1 < len(names) else j, owner, True)
            continue
        add(n, i, j, owner)
    for u in units:
        body = L[u['a']:u['b']]
        u['emits'] = sum(len(EMIT_JS.findall(x)) for x in body)
        u['ctx'] = sum(x.count('ctx.') for x in body)
        u['lines'] = sum(1 for x in body if x.strip() and x.strip() not in ('}', '},', '{', ']', '],', ')', '})') and not NAV.search(x))
        u['nested'] = set(m.group(1) or m.group(2) or m.group(3) for x in body[1:]
                          for m in [re.search(r'^\s+(\w+)\s*\([^;]*\)\s*\{\s*$|\b(\w+)\s*[:=]\s*function\b|\.(\w+)\s*=\s*\([^)]*\)\s*=>', x)] if m)
        u['file'] = fname
        u['code'] = u['entry'] or any(re.search(r'\)\s*\{|=>|\bfunction\b', x) for x in body)   # data-only properties are not code
        if not u['code']: u['lines'] = 0
    seen = {}
    for u in units:
        for n in u['nested']: seen.setdefault(norm(n), set()).add(id(u))
    for u in units: u['nested'] = {norm(n) for n in u['nested'] if len(seen[norm(n)]) == 1 and norm(n) not in GENERIC and len(norm(n)) > 3}
    return units

# ---------------- C functions ----------------
def c_functions(path):
    s = open(path, encoding='utf-8', errors='replace').read(); out = []
    for mo in re.finditer(r'\n((?:static |inline |const )*[A-Za-z_][\w \*]*?\b([A-Za-z_]\w*)\(([^;{}()]|\([^()]*\))*\)\s*\{)', s):
        name = mo.group(2)
        if name in ('if', 'for', 'while', 'switch', 'sizeof', 'return'): continue
        i = mo.end() - 1; d = 0; q = None; k = i
        while k < len(s):
            ch = s[k]
            if q:
                if ch == '\\': k += 1
                elif ch == q: q = None
            elif s.startswith('/*', k): k = s.find('*/', k) + 1
            elif s.startswith('//', k): k = s.find('\n', k)
            elif ch in '"\'': q = ch
            elif ch == '{': d += 1
            elif ch == '}':
                d -= 1
                if d == 0: break
            k += 1
        pre = s[max(0, mo.start() - 600):mo.start() + 1]
        lead = re.findall(r'/\*.*?\*/|//[^\n]*', pre.split('\n}')[-1], re.S)   # the comment block right above it
        out.append({'name': name, 'body': s[mo.end():k], 'head': mo.group(1) + s[mo.end():s.find('\n', mo.end())] + ' ' + ' '.join(lead[-1:]), 'file': os.path.basename(path),
                    'pos': mo.start()})
    return out

REF = re.compile(r'\b(' + '|'.join(sorted(OBJ_FILE, key=len, reverse=True)) + r')\.(\w+)')
def ref_units(text, byname, files, quoted):
    for mo in REF.finditer(text):                        # obj.method references, left to right
        f = OBJ_FILE[mo.group(1)]
        if f in files:
            u = byname.get((f, norm(mo.group(2))))
            if u: return u
    for mo in re.finditer(r'\b([a-z]\w{5,})\b', text):     # a top-level function by its bare name (collisionChecks)
        for f in files:
            u = byname.get((f, norm(mo.group(1))))
            if u and u['owner'] in ('', 'Math'): return u
    for mo in re.finditer(r'"([^"]{4,40})"', text):      # "plasma torch", "nail gun"
        u = quoted.get(norm(mo.group(1)))
        if u and u['file'] in files: return u
    return None

LAST = {}
def measure(js_dir, want_units=None, show_unattr=False):
    units = []
    for f in FILES:
        p = os.path.join(js_dir, f + '.js')
        if os.path.exists(p): units += js_units(p, f)
    byname, nested, quoted = {}, {}, {}
    words = {}
    for u in units:                                      # a named entry's distinctive words ("perfect diamagnetism" -> diamagnetism)
        if ' ' in u['name']:
            for w in u['name'].split():
                if len(w) > 5 and norm(w) not in GENERIC: words.setdefault((u['file'], norm(w)), []).append(u)
    for u in sorted(units, key=lambda u: u['entry']):     # a method before an array entry of the same name (b.laser / the laser gun)
        byname.setdefault((u['file'], norm(u['name'])), u)
        if u['entry']: byname.setdefault((u['file'], 'entry:' + norm(u['name'])), u)
        quoted.setdefault(norm(u['name']), u)
        for n in u['nested']: nested.setdefault((u['file'], n), u)
    cfun = []
    for p in sorted(glob.glob(os.path.join(SRC, '*.c'))):
        b = os.path.basename(p)
        if b in ('headless_test.c', 'render_sdl.c', 'render_common.c', 'render_3ds.c', 'platform_3ds.c') or b.startswith('tech_desc'): continue
        cfun += c_functions(p)
    cfun = [c for c in cfun if not (c['file'] == 'simulation.c' and c['name'].startswith('dq_'))]   # the draw API itself
    PREFIX = {'player': ('m', 'player'), 'bullet': ('b',), 'mob': ('mobs', 'mob'), 'spawn': ('spawn',), 'level': ('level',),
              'powerup': ('powerups',), 'simulation': ('simulation',), 'tech': ('tech',), 'lore': ('lore',)}
    def by_prefix(c, files):
        head, _, rest = c['name'].partition('_')
        for f in files:                                  # <object>_<method>: m_move -> m.move, even for a common word
            if head in PREFIX.get(f, ()) and rest:
                u = byname.get((f, norm(rest)))
                if u: return u
        return None
    def by_name(c, files):
        head = c['name'].partition('_')[0]
        parts = [c['name']] + c['name'].split('_')
        if files and len(parts) > 1:                     # <entry>_<anything>: laser_fireWideBeam -> the laser gun, not b.laser
            for f in files:
                u = byname.get((f, 'entry:' + norm(parts[1])))
                if u and head not in PREFIX.get(f, ()): return u
        for f in files:
            for part in parts:
                n = norm(part)
                if n in GENERIC or len(n) < 3: continue
                u = byname.get((f, n)) or nested.get((f, n)) or (words[(f, n)][0] if len(words.get((f, n), ())) == 1 else None)
                if u: return u
        return None
    for c in cfun:
        files = C_FILE.get(c['file'], FILES)
        c['unit'] = by_prefix(c, files) or ref_units(c['head'], byname, files, quoted) or by_name(c, files)
    names = {c['name']: c for c in cfun}
    callers = {}
    for c in cfun:
        for callee in set(re.findall(r'\b([A-Za-z_]\w*)\s*\(', c['body'])):
            if callee in names and callee != c['name']: callers.setdefault(callee, []).append(c)
    for _ in range(4):                                   # 3. callers that agree
        for c in cfun:
            if c['unit'] is None:
                cs = callers.get(c['name'], [])
                us = {id(k['unit']): k['unit'] for k in cs if k['unit']}
                if len(us) == 1 and all(k['unit'] for k in cs): c['unit'] = next(iter(us.values()))
    # draw emits; a local wrapper of the draw calls is itself a draw call
    REPLAY = {'draw_queue_layer'}                       # main.c replaying the draw queue: those emits were counted where queued
    cfun = [c for c in cfun if c['name'] not in REPLAY]
    for u in units: u['cemits'] = 0; u['present'] = False
    def site_unit(c, body, at):
        u = c['unit']
        if c['file'] == 'main.c' or u is None:           # the nearest JS reference above the site, inside the function
            for cm in reversed(re.findall(r'/\*.*?\*/|//[^\n]*', body[:at], re.S)[-6:]):
                v = ref_units(cm, byname, C_FILE.get(c['file'], FILES), quoted)
                if v: return v
        return u
    # Draw calls: direct ones, and calls to helpers. A helper is a called function whose own draw calls (direct or
    # through other helpers) own no unit; its call sites count instead, repeated until nothing changes.
    helpers = set()
    for c in cfun:
        if c['unit']:
            c['unit']['present'] = True
            if 'NOT PORTED' in c['body'] or 'NOT PORTED' in c['head']: c['unit']['flagged'] = True
    def sites(c):
        H = re.compile(r'\b(' + '|'.join(sorted(helpers, key=len, reverse=True)) + r')\s*\(') if helpers else None
        at = [m.start() for m in EMIT_C.finditer(c['body'])] + ([m.start() for m in H.finditer(c['body'])] if H else [])
        return [site_unit(c, c['body'], x) for x in at]
    for _ in range(6):
        new_h = {c['name'] for c in cfun if c['name'] not in helpers and c['name'] in callers
                 and (lambda g: g and not any(g))(sites(c))}
        if not new_h: break
        helpers |= new_h
    unattr = {}
    for c in cfun:
        if c['name'] in helpers: continue
        for u in sites(c):
            if u: u['cemits'] += 1
            else: unattr[c['file'] + ':' + c['name']] = unattr.get(c['file'] + ':' + c['name'], 0) + 1
    gen = os.path.join(SRC, 'level_decor_gen.h')        # the generated decorations
    if os.path.exists(gen):
        g = open(gen).read()
        for mo in re.finditer(r'static const DecorOp (DECOR_\d+)\[\] = \{\s*/\* (\w+) ', g):
            body = g[mo.end():g.find('};', mo.end())]
            u = byname.get(('level', norm(mo.group(2))))
            if u: u['cemits'] += len(re.findall(r'\{ DC_(?:FILL|STROKE|FILLRECT|STROKERECT),', body))
    # tech.js gameplay: its entries' stubs
    TC = open(os.path.join(SRC, 'tech.c')).read()
    stub = {}
    for mo in re.finditer(r'\nstatic (?:void|bool) t(\d+)_([A-Za-z0-9_]+?)_(effect|remove)\(void\) \{(.*?)\n\}', TC, re.S):
        body = mo.group(4)
        if 'not translated' not in body: continue
        code = [l for l in body.split('\n') if l.strip() and not l.strip().startswith(('/*', '*', '//')) and l.strip() not in ('return true;', 'return false;')]
        stub[int(mo.group(1))] = min(stub.get(int(mo.group(1)), 1), 0.5 if code else 0)
    techs = [u for u in units if u['file'] == 'tech' and u['owner'] == 'tech' and u['a'] > 400]
    for k, u in enumerate(techs): u['present'] = True; u['score'] = stub.get(k, 1)
    rows = {}
    for f in FILES:
        us = [u for u in units if u['file'] == f]
        if not us: continue
        gl = sum(u['lines'] for u in us); gp = sum(u['lines'] * u.get('score', 1 if u['present'] else 0) for u in us)
        gs = sum(u['lines'] * u.get('score', 1 if u['present'] and not u.get('flagged') else 0) for u in us)
        je = sum(u['emits'] for u in us); ce = sum(min(u['emits'], u['cemits']) for u in us)
        rows[f] = {'units': len(us), 'gameplay_lines': gl, 'gameplay_ported': gp, 'gameplay_strict': gs, 'js_emits': je, 'c_emits_credited': ce,
                   'gameplay_pct': 100 * gp / gl if gl else 0, 'strict_pct': 100 * gs / gl if gl else 0, 'drawing_pct': 100 * ce / je if je else None}
    GL = sum(r['gameplay_lines'] for r in rows.values()); JE = sum(r['js_emits'] for r in rows.values())
    rows['PROJECT'] = {'gameplay_lines': GL, 'gameplay_ported': sum(r['gameplay_ported'] for r in rows.values()),
                       'gameplay_strict': sum(r['gameplay_strict'] for r in rows.values()), 'js_emits': JE,
                       'c_emits_credited': sum(r['c_emits_credited'] for r in rows.values())}
    rows['PROJECT']['gameplay_pct'] = 100 * rows['PROJECT']['gameplay_ported'] / GL
    rows['PROJECT']['strict_pct'] = 100 * rows['PROJECT']['gameplay_strict'] / GL
    rows['PROJECT']['drawing_pct'] = 100 * rows['PROJECT']['c_emits_credited'] / JE
    LAST['cfun'] = cfun                               # for tools that want the attribution (turn 338)
    return rows, units, unattr

HUD_IDS = ['guns', 'field', 'right-HUD-constraint', 'right-HUD', 'text-log', 'fade-out', 'health-bg', 'health', 'defense-bar', 'dmg']
def hud(js):                                             # the DOM overlays on the canvas: n-gon draws them with HTML / CSS (no ctx emits, so
    html = open(os.path.join(js, 'index.html')).read()   # the drawing % cannot see them); drawn = main.c has a comment naming #id (turn 353)
    ids = [i for i in HUD_IDS if re.search(r"id=['\"]%s['\"]" % re.escape(i), html)]
    main = open(os.path.join(SRC, 'main.c')).read()
    comments = ' '.join(re.findall(r'/\*.*?\*/', main, re.S))
    done = [i for i in ids if re.search(r'#%s(?![\w-])' % re.escape(i), comments)]
    return ids, done

def gaps(js):                                            # the gap lists the turn-274 version printed (kept for AUDIT_TURN319)
    cfiles = [f for f in glob.glob(os.path.join(SRC, '*.c')) if 'headless_test' not in f]
    C = ''.join(open(f).read() for f in cfiles); T = open(os.path.join(js, 'tech.js')).read().replace('\r', '')
    TC = open(os.path.join(SRC, 'tech.c')).read(); nt = len(re.findall(r'\n\s{8}name: "([^"]+)"', T))
    st = {'effect': [0, 0], 'remove': [0, 0], 'allowed': [0, 0]}
    for m in re.finditer(r'\nstatic (?:void|bool) (t\d+)_([A-Za-z0-9_]+?)_(effect|remove|allowed)\(void\) \{(.*?)\n\}', TC, re.S):
        b = m.group(4)
        if 'not translated' not in b: continue
        code = [l for l in b.split('\n') if l.strip() and not l.strip().startswith(('/*', '*', '//')) and l.strip() not in ('return true;', 'return false;')]
        st[m.group(3)][0 if not code else 1] += 1
    print('tech.js     %d techs; "not translated" stubs (empty / partial): effect %d / %d, remove %d / %d, allowed %d / %d' % (nt, *st['effect'], *st['remove'], *st['allowed']))
    def ids(text): return {'tech'} ^ ({'tech'} | set(re.findall(r'\btech\.([A-Za-z_][A-Za-z0-9_]*)\b', re.sub(r'//[^\n]*', '', text))))
    game = set()
    for f in ('bullet', 'player', 'mob', 'spawn', 'level', 'powerup', 'simulation', 'engine', 'index'):
        game |= ids(open(os.path.join(js, f + '.js')).read())
    cout = ids(''.join(open(f).read() for f in cfiles if not f.endswith('tech.c'))); call = ids(C)
    print('tech hooks  %d read by n-gon gameplay; absent from the C %d; set but read only inside tech.c %d' % (len(game), len(game - call), len((game & call) - cout)))
    for f in sorted(cfiles):
        n = len(re.findall(r'NOT PORTED', open(f).read()))
        if n: print('NOT PORTED  %-14s %d' % (os.path.basename(f), n))

def selftest():
    import tempfile
    d = tempfile.mkdtemp()
    open(os.path.join(d, 'spawn.js'), 'w').write('const spawn = {\n    sucker(x, y) {\n        let a = 1\n        me.do = function () {\n            ctx.beginPath()\n            ctx.fill()\n            ctx.stroke()\n        }\n    },\n    unported(x) {\n        ctx.fill()\n        return x\n    },\n}\n')
    us = js_units(os.path.join(d, 'spawn.js'), 'spawn')
    assert [u['name'] for u in us] == ['sucker', 'unported'] and us[0]['emits'] == 2 and us[1]['emits'] == 1, us
    open(os.path.join(d, 'x.c'), 'w').write('\nstatic void sucker_do(Mob *me) {\n    dq_disc(me->position, 4, "#000");\n}\n')
    cf = c_functions(os.path.join(d, 'x.c'))
    assert cf[0]['name'] == 'sucker_do' and len(EMIT_C.findall(cf[0]['body'])) == 1
    print('selftest ok')

if __name__ == '__main__':
    a = sys.argv[1:]
    if '--cx' in a:                                      # also count the canvas.c path API (cx_fill / cx_stroke / cx_fillRect / ...): ctx.fill() / stroke() / fillRect() 1:1 (turn 470)
        EMIT_C = re.compile(EMIT_C.pattern[:-len(r')\s*\(')] + r'|cx_(?:fill\w*|stroke|drawImage))\s*\(')
    if '--selftest' in a: selftest(); sys.exit(0)
    js = next((x for x in a if not x.startswith('--') and os.path.isdir(x)), os.path.join(HERE, '..', 'reference', 'ngon-baseline'))
    rows, units, unattr = measure(js)
    print('%-11s %6s %16s %9s %8s %18s %9s' % ('file', 'units', 'gameplay lines', 'gameplay', 'strict', 'draw emits (C/JS)', 'drawing'))
    for f, r in rows.items():
        dp = '%7.1f%%' % r['drawing_pct'] if r['drawing_pct'] is not None else '      -'
        print('%-11s %6s %7d / %6d %8.1f%% %7.1f%% %8d / %6d %9s' % (f, r.get('units', ''), r['gameplay_ported'], r['gameplay_lines'], r['gameplay_pct'], r['strict_pct'], r['c_emits_credited'], r['js_emits'], dp))
    hid, hdone = hud(js)
    print('%-11s %d / %d DOM overlays drawn by main.c%s' % ('HUD (DOM)', len(hdone), len(hid), ('; missing: ' + ', '.join(i for i in hid if i not in hdone)) if len(hdone) < len(hid) else ''))
    if '--gaps' in a: gaps(js)
    rows['HUD (DOM)'] = {'overlays': len(hid), 'drawn': len(hdone)}
    if '--json' in a: json.dump(rows, open(a[a.index('--json') + 1], 'w'), indent=1)
    if '--units' in a:
        f = a[a.index('--units') + 1].replace('.js', '')
        for u in sorted((u for u in units if u['file'] == f), key=lambda u: -u['emits']):
            print('  %-34s lines %5d %-9s emits %4d / C %4d' % (u['name'][:34], u['lines'], 'present' if u['present'] else 'MISSING', u['emits'], u['cemits']))
    if '--unattributed' in a:
        print('C draw emits with no JS unit (not credited):', sum(unattr.values()))
        for k, v in sorted(unattr.items(), key=lambda x: -x[1]): print('  %-50s %d' % (k, v))
