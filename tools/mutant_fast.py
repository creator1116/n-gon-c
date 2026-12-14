import sys, os, shutil, subprocess, tempfile
name, rel, old, new, log = sys.argv[1:6]
tmp = tempfile.mkdtemp(); dst = os.path.join(tmp, 'n')
shutil.copytree('/home/claude/n-gon-c', dst, ignore=shutil.ignore_patterns('ngon_headless', '*.o', 'ngon_localStorage.txt'))
p = os.path.join(dst, rel); s = open(p, encoding='utf-8', errors='replace').read()
if s.count(old) != 1: open(log, 'a').write('%s: ANCHOR %d\n' % (name, s.count(old))); sys.exit(0)
open(p, 'w', encoding='utf-8').write(s.replace(old, new))
b = subprocess.run(['make', 'headless', 'CFLAGS=-std=c99 -O0 -w'], cwd=dst, capture_output=True, text=True)
if b.returncode != 0: open(log, 'a').write('%s: BUILD FAILED\n' % name); shutil.rmtree(tmp); sys.exit(0)
r = subprocess.run(['timeout', '200', './ngon_headless'], cwd=dst, capture_output=True, text=True)
fails = [l for l in r.stdout.split('\n') if l.strip().startswith('FAIL')]
open(log, 'a').write('%s: exit %d, %d FAIL  %s\n' % (name, r.returncode, len(fails), fails[0].strip()[:110] if fails else '(SURVIVED)'))
shutil.rmtree(tmp)
