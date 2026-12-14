"""tech_js.py — exact per-tech extraction from tech.js.

Each tech is an object literal inside the tech.tech array. Brace-matching
from the `{` that opens the object (the last `{` before `name: "X"`) bounds
it EXACTLY. Turn 128's scan searched forward for the next `name:` instead,
ran past the boundary on `random` (3257 lines) and could not be trusted.
"""
import re, sys
sys.path.insert(0, 'tools')
from map_extract import _scan_block

def tech_object(t, name):
    k = t.find('name: "%s"' % name)
    if k < 0: k = t.find("name: '%s'" % name)
    if k < 0: return None
    ob = t.rfind('{', 0, k)
    return t[ob:_scan_block(t, ob)]

def method(obj, part):
    """body of `part() {...}` directly inside this object, or None"""
    m = re.search(r'\n\s*' + part + r'\s*\(\s*\)\s*\{', obj)
    if not m: return None
    i = obj.index('{', m.end() - 1)
    return obj[i + 1:_scan_block(obj, i) - 1]

def field(obj, key):
    m = re.search(r'\n\s*' + key + r'\s*:\s*([^,\n]+)', obj)
    return m.group(1).strip() if m else None
