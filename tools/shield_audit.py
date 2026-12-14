"""shield_audit.py: map every n-gon spawn.shield call (spawn.js, level.js) to
the C (spawn.c, level.c). Owner = the enclosing spawner (spawn.js: 4-space
method; level.js: the level method). Usage: python3 tools/shield_audit.py"""
import re, sys
JS = '/mnt/project/'
def js_calls(fname, owner_re):
    lines = open(JS + fname, encoding='utf-8').read().replace('\r', '').split('\n')
    out, owner = [], None
    for i, l in enumerate(lines):
        m = re.match(owner_re, l)
        if m: owner = m.group(1)
        for c in re.finditer(r'spawn\.shield\(([^()]*(?:\([^()]*\)[^()]*)*)\)', l):
            if '//' in l[:c.start()]: continue          # commented out: never ported
            args = [a.strip() for a in c.group(1).split(',')]
            chance = args[3] if len(args) > 3 else 'DEFAULT'
            after = '\n'.join(lines[i + 1:i + 6])
            # what the spawner does AFTER the call, until its end (4-space close)
            tail = []
            for k in range(i + 1, min(i + 400, len(lines))):
                if re.match(r'^    \},?\s*$', lines[k]): break
                tail.append(lines[k])
            T = '\n'.join(tail)
            # strip function bodies assigned after the call: me.x = function () {...}
            effects = [w for w in ('Math.random', 'spawn.', 'mobs.spawn', 'mob[mob.length') if w in re.sub(r'(me|this)\.[a-zA-Z0-9_]+ = (function|\(\)).*', '', T, flags=re.S)]
            uses_last = 'mob[mob.length - 1]' in after or 'mob[mob.length-1]' in after
            out.append((fname, i + 1, owner, chance, args[0], uses_last, effects))
    return out
def c_calls(path, owner_re):
    lines = open(path).read().split('\n')
    out, owner = [], None
    for i, l in enumerate(lines):
        m = re.match(owner_re, l)
        if m: owner = m.group(1)
        if re.search(r'\bspawn_shield\(', l) and not l.lstrip().startswith(('void spawn_shield', '/*', '*')):
            out.append((path.split('/')[-1], i + 1, owner, l.strip()))
    return out
js = js_calls('spawn.js', r'^    ([a-zA-Z0-9_]+)\(') + js_calls('level.js', r'^    ([a-zA-Z0-9_]+)\(\) *\{')
cc = c_calls('src/spawn.c', r'^(?:static )?void (?:spawn_)?([a-zA-Z0-9_]+)\(') + \
     c_calls('src/level.c', r'^(?:static )?void (?:level_)?([a-zA-Z0-9_]+)\(')
cnames = {}
for f, ln, o, t in cc: cnames.setdefault((o or '').lower(), []).append((f, ln, t))
def c_for(owner):
    o = (owner or '').lower()
    hits = []
    for k, v in cnames.items():
        if k == o or k.startswith(o + '_') or k.endswith('_' + o) or k.split('_')[0] == o: hits += v
    return hits
missing = 0
for f, ln, owner, chance, target, uses_last, effects in js:
    hits = c_for(owner)
    status = 'C' if hits else 'MISSING'
    if not hits: missing += 1
    flag = ('  AFTER-CALL EFFECTS: ' + ','.join(effects)) if effects else ''
    if '--missing' in sys.argv and hits: continue
    cmis = ''
    if hits:
        cargs = []
        for hf, hl, ht in hits:
            m2 = re.search(r'spawn_shield\((.*)\);', ht)
            cargs.append(m2.group(1).split(',')[-1].strip() if m2 else '?')
        want = '0' if chance == 'DEFAULT' else chance
        ok = all((a in ('0', '-1') if want == '0' else a == want) for a in cargs)
        cmis = f'  C chance={"/".join(cargs)}' + ('' if ok else '  <-- CHANCE MISMATCH')
    if '--mismatch' in sys.argv and 'MISMATCH' not in cmis: continue
    print(f'{f}:{ln:<6} {owner:<24} chance={chance:<10} {status}{cmis}{flag}')
print(f'JS calls {len(js)}, C calls {len(cc)}, JS owners with no C shield call: {missing}')
