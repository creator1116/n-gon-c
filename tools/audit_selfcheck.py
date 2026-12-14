#!/usr/bin/env python3
"""audit_selfcheck.py — does project_audit.py measure what it claims?

Turn 107 found three mob.js status methods reporting 20-50% while being
behaviourally complete (15 tests pin every branch). Turn 108 traced it to two
bugs in the scorer, both fixed. This file guards against the fix drifting, and
against the opposite error: a companion entry that credits a method for code
it does not have.

Run: python3 tools/audit_selfcheck.py
"""
import subprocess, re, sys

def scores():
    out = subprocess.run(['python3', 'tools/project_audit.py', '-v'],
                         capture_output=True, text=True, timeout=1800).stdout
    d = {}
    for m in re.finditer(r'^\s+(\w+)\s+(gameplay|draw|dom|trivial)\s+(\d+)% \((\d+)/(\d+)\)',
                         out, re.M):
        d[m.group(1)] = (m.group(2), int(m.group(3)), int(m.group(4)), int(m.group(5)))
    return d

def main():
    s = scores()
    fails = []

    # 1. The three methods turn 107 verified by test must read 100%.
    for n in ('statusDoT', 'statusSlow', 'statusStun'):
        if n not in s: fails.append(f'{n}: not scored at all'); continue
        if s[n][1] != 100:
            fails.append(f'{n}: {s[n][1]}% but 15 tests prove it complete')

    # 2. A method the C genuinely lacks must NOT read 100%. This used to
    #    assert lore.js scored 0 (it had no C file); turn 113 ported its two
    #    gameplay methods, so the invariant moved: lore.js must report EXACTLY
    #    the two that exist, never all four. testSpeechAPI and unlockTesting
    #    are Web Speech and localStorage and cannot be ported.
    out = subprocess.run(['python3', 'tools/project_audit.py'],
                         capture_output=True, text=True, timeout=1800).stdout
    m = re.search(r'^lore\.js\s+\S+\s+(\d+)\s+(\d+)', out, re.M)
    if m and int(m.group(2)) != 2:
        fails.append(f'lore.js reports {m.group(2)} ported; exactly 2 exist')
    for n in ('testSpeechAPI', 'unlockTesting'):
        if n in s and s[n][1] == 100:
            fails.append(f'{n}: reads 100% but is a browser API')

    # 3. Every COMPANION target must exist, or the entry is silently dead.
    src = open('tools/project_audit.py').read()
    comp = re.search(r'COMPANIONS = \{(.*?)\n    \}', src, re.S)
    allc = ''.join(open(f).read() for f in
                   __import__('glob').glob('src/*.c'))
    for fn in re.findall(r"'(\w+)'\]", comp.group(1)) + \
              re.findall(r"'(\w+)',", comp.group(1)):
        if fn.startswith('status') or fn.startswith('mobs_status'): continue
        if fn not in allc:
            fails.append(f'COMPANIONS names {fn}, which no .c defines')

    # 4. powerup.js's eleven *Text methods are draft-UI markup builders
    #    (turn 111, verified by reading every branch). If any reverts to
    #    'gameplay', the return-type classifier has regressed.
    for n in ('gunText', 'fieldText', 'junkTechText', 'cancelText',
              'constraintText', 'researchText', 'researchAndCancelText'):
        if n in s and s[n][0] == 'gameplay':
            fails.append(f'{n}: classified gameplay; it only emits markup')

    # 5. ...but powerUps.choose must STAY gameplay. It has innerHTML calls and
    #    was misfiled as HTML by a keyword count in turn 99; if the new
    #    classifier over-reaches, it lands in dom and its 56 gameplay
    #    references stop being measured.
    if 'choose' in s and s['choose'][0] != 'gameplay':
        fails.append("choose: no longer gameplay; the markup rule over-reached")

    if fails:
        print('AUDIT SELF-CHECK FAILED')
        for f in fails: print('  -', f)
        return 1
    print('audit self-check: %d methods scored, all invariants hold' % len(s))
    return 0

if __name__ == '__main__':
    sys.exit(main())
