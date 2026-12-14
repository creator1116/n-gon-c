"""Extract a level.js map's construction calls into C.

Two checks the caller MUST read:
  * per-call-shape counts (emitted vs present in the JS body)
  * the UNMATCHED list — every line neither matched nor explicitly skipped

Both are needed: counts catch partial extraction of a KNOWN shape, the
unmatched list catches a shape with no pattern at all (turn 63).
"""
import re, sys

PU = {'tech':'PU_TECH','heal':'PU_HEAL','ammo':'PU_AMMO','research':'PU_RESEARCH'}

def _scan_block(text, i):
    """Return the index of the '}' matching text[i] == '{'.

    A NAIVE brace counter is wrong on level.js: braces inside string literals,
    template literals, comments and regex literals unbalance it, and the
    "body" then runs to the end of the file. Turn 87 acted on sizes produced
    that way — `start` measured 43882 lines of a 43978-line file — and planned
    a whole turn of work against maps that did not contain what was counted.

    This walks the text as a tokenizer would: it tracks which literal context
    it is in and only counts braces in CODE.
    """
    d = 0
    n = len(text)
    while i < n:
        c = text[i]
        # --- comments ---
        if c == '/' and i + 1 < n:
            if text[i + 1] == '/':
                i = text.find('\n', i)
                if i < 0: return -1
                continue
            if text[i + 1] == '*':
                e = text.find('*/', i + 2)
                if e < 0: return -1
                i = e + 2
                continue
            # --- regex literal: '/' is a regex only where a value may start ---
            k = i - 1
            while k >= 0 and text[k] in ' \t': k -= 1
            prev = text[k] if k >= 0 else '('
            if prev in '(,=:[!&|?{};\n+-*%~^<>' or text[max(0,k-5):k+1].endswith('return'):
                j = i + 1
                inClass = False
                while j < n:
                    ch = text[j]
                    if ch == '\\': j += 2; continue
                    if ch == '[': inClass = True
                    elif ch == ']': inClass = False
                    elif ch == '/' and not inClass: break
                    elif ch == '\n': j = i; break        # not a regex after all
                    j += 1
                if j > i:
                    i = j + 1
                    continue
        # --- string and template literals ---
        if c in '"\'`':
            q = c
            j = i + 1
            while j < n:
                ch = text[j]
                if ch == '\\': j += 2; continue
                if q == '`' and ch == '$' and j + 1 < n and text[j + 1] == '{':
                    # a ${ ... } interpolation holds real code: recurse
                    e = _scan_block(text, j + 1)
                    if e < 0: return -1
                    j = e + 1
                    continue
                if ch == q: break
                j += 1
            i = j + 1
            continue
        # --- code ---
        if c == '{': d += 1
        elif c == '}':
            d -= 1
            if d == 0: return i
        i += 1
    return -1

def js_body(text, name):
    m = re.search(r'\n    ' + re.escape(name) + r'\s*\(\s*\)\s*\{', text)
    if not m: raise KeyError(name)
    i = text.index('{', m.end() - 1)
    j = _scan_block(text, i)
    if j < 0: raise ValueError('unterminated body for ' + name)
    return text[i:j + 1]

def _dead_mask(text):
    """A bytearray marking every index inside a comment, string or template.

    The old per-call check only tested whether the LINE started with `//`,
    so a call sitting mid-line after code was still extracted:

        let build = function () { // flip Y -> spawn.mapRect(x, -y - h, w, h);

    That produced uncompilable C twice (turns 75 and 90); the compiler caught
    it only because the comment happened to name undefined variables."""
    n = len(text)
    dead = bytearray(n)
    i = 0
    while i < n:
        c = text[i]
        if c == '/' and i + 1 < n:
            if text[i+1] == '/':
                j = text.find('\n', i)
                j = n if j < 0 else j
                for k in range(i, j): dead[k] = 1
                i = j
                continue
            if text[i+1] == '*':
                j = text.find('*/', i + 2)
                j = n if j < 0 else j + 2
                for k in range(i, j): dead[k] = 1
                i = j
                continue
            # a regex literal, only where an operand cannot precede
            k = i - 1
            while k >= 0 and text[k] in ' \t\n': k -= 1
            if k < 0 or text[k] in '(,=:[!&|?{};+-*%~^<>':
                j = i + 1; cls = False
                while j < n:
                    d = text[j]
                    if d == '\\': j += 2; continue
                    if d == '[': cls = True
                    elif d == ']': cls = False
                    elif d == '/' and not cls: break
                    elif d == '\n': j = -1; break
                    j += 1
                if j > 0:
                    for q in range(i, j + 1): dead[q] = 1
                    i = j + 1
                    continue
        if c in '"\'':
            q = c; j = i + 1
            while j < n:
                if text[j] == '\\': j += 2; continue
                if text[j] == q: break
                j += 1
            for k in range(i, min(j + 1, n)): dead[k] = 1
            i = j + 1
            continue
        if c == '`':
            j = i + 1
            while j < n:
                if text[j] == '\\': j += 2; continue
                if text[j] == '`': break
                j += 1
            for k in range(i, min(j + 1, n)): dead[k] = 1
            i = j + 1
            continue
        i += 1
    return dead

def call_args(text, name):
    """paren-MATCH each `name(` call — a regex cannot balance parens (turn 71).
    Calls inside comments, strings and template literals are SKIPPED."""
    dead = _dead_mask(text)
    out = []
    for mm in re.finditer(r'(?<![\w.])' + re.escape(name) + r'\s*\(', text):
        if dead[mm.start()]: continue
        k = mm.end() - 1; d = 0; e = k
        while e < len(text):
            if text[e] == '(': d += 1
            elif text[e] == ')':
                d -= 1
                if d == 0: break
            e += 1
        out.append((mm.start(), text[k + 1:e]))
    return out

def split_args(txt):
    """depth-aware: a comma inside a nested call is NOT a separator (turn 70)."""
    out = []; depth = 0; cur = ''
    for ch in txt:
        if ch in '([': depth += 1
        elif ch in ')]': depth -= 1
        if ch == ',' and depth == 0: out.append(cur.strip()); cur = ''
        else: cur += ch
    if cur.strip(): out.append(cur.strip())
    return out

def fix(x):
    for a, b in [('Infinity', 'INFINITY'), ('Math.random()', 'level_rnd()'), ('Math.floor', 'floor'),
                 ('Math.ceil', 'ceil'), ('Math.min', 'fmin'), ('Math.max', 'fmax'),
                 ('Math.sqrt', 'sqrt'), ('Math.abs', 'fabs'), ('Math.PI', 'M_PI'),
                 ('level.enter.x', 'level.enterPos.x'), ('level.enter.y', 'level.enterPos.y'),
                 ('level.exit.x', 'level.exitPos.x'), ('level.exit.y', 'level.exitPos.y')]:
        x = x.replace(a, b)
    return x

def literal(args):
    """true when every argument is a constant expression C can evaluate"""
    return not re.search(r'(?<![\w.])(?!level_rnd|floor|ceil|fmin|fmax|sqrt|fabs|M_PI|INFINITY|level)[a-zA-Z_]\w*',
                         ' '.join(args))

def extract(body):
    emit = []; skipped = []
    def add(pos, line): emit.append((pos, line))
    for pos, raw in call_args(body, 'spawn.mapRect'):
        a = [fix(x) for x in split_args(raw)]
        (add if literal(a) else lambda p, l: skipped.append(l))(pos, '    map_rect(%s);' % ', '.join(a))
    for pos, raw in call_args(body, 'spawn.mapVertex'):
        a = split_args(raw)
        if len(a) >= 3 and '`' not in a[2]:
            add(pos, '    spawn_mapVertex(%s, %s, %s);' % (fix(a[0]), fix(a[1]), a[2].replace("'", '"')))
        else: skipped.append(raw[:70])
    for pos, raw in call_args(body, 'spawn.bodyRect'):
        a = [fix(x) for x in split_args(raw)]
        props = len(a) > 5; a = a[:5]
        while len(a) < 5: a.append('1')
        if literal(a):
            add(pos, '    spawn_bodyRect(%s);%s' % (', '.join(a),
                '   /* 6th arg (props fn) NOT PORTED */' if props else ''))
        else: skipped.append(raw[:70])
    for js, c, pad in [('spawn.randomMob', 'spawn_randomMob', ['0']),
                       ('spawn.randomSmallMob', 'spawn_randomSmallMob', ['-1', '-1', '1']),
                       ('spawn.randomGroup', 'spawn_randomGroup', []),
                       ('spawn.debris', 'spawn_debris', [])]:
        for pos, raw in call_args(body, js):
            a = [fix(x) for x in split_args(raw)]
            while len(a) < 2 + len(pad): a.append(pad[len(a) - 2])
            if literal(a): add(pos, '    %s(%s);' % (c, ', '.join(a)))
            else: skipped.append(raw[:70])
    for pos, raw in call_args(body, 'powerUps.spawn'):
        a = split_args(raw)
        if len(a) >= 3:
            k = a[2].strip('\'"`')
            if k in PU: add(pos, '    powerups_spawn(%s, %s, %s, true);' % (fix(a[0]), fix(a[1]), PU[k]))
    for js, c in [('powerUps.chooseRandomPowerUp', 'powerups_chooseRandomPowerUp'),
                  ('powerUps.spawnRandomPowerUp', 'powerups_spawnRandomPowerUp'),
                  ('spawn.randomLevelBoss', 'spawn_randomLevelBoss'),
                  ('spawn.secondaryBossChance', 'spawn_secondaryBossChance')]:
        for pos, raw in call_args(body, js):
            a = [fix(x) for x in split_args(raw)][:2]
            if len(a) == 2 and literal(a): add(pos, '    %s(%s);' % (c, ', '.join(a)))
    emit.sort()
    return [l for _, l in emit], skipped

def report(body, lines):
    """counts per shape: emitted vs present in the JS"""
    for js, c in [('spawn.mapRect', 'map_rect('), ('spawn.mapVertex', 'spawn_mapVertex('),
                  ('spawn.bodyRect', 'spawn_bodyRect('), ('spawn.randomMob', 'spawn_randomMob(')]:
        want = len(call_args(body, js)); got = sum(1 for l in lines if c in l)
        if want: print('  %-22s %3d/%-3d %s' % (js, got, want, 'OK' if got == want else '*** SHORT ***'))

if __name__ == '__main__':
    text = open('js_level.js', encoding='utf-8', errors='ignore').read()
    b = js_body(text, sys.argv[1])
    lines, skipped = extract(b)
    report(b, lines)
    print('  emitted %d, non-literal skipped %d' % (len(lines), len(skipped)))
    for s in skipped[:8]: print('    SKIP:', s[:76])
    open('/tmp/%s.txt' % sys.argv[1], 'w').write('\n'.join(lines))
