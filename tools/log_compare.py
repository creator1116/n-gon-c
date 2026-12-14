#!/usr/bin/env python3
"""turn 492: #text-log in Chrome 153 vs the C. Chrome: the real page, a run started, #text-log's innerHTML set; the C: NGON_LOG_TEST sets the same
HTML at frame 30 of an autoplay run, shot at frame 40 (NGON_AUTOPLAY_SHOT). Compares the box's pixels (bottom left) and prints the Chrome box rect.
usage: tools/log_compare.py [WxH] [html]     (needs playwright, Xvfb)"""
import sys, os, subprocess, json
from playwright.sync_api import sync_playwright
from PIL import Image
import numpy as np
WH = sys.argv[1] if len(sys.argv) > 1 else '1600x900'; W, H = map(int, WH.split('x'))
HTML = sys.argv[2] if len(sys.argv) > 2 else "Math.seed <span class='color-symbol'>=</span> 4242<br><span class='color-var'>tech</span>.<span class='color-text'>damage</span> <span class='color-symbol'>*=</span> 1.5<br>gun: <strong>nail gun</strong> and <em>missiles</em> 0123456789 ()[]{}"
out = os.environ.get('OUT', '/tmp/t492'); os.makedirs(out, exist_ok=True)
env = dict(os.environ, NGON_WINDOW=WH, NGON_AUTOPLAY='60', NGON_AUTOPLAY_SHOT='40', NGON_LOG_TEST=HTML, SDL_AUDIODRIVER='dummy')
env.pop('SDL_VIDEODRIVER', None)
subprocess.run(['xvfb-run', '-a', '-s', '-screen 0 2200x1200x24', os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'ngon')], cwd=out, env=env, timeout=300, capture_output=True)
_c = Image.open(f'{out}/shot_40.bmp').convert('RGB'); BG = _c.getpixel((4, H - 4)); FILL = _c.getpixel((14, H - 14))   # (the box's own fill, taken from the C: its text-free bottom padding)   # (what lies behind the box: both sides get this flat colour)
with sync_playwright() as p:
    b = p.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--no-sandbox'])
    pg = b.new_page(viewport={'width': W, 'height': H}, device_scale_factor=1)
    pg.goto('file:///tmp/t477/web/index.html'); pg.wait_for_timeout(1500)
    pg.evaluate("simulation.startGame()"); pg.wait_for_timeout(1500)
    pg.evaluate(f"document.getElementById('canvas').style.display='none';document.body.style.background='rgb{BG}'"); pg.add_style_tag(content=f'#text-log{{background-color:rgb{FILL}!important}}'); pg.evaluate("(h)=>{const e=document.getElementById('text-log');e.innerHTML=h;e.style.display='inline';simulation.lastLogTime=m.cycle+1e6}", HTML); pg.wait_for_timeout(400)
    r = pg.evaluate("()=>{const r=document.getElementById('text-log').getBoundingClientRect();return [r.left,r.top,r.width,r.height]}")
    pg.screenshot(path=f'{out}/log_chrome.png'); b.close()
c = Image.open(f'{out}/shot_40.bmp').convert('RGB'); ch = Image.open(f'{out}/log_chrome.png').convert('RGB')
x0, y0 = 0, int(r[1]) - 12; x1, y1 = int(r[0] + r[2]) + 12, H
# the world behind the box differs (n-gon's run vs the C's), so each image is taken relative to its own box fill (a text-free pixel inside the box's right edge)
bx0, by0, bx1, by1 = int(r[0]) + 2, int(r[1]) + 2, int(r[0] + r[2]) - 2, int(r[1] + r[3]) - 2
def inner(im): return np.asarray(im.crop((bx0, by0, bx1, by1))).astype(int)
a, bb = inner(c), inner(ch)
fa, fb = a[3, 3], bb[3, 3]
d = np.abs((a - fa) - (bb - fb)).max(axis=2)
ink = lambda im, f: np.abs(im - f).max(axis=2) > 20
xor = int((ink(a, fa) ^ ink(bb, fb)).sum()); inkn = int(ink(bb, fb).sum())
print('ink mask (>20 from the fill): Chrome', inkn, 'px, C xor Chrome', xor)
print('chrome box', r, 'box fill C', fa, 'Chrome', fb, '| interior px off >4:', int((d > 4).sum()), '>32:', int((d > 32).sum()), 'max', int(d.max()), 'of', d.size)
Image.fromarray(np.hstack([np.asarray(c.crop((bx0, by0, bx1, by1))), np.asarray(ch.crop((bx0, by0, bx1, by1))), np.repeat(np.minimum(255, d * 4)[:, :, None], 3, 2)]).astype('uint8')).save(f'{out}/log_cmp.png')
