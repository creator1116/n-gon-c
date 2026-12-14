#!/usr/bin/env python3
"""Turn 454: in each spawn.js spawner that calls spawn.shield, the order of its own Math.random draws and the shield
call (R = a draw, S = spawn.shield) at construction time (nested functions skipped), against spawn.c's spawn_<name>
(R = an *rnd() call, S = spawn_shield). A different order moves every later draw: flutter rolled flapRate before
its shield. Prints only the spawners whose sequences differ."""
import re, sys
JS = open('reference/ngon-baseline/spawn.js').read(); C = open('src/spawn.c').read()

def js_spawners(src):
    out = {}
    for m in re.finditer(r'^    (\w+)\(([^)]*)\)\s*\{', src, re.M):
        name, params = m.group(1), m.group(2)
        i = m.end(); depth = 1; body = []
        skip = []   # depths at which a nested function opened
        j = i
        while j < len(src) and depth > 0:
            ch = src[j]
            if ch == '{':
                pre = src[max(0, j - 80):j]
                nested = re.search(r'(function\s*\w*\s*\([^)]*\)\s*$|=>\s*$|^\s*\w+\s*\([^)]*\)\s*$)', pre.split('\n')[-1]) and depth >= 1
                depth += 1
                if nested and not re.search(r'\b(if|for|while|switch|else)\b', pre.split('\n')[-1]): skip.append(depth)
            elif ch == '}':
                if skip and skip[-1] == depth: skip.pop()
                depth -= 1
            if not skip: body.append(ch)
            j += 1
        text = params + ''.join(body)
        text = re.sub(r'//[^\n]*', '', text)
        ev = ''.join('S' if t.startswith('spawn.shield') else 'R' for t in re.findall(r'spawn\.shield\(|Math\.random\(\)', text))
        if 'S' in ev and len(ev) <= 16: out[name] = ev   # longer: the brace walk ran past the spawner (a regex literal), skipped
    return out

def c_spawners(src):
    out = {}
    for m in re.finditer(r'^(?:Mob \*|void |static Mob \*|static void )spawn_(\w+)\([^)]*\)\s*\{', src, re.M):
        name = m.group(1); j = m.end(); depth = 1
        while depth > 0: depth += {'{': 1, '}': -1}.get(src[j], 0); j += 1
        text = re.sub(r'/\*.*?\*/|//[^\n]*', '', src[m.end():j], flags=re.S)
        text = text.replace('pulse_shape(', 'srnd() pulse_(').replace('shieldBoss_wideShield(', 'spawn_shield(')   # helpers holding a draw / the shield
        ev = ''.join('S' if t.startswith('spawn_shield') else 'R' for t in re.findall(r'spawn_shield\(|\b\w*rnd\(\)', text))
        out[name] = out.get(name, '') or ev
    return out

J, Cs = js_spawners(JS), c_spawners(C)
bad = 0
for n, ev in sorted(J.items()):
    c = Cs.get(n) or Cs.get(n + 'Ex')
    if c is None: print(f'{n:28s} JS {ev:12s} C (no spawn_{n})'); continue
    if c != ev: bad += 1; print(f'{n:28s} JS {ev:12s} C {c}')
print(f'{len(J)} spawners with a shield, {bad} differ')
