#!/usr/bin/env python3
"""project_audit.py — project-wide JS->C conversion fidelity.

Generalises the boss audit (tools/boss_audit.py) from spawn.js to EVERY ported
file. For each JS source it:

  1. Extracts every method of the file's top-level object (`const m = {...}`,
     `const b = {...}`, ...) with a string/comment/template-literal-aware brace
     matcher.
  2. Extracts every C function in the paired .c file and builds a call-graph
     over it, following plain calls, function-pointer assignments
     (doFn=/onDamage=/onDeath=/onHit=), and file-scope const arrays.
  3. Maps each JS method to its C counterpart by trying the file's prefixes in
     both camelCase and snake_case forms.
  4. For a mapped method, computes the transitive closure of C functions
     reachable from it and measures how many of the JS method's LOGIC constants
     appear anywhere in that closure.

Constant classification (carried over from boss_audit v3.1, each fix validated):
  - commented-out JS is stripped (dead code is not a port gap)
  - constants on ctx/fill/stroke/arc lines are DRAW, not logic
  - locals used only on draw lines are draw anchors; their declarations too
  - 0/1/2/100 are excluded as structurally ambiguous

Methods are additionally bucketed as GAMEPLAY vs DOM/DRAW. A JS method whose
body is dominated by document./ctx./innerHTML is presentation code that the C
core intentionally omits; counting it as an unported gap would misrepresent the
port, so it is reported separately rather than silently dropped.
"""
import re, os, sys, json

UP = "/mnt/user-data/uploads"
SRC = "/home/claude/n-gon-c/src"

# js file -> (c file, [c prefixes to try])
PAIRS = [
    ("spawn.js",      "spawn.c",      ["spawn"]),
    ("player.js",     "player.c",     ["m", "field", "player", "p"]),
    ("mob.js",        "mob.c",        ["mob", "mobs", "status"]),
    ("bullet.js",     "bullet.c",     ["b", "harpoon", "wave", "grenade", "bullet"]),
    ("powerup.js",    "powerup.c",    ["powerups", "powerup", "effect", "pu"]),
    ("simulation.js", "simulation.c", ["simulation", "sim", "dq"]),
    ("level.js",      "level.c",      ["level", "map", "set"]),
    ("engine.js",     "physics.c",    ["physics", "world", "body", "poly", "seg", "query", "map"]),
    ("tech.js",       "tech.c",       ["tech", "effect", "t"]),
    ("lore.js",       "lore.c",       ["lore"]),   # turn 113
]

# ---------------- JS side ----------------
def js_methods(text):
    """Every `name(args) {` at 4-space indent -> brace-matched body."""
    out = {}
    # NB: the arg list must be scanned with balanced parens, not `[^)]*`.
    # 19 of bullet.js's 74 methods (explosion, laser, drone, iceIX, every bot)
    # carry default params like `= { x: p.x + 50 * (Math.random() - 0.5) }`,
    # and the naive regex silently skipped every one of them.
    for m in re.finditer(r'\n    ([a-zA-Z_]\w*)\s*\(', text):
        name = m.group(1)
        if name in ('if','for','while','switch','function','catch','else','return'):
            continue
        k = m.end() - 1
        depth = 0
        while k < len(text):
            if text[k] == '(': depth += 1
            elif text[k] == ')':
                depth -= 1
                if depth == 0: break
            k += 1
        if not re.match(r'\s*\{', text[k+1:k+6]):
            continue
        start = m.start() + 1
        i = text.index('{', k)
        depth = 0; instr = None; esc = False; comment = None; j = i
        while j < len(text):
            c = text[j]; c2 = text[j:j+2]
            if esc: esc = False; j += 1; continue
            if comment == 'line':
                if c == '\n': comment = None
            elif comment == 'block':
                if c2 == '*/': comment = None; j += 2; continue
            elif instr:
                if c == '\\': esc = True
                elif c == instr: instr = None
            elif c2 == '//': comment = 'line'; j += 2; continue
            elif c2 == '/*': comment = 'block'; j += 2; continue
            elif c in '"\'`': instr = c
            elif c == '{': depth += 1
            elif c == '}':
                depth -= 1
                if depth == 0:
                    out[name] = text[start:j+1]; break
            j += 1
    return out

DRAW_RE = re.compile(
    r'ctx\.|fillStyle|strokeStyle|drawImage|beginPath|arc\(|moveTo|lineTo|'
    r'globalAlpha|fillText|lineWidth|shadowBlur|createRadial|createLinear|addColorStop|'
    r'fillRect|strokeRect|\.fill\(\)|\.stroke\(\)|setLineDash|closePath|'
    r'bezierCurveTo|quadraticCurveTo|save\(\)|restore\(\)|\.fill\s*=|stroke\s*=|'
    r'drawList|canvas|measureText|globalCompositeOperation|'
    r'dmgNumbers|displayHealth|makeTextLog|inGameConsole|splashReturn|'
    r'flashEffect|drawStringSoft|ephemera\.|circleFlare|drawText|'
    r'setTimeout|requestAnimationFrame')
DOM_RE = re.compile(
    r'document\.|innerHTML|getElementById|querySelector|createElement|'
    r'appendChild|addEventListener|style\.|classList|localStorage|\.value\s*=')

def draw_only_locals(body):
    lines = body.split('\n'); decls = {}
    for i, l in enumerate(lines):
        mm = re.match(r'\s*(?:let|const|var)\s+([A-Za-z_]\w*)\s*=', l)
        if mm: decls.setdefault(mm.group(1), i)
    out = set()
    for name, di in decls.items():
        uses = [i for i, l in enumerate(lines)
                if i != di and re.search(rf'(?<![\w.]){re.escape(name)}(?![\w])', l)]
        if uses and all(DRAW_RE.search(lines[i]) for i in uses):
            out.add(name)
    return out

# Verified by reading (turn 111): these build draft-UI markup into a local and
# return it, so the return site carries no HTML for a pattern match to see.
# Listed explicitly rather than widening the regex, which risked catching real
# accumulators elsewhere.
MARKUP_BUILDERS = {'researchText', 'researchAndCancelText'}

def _returns_only_markup(body):
    """True when EVERY return in a method yields an HTML string.

    powerup.js's eleven *Text methods build draft-UI cards. They branch on
    tech/level state, so a keyword count sees `tech.` and calls them gameplay
    (turn 111) — but the branches only choose WHICH markup to emit. What a
    method RETURNS classifies it better than what it mentions."""
    rets = re.findall(r'return\s+(.{0,40})', body, re.S)
    if not rets: return False
    markup = 0
    for r in rets:
        r = r.lstrip()
        if r.startswith('`<') or r.startswith('"<') or r.startswith("'<"):
            markup += 1
        elif r.startswith('`') and '<div' in r:
            markup += 1
    return markup == len(rets)

def classify(body, name=''):
    """-> (logic_constants, draw_constants, kind); kind in gameplay|dom|draw|trivial"""
    logic, draw = set(), set()
    dl = draw_only_locals(body)
    name_is_draw = name.startswith('draw')
    if name in MARKUP_BUILDERS or _returns_only_markup(body):
        # classify() returns (logic, draw, kind) — an early bare string
        # unpacked as three characters and printed the label as "m".
        return set(), set(), 'dom'

    nlines = dom_lines = draw_lines = code_lines = 0
    draw_depth = 0        # >0 while inside a multi-line draw/DOM call
    for raw in body.split('\n'):
        line = re.sub(r'//.*', '', raw)            # dead code is not a gap
        if not line.strip(): continue
        code_lines += 1
        opens_draw = bool(DRAW_RE.search(line))
        opens_dom = bool(DOM_RE.search(line))
        # A call like `simulation.drawList.push({ x: .., radius: .., color: })`
        # spans six lines and only the FIRST carries the keyword. Line-by-line
        # classification put its radius/time/colour numbers in the LOGIC set,
        # which is why statusDoT scored 20% while being behaviourally complete
        # (turn 107). Track bracket depth so the whole block counts as draw.
        d = opens_draw or draw_depth > 0
        is_dom = opens_dom or draw_depth > 0
        if draw_depth > 0 or opens_draw or opens_dom:
            draw_depth += line.count('(') + line.count('{') + line.count('[')
            draw_depth -= line.count(')') + line.count('}') + line.count(']')
            if draw_depth < 0: draw_depth = 0
        if d: draw_lines += 1
        if is_dom: dom_lines += 1
        if not d:
            mm = re.match(r'\s*(?:let|const|var)\s+([A-Za-z_]\w*)\s*=', line)
            if mm and mm.group(1) in dl: d = True
        for c in re.findall(r'(?<![\w.])(\d+\.\d+|\d{2,})(?![\w.])', line):
            if c in ('0','1','2','100'): continue
            (draw if d else logic).add(norm_num(c))
    kind = 'gameplay'
    if name_is_draw: kind = 'draw'
    elif code_lines:
        if dom_lines / code_lines > 0.4: kind = 'dom'
        elif draw_lines / code_lines > 0.35: kind = 'draw'
    if code_lines <= 2 and not logic:
        kind = 'trivial'          # empty stub / one-line delegation
    return logic, draw - logic, kind

# ---------------- C side ----------------
def strip_c(s):
    out = []; i = 0; n = len(s)
    while i < n:
        c = s[i]; c2 = s[i:i+2]
        if c2 == '//':
            while i < n and s[i] != '\n': i += 1
        elif c2 == '/*':
            i += 2
            while i + 1 < n and s[i:i+2] != '*/': i += 1
            i += 2
        elif c == '"':
            out.append('""'); i += 1
            while i < n and s[i] != '"':
                if s[i] == '\\': i += 1
                i += 1
            i += 1
        elif c == "'":
            out.append("''"); i += 1
            while i < n and s[i] != "'":
                if s[i] == '\\': i += 1
                i += 1
            i += 1
        else:
            out.append(c); i += 1
    return ''.join(out)

# A HARDCODED RETURN-TYPE WHITELIST silently hides any function returning a
# type not on the list. simulation_checkLineIntersection returns `LineHit` and
# read NOT PORTED for eight turns while sitting compiled in the binary
# (turn 109). Match any identifier-shaped return type instead, and exclude the
# control keywords that would otherwise look like one.
CKEYWORDS = r'(?!(?:if|for|while|switch|return|else|do|sizeof)\b)'
CFUNC = (r'(?:^|\n)[ \t]*(?:static\s+)?(?:const\s+)?(?:unsigned\s+)?'
         + CKEYWORDS + r'([A-Za-z_]\w*)\s*\**\s*'
         r'(?!(?:if|for|while|switch|return|else|do|sizeof)\b)'
         r'([a-zA-Z_]\w*)\s*\([^;{]*\)\s*\{')

def c_functions(raw, clean):
    """name -> (body, body). Bodies are sliced from the SAME (clean) text the
    brace matching ran on — slicing raw with clean offsets desynchronises them
    because strip_c shrinks the text. Clean is also the better source for
    constants: comments (dead code) and string contents (colour literals) are
    already removed."""
    out = {}
    for m in re.finditer(CFUNC, clean):
        name = m.group(2)        # group 1 is now the return type
        i = m.end() - 1; d = 0
        for j in range(i, len(clean)):
            if clean[j] == '{': d += 1
            elif clean[j] == '}':
                d -= 1
                if d == 0:
                    body = clean[m.start():j+1]
                    out[name] = (body, body); break
    return out

def const_arrays(raw):
    out = {}
    for m in re.finditer(r'static\s+const\s+\w+\s*\**\s*(\w+)\s*\[[^\]]*\]\s*=\s*\{', raw):
        name = m.group(1); i = m.end() - 1; d = 0
        for j in range(i, len(raw)):
            if raw[j] == '{': d += 1
            elif raw[j] == '}':
                d -= 1
                if d == 0:
                    out[name] = raw[m.start():j+1]; break
    return out

def snake(name):
    return re.sub(r'(?<!^)(?=[A-Z])', '_', name).lower()

def norm_num(x):
    """150 and 150.0 are the same constant; compare canonically."""
    try:
        f = float(x)
    except ValueError:
        return x
    return repr(int(f)) if f == int(f) else repr(f)

def c_consts(text):
    text = re.sub(r'//.*', '', text)
    return set(norm_num(x) for x in
               re.findall(r'(?<![\w.])(\d+\.\d+|\d{2,})(?![\w.])', text))

# ---------------- project-wide function + array tables ----------------
PROJECT_FUNCS = {}
PROJECT_ARRAYS = {}
PROJECT_CONSTS = set()
def build_project_tables():
    for fn in sorted(os.listdir(SRC)):
        if not fn.endswith('.c'): continue
        raw = open(os.path.join(SRC, fn), encoding='utf-8', errors='ignore').read()
        cl = strip_c(raw)
        for k, v in c_functions(raw, cl).items():
            PROJECT_FUNCS.setdefault(k, v)
        for k, v in const_arrays(raw).items():
            PROJECT_ARRAYS.setdefault(k, v)
        PROJECT_CONSTS.update(c_consts(cl))

# ---------------- audit one pair ----------------
def audit_pair(js_file, c_file, prefixes):
    jp = os.path.join(UP, js_file)
    if not os.path.exists(jp): return None
    jtext = open(jp, encoding='utf-8', errors='ignore').read()
    methods = js_methods(jtext)
    if not methods: return None

    if not c_file or not os.path.exists(os.path.join(SRC, c_file)):
        return dict(js=js_file, c=c_file, total=len(methods), ported=0,
                    gameplay=len(methods), gp_ported=0, hits=0, consts=0, hits_file=0, rows=[])

    craw = open(os.path.join(SRC, c_file), encoding='utf-8', errors='ignore').read()
    cclean = strip_c(craw)
    own = c_functions(craw, cclean)          # functions defined in the paired file
    funcs = dict(PROJECT_FUNCS)              # project-wide: closures may cross files
    funcs.update(own)
    arrays = dict(PROJECT_ARRAYS)
    arrays.update(const_arrays(craw))
    names = set(funcs)
    own_names = set(own)

    graph = {}
    for nm, (_, cb) in funcs.items():
        callees = {c for c in re.findall(r'([a-zA-Z_]\w*)\s*\(', cb) if c in names and c != nm}
        for a in re.findall(r'(?:doFn|onDamage|onDeath|onHit|modeDo|enter|fire|grenadeFn|chooseFireMethod|fn)\s*=\s*([a-zA-Z_]\w*)', cb):
            if a in names: callees.add(a)
        graph[nm] = callees

    # candidate C names for a JS method
    # HOISTED CLOSURES. The JS pushes an `effect()` closure inside the object
    # it appends (status effects, ephemera); the C hoists that body into one
    # shared dispatcher. No call edge exists from the pusher to the dispatcher
    # — the dispatcher is invoked by the per-cycle loop — so the graph closure
    # cannot reach it, and the pusher scores as if its effect body were
    # missing. statusDoT read 20% with every mechanic ported (turn 107).
    # These are structural JS->C shape changes, listed explicitly so they are
    # auditable rather than hidden behind a looser closure depth.
    COMPANIONS = {
        'statusDoT':  ['status_effect_tick'],
        'statusStun': ['status_effect_tick'],
        'statusSlow': ['status_effect_tick', 'mobs_applySlow'],
    }

    def candidates(jsname):
        cands = []
        for p in prefixes:
            cands += [f"{p}_{jsname}", f"{p}_{snake(jsname)}"]
        cands += [jsname, snake(jsname)]
        pref = [c for c in cands if c in own_names]
        out = pref if pref else [c for c in cands if c in names]
        for extra in COMPANIONS.get(jsname, []):
            if extra in names and extra not in out: out.append(extra)
        return out

    # Depth-bounded closure. Unbounded cross-file traversal lets a method reach
    # the whole engine (median closure 48 fns) and over-credits it. Depth 2 —
    # the method, its own helpers, and the shared infrastructure those call —
    # was calibrated against the independently-validated boss audit: it
    # reproduces that result (56 vs 55 real bosses) where unbounded gives 63.
    MAX_DEPTH = 2
    def closure(seed):
        seen = set(seed); frontier = set(seed)
        for _ in range(MAX_DEPTH):
            nxt = set()
            for f in frontier: nxt |= graph.get(f, set())
            nxt -= seen
            if not nxt: break
            seen |= nxt; frontier = nxt
        return seen

    rows = []
    ported = gp_ported = gameplay = 0
    tot_hits = tot_consts = tot_hits_file = 0
    file_consts = PROJECT_CONSTS
    for name, body in sorted(methods.items()):
        logic, draw, kind = classify(body, name)
        cands = candidates(name)
        if kind == 'gameplay': gameplay += 1
        if not cands:
            rows.append((name, kind, None, 0, len(logic), 0))
            continue
        ported += 1
        if kind == 'gameplay': gp_ported += 1
        seed = set(cands)
        for nm in names:                      # helpers named after the method
            if nm.startswith(name + '_') or any(nm.startswith(f"{c}_") for c in cands):
                seed.add(nm)
        reach = closure(seed)
        text = ''.join(funcs[f][0] for f in reach)
        for aname, abody in arrays.items():   # const data the closure indexes
            if aname in text: text += abody
        cc = c_consts(text)
        # NOTE (turn 119): JS-side callee attribution was tried here and
        # REVERTED. Turn 118 concluded targetedNail/targetedBlock/soundBot were
        # "delegating methods scored against callee constants" — that came from
        # a bad probe (a raw brace scan that stopped at a DEFAULT PARAMETER's
        # `{`, so soundBot looked like one line when js_methods correctly reads
        # 11250 chars and 28 of its own constants). Crediting callees only
        # lowered every score, because it adds JS constants without giving the
        # C side matching reach. The low scores are real; see below.
        hit = sum(1 for x in logic if x in cc)
        hit_file = sum(1 for x in logic if x in file_consts)
        if kind == 'gameplay':
            tot_hits += hit; tot_consts += len(logic); tot_hits_file += hit_file
        rows.append((name, kind, round(100*hit/len(logic)) if logic else 100,
                     hit, len(logic), hit_file))
    return dict(js=js_file, c=c_file, total=len(methods), ported=ported,
                gameplay=gameplay, gp_ported=gp_ported,
                hits=tot_hits, consts=tot_consts, hits_file=tot_hits_file, rows=rows)

# ---------------- run ----------------
if __name__ == '__main__':
    verbose = '-v' in sys.argv
    build_project_tables()
    print(f"(project-wide call graph: {len(PROJECT_FUNCS)} C functions across all .c files)\n")
    results = []
    for js, c, pfx in PAIRS:
        r = audit_pair(js, c, pfx)
        if r: results.append(r)

    print(f"{'JS file':15} {'C file':14} {'methods':>9} {'ported':>7} "
          f"{'gameplay':>9} {'gp ported':>10} {'logic-const fidelity':>21}")
    print("-" * 92)
    T = dict(total=0, ported=0, gameplay=0, gp_ported=0, hits=0, consts=0, hits_file=0)
    for r in results:
        for k in T: T[k] += r[k]
        # a handful of constants is not a measurement; suppress the percentage
        fid = (f"{100*r['hits']/r['consts']:3.0f}% - {100*r['hits_file']/r['consts']:3.0f}%"
               if r['consts'] >= 10 else f"n/a ({r['consts']} consts)")
        pres = f"{100*r['gp_ported']/r['gameplay']:.0f}%" if r['gameplay'] else "n/a"
        print(f"{r['js']:15} {str(r['c']):14} {r['total']:9} {r['ported']:7} "
              f"{r['gameplay']:9} {r['gp_ported']:6} {pres:>4} {fid:>21}")
    print("-" * 92)
    gp_pres = 100*T['gp_ported']/T['gameplay'] if T['gameplay'] else 0
    fid = 100*T['hits']/T['consts'] if T['consts'] else 0
    print(f"{'PROJECT':15} {'':14} {T['total']:9} {T['ported']:7} "
          f"{T['gameplay']:9} {T['gp_ported']:6} {gp_pres:3.0f}% "
          f"{fid:>13.0f}%  ({T['hits']}/{T['consts']})")
    print()
    print(f"  gameplay methods present in C : {T['gp_ported']}/{T['gameplay']} = {gp_pres:.0f}%")
    fid_hi = 100*T['hits_file']/T['consts'] if T['consts'] else 0
    print(f"  logic-constant fidelity       : {fid:.0f}% (strict closure)"
          f" .. {fid_hi:.0f}% (file-level)")
    print(f"  REAL CONVERSION (presence x fidelity) = "
          f"{gp_pres*fid/100:.0f}% .. {gp_pres*fid_hi/100:.0f}%")

    if verbose:
        for r in results:
            print(f"\n===== {r['js']} =====")
            for name, kind, pct, hit, tot, hf in r['rows']:
                mark = 'NOT PORTED' if pct is None else f"{pct:3}% ({hit}/{tot})"
                print(f"  {name:34} {kind:9} {mark}")
