"""gen_tech_desc.py (turn 308): n-gon's LIVE descriptions -> C. (1) the 142 static template descriptions (their only
${} are powerUps.orb.X(n), drawn as icons: emitted as {orb:X:n} markers for the renderer); (2) single-return
descriptionFunction()s of techs and guns -> C functions; an expression the C cannot express (or that fails to compile)
leaves that entry for hand porting. Writes src/tech_desc_gen.c."""
import re, html, subprocess, sys, json
TJ = open('/mnt/project/tech.js', encoding='utf-8', errors='replace').read().replace('\r', '').split('\n')
BJ = open('/mnt/project/bullet.js', encoding='utf-8', errors='replace').read().replace('\r', '').split('\n')
KEEP = re.compile(r'<(?!/?(?:strong|em|span)\b)[^>]*>')   # turn 474: strong / em / span stay (the card draws them: bold, italic, colour classes); every other tag goes
def convert(s):                                   # as a browser renders it (turn 309: raw newlines are whitespace)
    s = s.replace('\\"', '"').replace("\\'", "'")
    s = re.sub(r'[ \t\r\n]+', ' ', s)                 # raw whitespace, newlines included, collapses to one space
    s = re.sub(r'<div class="circle-grid (tech|gun|field)"></div>', r'{orb:\1:0}', s)
    s = s.replace('<div class="heal-circle"></div>', '{orb:healCircle:1}')   # (turn 486: a literal .heal-circle, whatever healGiveMaxEnergy)   # (turn 486: a bare .circle-grid, no tooltip: {orb:X:0})
    s = re.sub(r'<br\s*/?>', '\n', s); s = KEEP.sub('', s)
    s = s.replace('&lt;', '\x03').replace('&gt;', '\x04').replace('&amp;', '\x05')   # (these three stay entities: the run parser reads them)
    s = html.unescape(s).replace('\x03', '&lt;').replace('\x04', '&gt;').replace('\x05', '&amp;')
    s = re.sub(r' *\n *', '\n', s)                     # spaces at a line break do not show
    return s
def cs(t): return '"' + t.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n') + '"'
def split_template(t):                       # literal / ${expr} pieces, braces balanced inside ${}
    out, i, lit = [], 0, ''
    while i < len(t):
        if t.startswith('${', i):
            d, j = 1, i + 2
            while j < len(t) and d:
                if t[j] == '{': d += 1
                elif t[j] == '}': d -= 1
                j += 1
            out.append(('lit', lit)); lit = ''; out.append(('expr', t[i + 2:j - 1].strip())); i = j
        else: lit += t[i]; i += 1
    out.append(('lit', lit)); return out
ORB = re.compile(r'powerUps\.orb\.(\w+)\((\d*)\)$')
def pre_map(e):                                   # turn 309: names with a C equivalent
    e = re.sub(r'\bm\.defense\(\)', 'm_defense()', e); e = re.sub(r'\bb\.totalBots\(\)', 'b_totalBots()', e)
    e = re.sub(r'\btech\.duplicationChance\(\)', 'tech_duplicationChance()', e)
    e = re.sub(r'\bbullet\.length\b', 'bulletCount', e); e = re.sub(r'\bpowerUp\.length\b', 'powerUpCount', e)
    e = re.sub(r'\bpowerUps\.research\.count\b', 'powerUps.researchCount', e)
    e = re.sub(r'\bpowerUps\.boost\.damage\b', 'powerUps.boostDamage', e); e = re.sub(r'\bpowerUps\.boost\.duration\b', 'powerUps.boostDuration', e)
    e = re.sub(r'\bplayer\.speed\b', 'v_mag(m.velocity)', e)
    e = re.sub(r'\btech\.wire\b(?!\.)', '0', e)             # the wire system is not ported: n-gon's tech.wire is undefined
    e = re.sub(r'\btech\.haveGunCheck\(("[^"]+")(?:,\s*(true|false))?\)', lambda m: 'tech_haveGunCheck(%s, %s)' % (m.group(1), m.group(2) or 'true'), e)
    for _ in range(3): e = re.sub(r'([\w.\[\]]+(?:\(\))?|\([^()]*\))\s*\*\*\s*([\w.\[\]]+(?:\(\))?|\([^()]*\))', r'pow(\1, \2)', e)
    return e
def tr_num(e, this_map):
    e = pre_map(e)
    e0 = e
    for k, v in this_map.items(): e = re.sub(r'\bthis\.%s\b' % re.escape(k), v, e)
    if re.search(r'\bthis\.|=>|\.length\b(?<!inventory\.length)|\bfunction\b|`|\'|"|\.segments', e): return None
    if 'powerUps.orb' in e: return None
    e = e.replace('b.inventory.length', 'b.inventoryLen').replace('===', '==').replace('!==', '!=')
    e = re.sub(r'\bMath\.max\b', 'fmax', e); e = re.sub(r'\bMath\.min\b', 'fmin', e); e = re.sub(r'\bMath\.abs\b', 'fabs', e)
    e = re.sub(r'\bMath\.PI\b', 'M_PI', e); e = re.sub(r'\bMath\.(floor|ceil|sqrt|pow|sin|cos)\b', r'\1', e)
    e = re.sub(r'\bMath\.round\b', 'js_round', e)
    for o, n in re.findall(r'\b([A-Za-z_]\w*)\.(\w+)', e):
        if o not in ('tech', 'm', 'b', 'simulation', 'level', 'techList', 'powerups', 'powerUps') and not o.startswith('techList'): return None
    if re.search(r'\b(tech|m|b|simulation|level)\.\w+\(', e): return None   # methods: by hand
    return e
def balanced(t):
    d = 0
    for ch in t:
        d += {'(': 1, ')': -1}.get(ch, 0)
        if d < 0: return False
    return d == 0
def tr_expr(e, this_map):                     # -> ('str', c) or ('num', c) or ('fix', c, digits) or None
    e = e.strip()
    m = ORB.match(e)
    if m: return ('str', cs('{orb:%s:%s}' % (m.group(1), m.group(2) or '1')))
    m = re.fullmatch(r'powerUps\.orb\.(\w+)\((.+)\)', e)           # an orb count that is an expression
    if m:
        c = tr_num(m.group(2), this_map)
        return ('orbn', m.group(1), c) if c else None
    m = re.fullmatch(r'm\.couplingDescription\((.*)\)', e)
    if m:
        c = tr_num(m.group(1) or 'm.coupling', this_map)
        return ('call', 'td_couplingDescription(o, %s)' % c) if c else None
    if e == 'powerUps.Casimir.descriptionFunction()': return ('call', 'td_casimirDescription(o)')
    if e == 'Math.initialSeed': return ('str', 'math_initialSeed')
    if re.fullmatch(r'b\.guns\[9\]\.harpoonName\(\)', e): return ('str', 'td_harpoonName()')
    m = re.fullmatch(r'b\.guns\[(6|10)\]\.nameString\((?:([\'"])([^\'"]*)\2)?\)', e)
    if m: return ('str', 'td_nameString(%s, %s)' % (m.group(1), cs(m.group(3) or '')))
    m = re.fullmatch(r'\((.*)\)\.toFixed\((\d)\)', e)
    if m and balanced(m.group(1)):                    # (expr).toFixed(n): the whole expression
        c = tr_num(m.group(1), this_map)
        return ('fix', c, m.group(2)) if c else None
    m = re.fullmatch(r'(.*?)([A-Za-z_][\w.\[\]]*)\.toFixed\((\d)\)', e)
    if m:                                             # A op B.toFixed(n): toFixed binds to B alone (a string, coerced back)
        if not m.group(1).strip(): c = tr_num(m.group(2), this_map); return ('fix', c, m.group(3)) if c else None
        c = tr_num(m.group(1) + 'JSFIXNUM(' + m.group(2) + ', ' + m.group(3) + ')', this_map)
        return ('num', c) if c else None
    m = re.fullmatch(r'(.+?)\s*\?\s*(["\'])((?:\\.|(?!\2).)*)\2\s*:\s*(["\'])((?:\\.|(?!\4).)*)\4', e)
    if m:
        c = tr_num(m.group(1), this_map)
        return ('str', '(%s) ? %s : %s' % (c, cs(convert(m.group(3))), cs(convert(m.group(5))))) if c else None
    c = tr_num(e, this_map)
    return ('num', c) if c else None
def tech_entries():
    starts = [i for i, l in enumerate(TJ) if re.match(r'^        name: *[`"]', l)]
    for k, a in enumerate(starts):
        b = starts[k + 1] if k + 1 < len(starts) else len(TJ)
        seg = '\n'.join(TJ[a:b])
        props = {pm.group(1): pm.group(2) for pm in re.finditer(r'\n        (\w+): (-?\d+(?:\.\d+)?),', seg)}
        tm = re.search(r'\n        description: *`((?:\\.|[^`])*)`', seg, re.S)
        fm = re.search(r'\n        descriptionFunction\s*\(\)\s*\{\n(.*?)\n        \}', seg, re.S)
        qm = re.search(r'\n        description: *"((?:\\.|[^"\\])*)"', seg)   # turn 477: the 225 double-quoted descriptions (197 with markup) were skipped
        qs = re.sub(r'\\(.)', lambda e: e.group(1), qm.group(1)).replace('`', '\\`').replace('${', '\\${') if qm else None
        yield k, ('template', tm.group(1)) if tm else (('function', fm.group(1)) if fm else (('template', qs) if qm else (None, None))), props
def gun_entries():
    for i, l in enumerate(BJ):
        if re.match(r'^            name: "[^"]+",', l):
            g = len([1 for j in range(i) if re.match(r'^            name: "[^"]+",', BJ[j])])
            for j in range(i, i + 40):
                if re.match(r'^            descriptionFunction\(\)\s*\{', BJ[j]):
                    k = j + 1; body = []
                    while not re.match(r'^            \}', BJ[k]): body.append(BJ[k]); k += 1
                    yield g, '\n'.join(body); break
def gen_body(fname, body, this_map):              # turn 309: multi-statement descriptionFunction bodies
    global LOCAL_STR
    LOCAL_STR = {}; nums = dict(this_map)
    raw, st, cur = body.split('\n'), [], ''
    for l in raw:
        cur = (cur + '\n' + l.strip()) if cur else l.strip()
        if cur.count('`') % 2 == 0: st.append(cur); cur = ''
    if cur: st.append(cur)
    st = [re.sub(r'\s*//[^`\n]*$', '', l) if '`' not in l.split('//')[-1] else l for l in st]
    st = [l.rstrip(';') for l in st if l and not l.startswith('//')]
    out, strs = [], []
    def num(e):
        e = re.sub(r'\bbuild\.isExperimentSelection\b', 'build.isExperimentSelection', e)   # (turn 482: was 0; the paused-only controls need it)
        e = re.sub(r'\bNumber\.isFinite\b', 'isfinite', e)
        return tr_num(e, nums)
    def tmpl_into(var, t):
        t = re.sub(r'<button[^>]*onclick="tech\.inputHTML\.(\w+)\(this\)"[^>]*>\s*<strong class=\'([\w-]+)\'>([^<]*)</strong>\s*</button>', r'{btn:\1:\2:\3}', t)   # (turn 482) tech.inputHTML's controls as markers
        t = re.sub(r'<input class="tech-slider" type="range"(?: name="\w+")? min="([\d.]+)" max="([\d.]+)" step="([\d.]+)" value="([^"]*)" oninput="tech\.inputHTML\.(\w+)\(this\)"[^>]*>', r'{rng:\5:\1:\2:\3:\4}<br>', t)
        r = gen_pieces(t, nums, var)
        if r[0] is None: raise ValueError(r[1])
        out.extend(r[0])
    try:
        for l in st:
            m = re.fullmatch(r'(?:let|const) (\w+) = `((?:\\.|[^`])*)`', l)
            if m: v = m.group(1); out.append('    char %s_s[1024] = ""; TDBuf %s = { %s_s, sizeof %s_s, 0 };' % (v, v, v, v)); tmpl_into('&' + v, m.group(2)); LOCAL_STR[v] = v + '_s'; strs.append(v); continue
            m = re.fullmatch(r'(?:let|const) (\w+) = ""', l)
            if m: v = m.group(1); out.append('    char %s_s[1024] = ""; TDBuf %s = { %s_s, sizeof %s_s, 0 };' % (v, v, v, v)); LOCAL_STR[v] = v + '_s'; strs.append(v); continue
            m = re.fullmatch(r'(\w+) \+= `((?:\\.|[^`])*)`', l)
            if m and m.group(1) in strs: tmpl_into('&' + m.group(1), m.group(2)); continue
            m = re.fullmatch(r'(?:if \((.+)\) )?(\w+) = `((?:\\.|[^`])*)`', l)
            if m and m.group(2) in strs:
                c = num(m.group(1)) if m.group(1) else '1'
                if c is None: raise ValueError(l)
                v = m.group(2); out.append('    if (%s) { %s.k = 0; %s_s[0] = 0;' % (c, v, v)); tmpl_into('&' + v, m.group(3)); out.append('    }'); continue
            m = re.fullmatch(r'(?:let|const) (\w+) = (.+?) \? `((?:\\.|[^`])*)` : (?:""|\'\')', l)
            if m:
                c = num(m.group(2)); v = m.group(1)
                if c is None: raise ValueError(l)
                out.append('    char %s_s[1024] = ""; TDBuf %s = { %s_s, sizeof %s_s, 0 };' % (v, v, v, v)); out.append('    if (%s) {' % c); tmpl_into('&' + v, m.group(3)); out.append('    }'); LOCAL_STR[v] = v + '_s'; strs.append(v); continue
            m = re.fullmatch(r'(?:let|const) (\w+) = (.+)', l)
            if m:
                c = num(m.group(2))
                if c is None: raise ValueError(l)
                out.append('    double %s = %s;' % (m.group(1), c)); nums[m.group(1)] = m.group(1); continue
            m = re.fullmatch(r'if \((.+)\) (\w+) = (.+)', l)
            if m and m.group(2) in nums:
                c, e = num(m.group(1)), num(m.group(3))
                if c is None or e is None: raise ValueError(l)
                out.append('    if (%s) %s = %s;' % (c, m.group(2), e)); continue
            m = re.fullmatch(r'(tech\.\w+) = (.+)', l)               # a side effect on tech (n-gon does it when it draws the card)
            if m:
                e = num(m.group(2))
                if e is None: raise ValueError(l)
                out.append('    %s = %s;' % (m.group(1), e)); continue
            m = re.fullmatch(r'if \((.+)\) \{', l)
            if m:
                c = num(m.group(1))
                if c is None: raise ValueError(l)
                out.append('    if (%s) {' % c); continue
            if l in ('} else {',): out.append('    } else {'); continue
            if l == '}': out.append('    }'); continue
            m = re.fullmatch(r'return `((?:\\.|[^`])*)`((?: \+ \w+)*)', l)
            if m:
                tmpl_into('o', m.group(1))
                for v in re.findall(r'\+ (\w+)', m.group(2) or ''):
                    if v not in strs: raise ValueError(l)
                    out.append('    td_lit(o, %s_s);' % v)
                out.append('    return;'); continue
            m = re.fullmatch(r'return (\w+)', l)
            if m and m.group(1) in strs: out.append('    td_lit(o, %s_s); return;' % m.group(1)); continue
            raise ValueError(l)
    except ValueError as ex:
        return None, str(ex)
    return 'static void %s(TDBuf *o) {\n%s\n}\n' % (fname, '\n'.join(out)), None
def body_to_template(body):
    t = ' '.join(l.strip() for l in body.split('\n') if l.strip() and not l.strip().startswith('//'))
    t = re.sub(r'\s*//[^`]*$', '', t)
    m = re.fullmatch(r'return\s*`((?:\\.|[^`])*)`;?', t)
    return m.group(1) if m else None
def template_pieces(template):                    # [(lit, text) | (expr, js)] after converting the WHOLE template
    exprs, out = [], ''
    for kind, v in split_template(template):
        if kind == 'lit': out += v
        else: out += '\x01%d\x02' % len(exprs); exprs.append(v)
    out = convert(out)                                # tags (and any ${} inside them) go, as in the browser
    res = []
    for part in re.split(r'(\x01\d+\x02)', out):
        m = re.fullmatch(r'\x01(\d+)\x02', part)
        if m: res.append(('expr', exprs[int(m.group(1))]))
        elif part: res.append(('lit', part))
    return res
def gen_pieces(template, this_map, var='o'):
    parts = []
    for kind, v in template_pieces(template):
        if kind == 'lit': parts.append('    td_lit(%s, %s);' % (var, cs(v))); continue
        if v in LOCAL_STR: parts.append('    td_lit(%s, %s);' % (var, LOCAL_STR[v])); continue
        v = re.sub(r'^tech\.wire \? (.+?) : (?=[^?]+$)', '', v.strip()) if v.strip().startswith('tech.wire ?') else v   # (wire absent: the else)
        sub = piece_seq(v, this_map, var)
        if sub is not None: parts.extend(sub); continue
        r = tr_expr(v, this_map)
        if r is None: return None, v
        if r[0] == 'str': parts.append('    td_lit(%s, %s);' % (var, r[1]))
        elif r[0] == 'num': parts.append('    td_num(%s, (double)(%s));' % (var, r[1]))
        elif r[0] == 'fix': parts.append('    td_fix(%s, (double)(%s), %s);' % (var, r[1], r[2]))
        elif r[0] == 'orbn': parts.append('    td_lit(%s, "{orb:%s:"); td_num(%s, (double)(%s)); td_lit(%s, "}");' % (var, r[1], var, r[2], var))
        elif r[0] == 'call': parts.append('    %s;' % r[1].replace('(o', '(' + var, 1))
    return parts, None
def top_split(e, sep):                             # split at a top-level separator (outside () [] {} `` "")
    out, d, q, cur, i = [], 0, None, '', 0
    while i < len(e):
        ch = e[i]
        if q:
            cur += ch
            if ch == '\\': cur += e[i + 1]; i += 2; continue
            if ch == q: q = None
        elif ch in '`"\'': q = ch; cur += ch
        elif ch in '([{': d += 1; cur += ch
        elif ch in ')]}': d -= 1; cur += ch
        elif d == 0 and e.startswith(sep, i): out.append(cur); cur = ''; i += len(sep); continue
        else: cur += ch
        i += 1
    out.append(cur); return out
def piece_seq(v, this_map, var):                   # a ternary or a + chain whose parts are strings: emitted as pieces
    v = v.strip()
    while v.startswith('(') and v.endswith(')') and top_split(v[1:-1], '?') == [v[1:-1]] and len(top_split(v[1:-1], '+')) == 1 and v.count('(') == 1: v = v[1:-1].strip()
    q = top_split(v, ' ? ')
    if len(q) == 2:
        br = top_split(q[1], ' : ')
        if len(br) == 2:
            c = tr_num(q[0], this_map)
            a, b = one_piece(br[0], this_map, var), one_piece(br[1], this_map, var)
            if c and a is not None and b is not None:
                return ['    if (%s) {' % c] + a + ['    } else {'] + b + ['    }']
        return None
    plus = top_split(v, ' + ')
    if len(plus) > 1 and any(re.match(r'\s*(powerUps\.orb|`|"|\')', x) for x in plus):
        out = []
        for x in plus:
            r = one_piece(x, this_map, var)
            if r is None: return None
            out += r
        return out
    return None
def one_piece(x, this_map, var):
    x = x.strip()
    m = re.fullmatch(r'`((?:\\.|[^`])*)`', x, re.S)
    if m: r = gen_pieces(m.group(1), this_map, var); return r[0]
    m = re.fullmatch(r'(["\'])((?:\\.|(?!\1).)*)\1', x)
    if m: return ['    td_lit(%s, %s);' % (var, cs(convert(m.group(2))))]
    sub = piece_seq(x, this_map, var)
    if sub is not None: return sub
    r = tr_expr(x, this_map)
    if r is None: return None
    if r[0] == 'str': return ['    td_lit(%s, %s);' % (var, r[1])]
    if r[0] == 'num': return ['    td_num(%s, (double)(%s));' % (var, r[1])]
    if r[0] == 'fix': return ['    td_fix(%s, (double)(%s), %s);' % (var, r[1], r[2])]
    if r[0] == 'orbn': return ['    td_lit(%s, "{orb:%s:"); td_num(%s, (double)(%s)); td_lit(%s, "}");' % (var, r[1], var, r[2], var)]
    if r[0] == 'call': return ['    %s;' % r[1].replace('(o', '(' + var, 1)]
    return None
LOCAL_STR = {}
def gen_fn(fname, template, this_map):
    parts, bad = gen_pieces(template, this_map)
    if parts is None: return None, bad
    return 'static void %s(TDBuf *o) {\n%s\n}\n' % (fname, '\n'.join(parts)), None
def gen_fn_OLD(fname, template, this_map):
    parts = []
    for kind, v in split_template(template):
        if kind == 'lit':
            if v: parts.append('    TD_LIT(%s);' % cs(convert(v)))
        else:
            r = tr_expr(v, this_map)
            if r is None: return None, v
            if r[0] == 'str': parts.append('    TD_LIT(%s);' % r[1])
            elif r[0] == 'num': parts.append('    TD_NUM(%s);' % r[1])
            elif r[0] == 'orbn': parts.append('    TD_LIT("{orb:%s:"); TD_NUM(%s); TD_LIT("}");' % (r[1], r[2]))
            elif r[0] == 'call': parts.append('    %s;' % r[1])
            else: parts.append('    TD_FIX(%s, %s);' % (r[1], r[2]))
    return 'static void %s(TDBuf *o) {\n%s\n}\n' % (fname, '\n'.join(parts)), None
skip = set(tuple(x) for x in json.loads(open('/tmp/td_skip.json').read())) if len(sys.argv) > 1 and sys.argv[1] == '--retry' else set()
tmpl, fns, manual = {}, {}, []
srcs = {}; extra = set()
for k, (kind, text), props in tech_entries():
    if kind == 'template':
        out, ok = '', True
        for knd, v in split_template(text):
            if knd == 'lit': out += convert(v)
            else:
                om = ORB.match(v.strip())
                if not om: ok = False; break
                out += '{orb:%s:%s}' % (om.group(1), om.group(2) or '1')
        if not ok: manual.append(('tech', k, 'template expr')); continue
        tmpl[k] = cs(re.sub(r' *\n *', '\n', out).strip())
    elif kind == 'function':
        t = body_to_template(text)
        if t is None:
            if ('tech', k) in skip: manual.append(('tech', k, 'compile')); continue
            tm = dict(props); tm.update({'count': 'techList[%d].count' % k, 'frequency': 'techList[%d].frequency' % k, 'maxCount': 'techList[%d].maxCount' % k, 'isLost': 'techList[%d].isLost' % k})   # (turn 309: the literal count: 0 overwrote it)
            c, bad = gen_body('td_tech_%d' % k, text, tm)
            if c is None: manual.append(('tech', k, 'multi: ' + bad[:60])); continue
            fns[('tech', k)] = c; srcs['tech:%d' % k] = {'body': text, 'props': props}
            extra.update(re.findall(r'\b(simulation|level)\.(\w+)', c))
            continue
        if ('tech', k) in {tuple(x) for x in skip}: manual.append(('tech', k, 'compile')); continue
        tm = dict(props); tm.update({'count': 'techList[%d].count' % k, 'frequency': 'techList[%d].frequency' % k, 'maxCount': 'techList[%d].maxCount' % k, 'isLost': 'techList[%d].isLost' % k})   # (turn 309: the literal count: 0 overwrote it)
        tm['removeAmmo()'] = '((tech.isRailGun ? 5 : 1) * (2 + 2 * techList[%d].count))' % k
        c, bad = gen_fn('td_tech_%d' % k, t, tm)
        if c is None: manual.append(('tech', k, bad[:60])); continue
        fns[('tech', k)] = c; srcs['tech:%d' % k] = {'t': t, 'props': props}
        extra.update(re.findall(r'\b(simulation|level)\.(\w+)', c))
for g, body in gun_entries():
    t = body_to_template(body)
    if t is None: manual.append(('gun', g, 'multi-statement')); continue
    if ('gun', g) in {tuple(x) for x in skip}: manual.append(('gun', g, 'compile')); continue
    tm = {p: 'b.guns[%d].%s' % (g, p) for p in ('ammoPack', 'defaultAmmoPack', 'ammo', 'name', 'lensDamageOn', 'arcRange')}
    c, bad = gen_fn('td_gun_%d' % g, t, tm)
    if c is None: manual.append(('gun', g, bad[:60])); continue
    fns[('gun', g)] = c; srcs['gun:%d' % g] = {'t': t, 'props': {}}
    extra.update(re.findall(r'\b(simulation|level)\.(\w+)', c))
with open(__import__('os').environ.get('TDG_OUT', 'src/tech_desc_gen.c'), 'w', encoding='utf-8') as f:
    f.write('/* tech_desc_gen.c -- GENERATED by tools/gen_tech_desc.py from tech.js / bullet.js (turn 308). Do not edit.\n'
            ' * n-gon\'s live descriptions: the static templates ({orb:kind:n} = powerUps.orb icons) and the single-return\n'
            ' * descriptionFunction()s of techs and guns, evaluated against the current game state. */\n')
    f.write('#include "tech_desc.h"\n\n')
    f.write('const char *const TD_TEMPLATE[JS_TD_TECHS] = {\n')
    for k in range(544): f.write('    %s,\n' % tmpl.get(k, 'NULL'))
    f.write('};\n\n')
    for key in sorted(fns): f.write(fns[key])
    f.write('\nvoid (*const TD_TECH_FN[JS_TD_TECHS])(TDBuf *) = {\n')
    for k in range(544): f.write('    %s,\n' % ('td_tech_%d' % k if ('tech', k) in fns else 'NULL'))
    f.write('};\nvoid (*const TD_GUN_FN[JS_TD_GUNS])(TDBuf *) = {\n')
    for g in range(12): f.write('    %s,\n' % ('td_gun_%d' % g if ('gun', g) in fns else 'NULL'))
    f.write('};\n')
json.dump(manual, open('/tmp/td_manual.json', 'w'))
HAND_CHECKED = (23, 56, 57, 59, 94, 150, 152, 160, 198, 203, 230, 350, 360)   # (turn 310) the hand ports Node can replay
for k, (kind, text), props in tech_entries():
    if k in HAND_CHECKED and kind == 'function': srcs['tech:%d' % k] = {'body': text, 'props': props, 'hand': True}
json.dump(srcs, open('/tmp/td_srcs.json', 'w'))
with open(__import__('os').environ.get('TDG_OUT', 'src/tech_desc_gen.c'), 'a', encoding='utf-8') as f:   # the extra state for the Node cross-check
    f.write('\nvoid td_dump_extra(FILE *o) {\n')
    for ob, fl in sorted(extra): f.write('    fprintf(o, "\\"%s.%s\\": %%.17g, ", (double)%s.%s);\n' % (ob, fl, ob, fl))
    f.write('}\n')
print('templates %d, generated functions %d (techs %d, guns %d), manual %d' % (len(tmpl), len(fns), sum(1 for x in fns if x[0] == 'tech'), sum(1 for x in fns if x[0] == 'gun'), len(manual)))
