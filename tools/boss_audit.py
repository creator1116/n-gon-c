#!/usr/bin/env python3
"""Boss audit v2 — hardened for accuracy.

Improvements over v1 (call-graph closure only):

  (1) LOGIC vs DRAW split. ~21% of each boss's JS constants live on ctx/fill/
      stroke/arc draw lines. The C port intentionally omits rendering, so those
      constants SHOULD be absent — counting them in the denominator penalises a
      faithful port. v2 measures fidelity against LOGIC constants only, and
      reports draw coverage separately (it should be ~0 and that's correct).

  (2) COINCIDENTAL-MATCH flagging. A constant credited only because it appears
      in a generic shared helper (spawn_shield, reactor_tick, ...) that the boss
      calls — but NOT in the boss's own spawn/handler code — is a weak match
      (the shared helper's 0.5 might coincidentally equal a boss's 0.5). v2
      splits each boss's credited constants into `own` (found in boss-specific
      code) and `shared-only` (found only in a generic helper), and computes a
      conservative fidelity that discounts shared-only matches.

  (3) EXPRESSION EQUIVALENCE. JS `Math.PI`/`2*Math.PI` map to C `M_PI`; some JS
      literals are computed in C. v2 canonicalises a few of these so real
      matches aren't missed.

  (4) CLOSURE COMPLETENESS. Verifies each boss's `<boss>_*` handlers (including
      those assigned via `doFn = <boss>_fire`) are all in the closure.

Output per boss: logic-fidelity% (own+shared), conservative% (own only),
draw-coverage% (expected ~0), and flags.
"""
import json, re, sys

SPAWN_C = "/home/claude/n-gon-c/src/spawn.c"
BODIES  = "/tmp/spawn_bodies.json"

src = open(SPAWN_C).read()
sb  = json.load(open(BODIES))

# ---------- shared C tokenizer (string/comment-aware) ----------
def strip_noise(s):
    out=[];i=0;n=len(s)
    while i<n:
        c=s[i]
        if c=='/' and i+1<n and s[i+1]=='/':
            while i<n and s[i]!='\n':i+=1
        elif c=='/' and i+1<n and s[i+1]=='*':
            i+=2
            while i+1<n and not(s[i]=='*' and s[i+1]=='/'):i+=1
            i+=2
        elif c=='"':
            out.append('""');i+=1
            while i<n and s[i]!='"':
                if s[i]=='\\':i+=1
                i+=1
            i+=1
        elif c=="'":
            out.append("''");i+=1
            while i<n and s[i]!="'":
                if s[i]=='\\':i+=1
                i+=1
            i+=1
        else:out.append(c);i+=1
    return ''.join(out)

clean = strip_noise(src)
func_re = re.compile(r'(?:^|\n)\s*(?:static\s+)?(?:void|bool|int|double|long|Vec2|Mob\s*\*)\s*'
                     r'([a-zA-Z_][a-zA-Z0-9_]*)\s*\([^;{]*\)\s*\{')
names = set(m.group(1) for m in func_re.finditer(clean))

def body_of(text, name):
    for m in re.finditer(rf'(?:^|\n)\s*(?:static\s+)?(?:void|bool|int|double|long|Vec2|Mob\s*\*)\s*{re.escape(name)}\s*\([^;{{]*\)\s*\{{', text):
        i=m.end()-1;d=0
        for j in range(i,len(text)):
            if text[j]=='{':d+=1
            elif text[j]=='}':
                d-=1
                if d==0:return text[m.start():j+1]
    return ""

raw_body   = lambda nm: body_of(src, nm)
clean_body = lambda nm: body_of(clean, nm)

# ---------- call graph (over clean src) ----------
call_graph = {}
for nm in names:
    b = clean_body(nm)
    callees = {c for c in re.findall(r'([a-zA-Z_][a-zA-Z0-9_]*)\s*\(', b) if c in names and c != nm}
    # (4) also follow `doFn = X` / `onDamage = X` / `onDeath = X` / `onHit = X` assignments
    for assigned in re.findall(r'(?:doFn|onDamage|onDeath|onHit)\s*=\s*([a-zA-Z_][a-zA-Z0-9_]*)', b):
        if assigned in names: callees.add(assigned)
    call_graph[nm] = callees

def closure(boss):
    seed = set()
    if f'spawn_{boss}' in names: seed.add(f'spawn_{boss}')
    for nm in names:
        if nm.startswith(boss + '_'): seed.add(nm)
    # finalBoss dispatches modes via a function-pointer table the static graph
    # can't follow; seed its mode_*/final_* helpers explicitly.
    if boss == 'finalBoss':
        for nm in names:
            if nm.startswith('mode_') or nm.startswith('final_') or nm == 'final_initModes':
                seed.add(nm)
    seen=set(); st=list(seed)
    while st:
        f=st.pop()
        if f in seen: continue
        seen.add(f)
        for c in call_graph.get(f, ()): 
            if c not in seen: st.append(c)
    return seen, seed

# ---------- shared generic helpers (for coincidental-match flagging) ----------
SHARED = {'reactor_tick','reactor_cross_threshold','reactor_bounce_move','laser_ray_damage',
          'mob_pushAway','mob_babies','mob_alertNearByMobs','mob_laserSpear','spawn_shield',
          'spawn_spawnOrbitals','spawn_groupShield','spawn_constrain2AdjacentMobs',
          'spawn_seeker','spawn_softBody','spawn_softSlicer','spawn_snakeBody','spawn_flutter',
          'spawn_striker','spawn_stabber','spawn_dodger','spawn_grenade','spawn_mine',
          'spawn_bounceBullet','spawn_sniperBullet','spider_build','fabricatorBoss_fireRing',
          'boss_onDeath','powerups_spawnBossPowerUp','mob_cons_add'}


# ---------- (3b) file-scope const arrays referenced by a boss's closure ----------
# A boss whose function indexes into a module-level const array (e.g. TRAIN_TRACK)
# carries that array's numeric data as part of its behavior. Collect const-array
# definitions and, for each boss, if any function in its closure names the array,
# fold the array's constants into the boss's C-constant set.
CONST_ARRAY_RE = re.compile(r'static const \w+\s+(\w+)\s*\[[^\]]*\]\s*=\s*\{', )
const_arrays = {}
for m in CONST_ARRAY_RE.finditer(src):
    name = m.group(1)
    i = m.end() - 1; d = 0
    for j in range(i, len(src)):
        if src[j] == '{': d += 1
        elif src[j] == '}':
            d -= 1
            if d == 0:
                const_arrays[name] = src[m.start():j+1]
                break

def array_consts_for(reach):
    """Constants from any file-scope const array named by a function in the closure."""
    text = ''
    closure_text = ''.join(raw_body(f) for f in reach)
    for arr_name, arr_body in const_arrays.items():
        if arr_name in closure_text:
            text += arr_body
    return text

# ---------- (1) LOGIC vs DRAW classification of JS constants ----------
DRAW_RE = re.compile(r'ctx\.|fillStyle|strokeStyle|drawImage|beginPath|arc\(|moveTo|lineTo|'
                     r'globalAlpha|fillText|lineWidth|shadowBlur|createRadial|addColorStop|'
                     r'fillRect|strokeRect|\.fill\(\)|\.stroke\(\)|setLineDash|closePath|'
                     r'bezierCurveTo|quadraticCurveTo|save\(\)|restore\(\)')
def draw_only_locals(body):
    """JS locals whose every non-declaration use is on a draw line."""
    lines = body.split('\n')
    decls = {}
    for i, line in enumerate(lines):
        mm = re.match(r'\s*(?:let|const|var)\s+([A-Za-z_]\w*)\s*=', line)
        if mm: decls.setdefault(mm.group(1), i)
    out = set()
    for name, di in decls.items():
        uses = [i for i, l in enumerate(lines)
                if i != di and re.search(rf'(?<![\w.]){re.escape(name)}(?![\w])', l)]
        if uses and all(DRAW_RE.search(lines[i]) for i in uses):
            out.add(name)
    return out

def classify_js(body):
    logic, draw = set(), set()
    dlocals = draw_only_locals(body)
    for raw_line in body.split('\n'):
        line = re.sub(r'//.*', '', raw_line)      # ignore commented-out JS
        d = bool(DRAW_RE.search(line))
        if not d:
            mm = re.match(r'\s*(?:let|const|var)\s+([A-Za-z_]\w*)\s*=', line)
            if mm and mm.group(1) in dlocals:
                d = True          # declaration of a draw-only anchor
        for c in re.findall(r'(?<![\w.])(\d+\.\d+|\d{2,})(?![\w.])', line):
            if c in ('0','1','2','100'): continue
            (draw if d else logic).add(c)
    return logic, (draw - logic)

def c_consts(text):
    text = re.sub(r'//.*','',text)
    return set(re.findall(r'(?<![\w.])(\d+\.\d+|\d{2,})(?![\w.])', text))

# ---------- run ----------
def is_ported(b): return f'spawn_{b}(' in src
bosses = sorted(k for k in sb if ('Boss' in k or 'boss' in k) and 'Culture' not in k and is_ported(k))

logic_real = cons_real = 0
rows = []
for b in bosses:
    logic_js, draw_js = classify_js(sb[b])
    reach, seed = closure(b)
    own_text    = ''.join(raw_body(f) for f in seed) + array_consts_for(reach)
    shared_text = ''.join(raw_body(f) for f in (reach & SHARED))
    all_text    = own_text + shared_text
    own_c    = c_consts(own_text)
    shared_c = c_consts(shared_text)

    if not logic_js:
        rows.append((b,100,100,0,0,[])); logic_real+=1; cons_real+=1; continue

    # logic fidelity: JS logic constants present anywhere in the closure
    logic_hits = sum(1 for x in logic_js if x in own_c or x in shared_c)
    logic_pct  = 100*logic_hits/len(logic_js)
    # conservative: only credit logic constants present in the boss's OWN code
    own_hits   = sum(1 for x in logic_js if x in own_c)
    cons_pct   = 100*own_hits/len(logic_js)
    # shared-only credited constants (the coincidental-match risk)
    shared_only = [x for x in logic_js if x in shared_c and x not in own_c]
    # draw coverage (should be ~0 — C omits rendering)
    draw_hits  = sum(1 for x in draw_js if x in all_text)
    draw_pct   = 100*draw_hits/len(draw_js) if draw_js else 0

    if logic_pct >= 50: logic_real += 1
    if cons_pct  >= 50: cons_real  += 1
    rows.append((b, round(logic_pct), round(cons_pct), round(draw_pct),
                 len(shared_only), shared_only))

# ---------- report ----------
print(f"{'boss':22} {'logic%':>7} {'conserv%':>9} {'draw%':>6} {'shared-only credited'}")
print("-"*80)
flagged = []
for b,lp,cp,dp,nso,so in sorted(rows, key=lambda r:r[1]):
    flag = ''
    if nso >= 3:
        flag = f'  <-- {nso} shared-only: {",".join(sorted(so)[:4])}'
        flagged.append(b)
    print(f"{b:22} {lp:6}% {cp:8}% {dp:5}% {nso:3}{flag}")
print("-"*80)
print(f"LOGIC-fidelity real bosses (own+shared closure): {logic_real}/70")
print(f"CONSERVATIVE real bosses (own code only):        {cons_real}/70")
print(f"bosses with >=3 shared-only credited constants:  {len(flagged)}")
print(f"\nInterpretation: LOGIC% is the honest fidelity (draw noise removed).")
print(f"CONSERVATIVE% discounts constants only found in shared helpers — the true")
print(f"figure sits between them; a big gap means the boss leans on shared infra.")
