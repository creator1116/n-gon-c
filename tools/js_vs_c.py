#!/usr/bin/env python3
"""Print a spawn.js mob unit's gameplay code beside its C functions, for reading (turn 344).
   python3 tools/js_vs_c.py NAME [NAME ...]      drawing lines (ctx. / dq_) and comments are dropped; --draw keeps them;
   --do: only from the unit's first method on, and no spawn function"""
import os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import measure_port as mp, audit_mob_units as au
draw = '--draw' in sys.argv; do_only = '--do' in sys.argv
raw = open(au.JS, encoding='utf-8', errors='replace').read().replace('\r', '')
L = mp.strip_js(raw).split('\n')
units = {u['name']: u for u in mp.js_units(au.JS, 'spawn.js') if u['owner'] == 'spawn'}
cf = mp.c_functions(au.C)
for name in [a for a in sys.argv[1:] if not a.startswith('--')]:
    u = units[name]; print('=' * 20, name, 'JS spawn.js:%d' % (u['a'] + 1))
    started = not do_only
    for l in L[u['a']:u['b']]:
        t = l.strip()
        if not started and re.match(r'me\.\w+ = (?:function|\()', t): started = True
        if not started: continue
        if not t or t in ('}', '};', '},', '{', '});', ')') or (not draw and t.startswith('ctx.')): continue
        print(re.sub(r'^        ', '', l).rstrip())
    print('-' * 20, name, 'C')
    sp = next((f for f in cf if f['name'] == 'spawn_' + name), None)
    ptrs = set(re.findall(r'->\w+ = (\w+);', sp['body'])) if sp else set()
    for f in cf:
        if do_only and f['name'] == 'spawn_' + name: continue
        if f['name'].startswith(name + '_') or f['name'] == 'spawn_' + name or f['name'] in ptrs:
            body = au.strip_c(f['body'])
            print(f['name'] + '() {')
            for l in body.split('\n'):
                if l.strip() and (draw or 'dq_' not in l): print(l.rstrip())
            print('}')
