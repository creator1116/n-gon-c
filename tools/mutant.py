#!/usr/bin/env python3
"""Mutation check (turn 277). Usage: tools/mutant.py NAME FILE OLD NEW [LOG]
Copies the tree to a temp dir, replaces OLD with NEW in FILE (OLD must occur exactly once), builds and runs the
headless suite, and appends 'NAME: exit X, N FAIL  <first FAIL line>' (or 'NAME: ANCHOR n') to LOG
(default /tmp/mut110.log). A caught mutant shows a non-zero exit and at least one FAIL."""
import sys, os, shutil, subprocess, tempfile
name, rel, old, new = sys.argv[1:5]
log = sys.argv[5] if len(sys.argv) > 5 else '/tmp/mut110.log'
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
tmp = tempfile.mkdtemp(prefix='mut_')
dst = os.path.join(tmp, 'n-gon-c')
shutil.copytree(root, dst, ignore=shutil.ignore_patterns('ngon_headless', '*.o', 'obj'))
p = os.path.join(dst, rel); s = open(p).read()
n = s.count(old)
if n != 1:
    open(log, 'a').write('%s: ANCHOR %d\n' % (name, n)); shutil.rmtree(tmp); sys.exit(0)
open(p, 'w').write(s.replace(old, new))
b = subprocess.run(['make', 'headless'], cwd=dst, capture_output=True, text=True)
if b.returncode != 0:
    open(log, 'a').write('%s: BUILD FAILED\n' % name); shutil.rmtree(tmp); sys.exit(0)
r = subprocess.run(['timeout', '250', './ngon_headless'], cwd=dst, capture_output=True, text=True)
fails = [l for l in r.stdout.split('\n') if l.strip().startswith('FAIL')]
open(log, 'a').write('%s: exit %d, %d FAIL  %s\n' % (name, r.returncode, len(fails), fails[0].strip()[:90] if fails else ''))
shutil.rmtree(tmp)
