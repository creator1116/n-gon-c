#!/usr/bin/env python3
"""turn 492: the pause menu's console log (build.pauseGrid copies #text-log into a nested monospace module, font 0.85em) in Chrome 153 vs the C.
usage: tools/log_pause_compare.py [WxH] [html]   Chrome: run started, #text-log set, paused, the details open; C: NGON_LOG_TEST, NGON_AUTOPLAY_PAUSE=1, NGON_PG_OPEN=1."""
import sys, os, subprocess
from playwright.sync_api import sync_playwright
from PIL import Image
import numpy as np
WH = sys.argv[1] if len(sys.argv) > 1 else '1600x900'; W, H = map(int, WH.split('x'))
HTML = sys.argv[2] if len(sys.argv) > 2 else "Math.seed <span class='color-symbol'>=</span> 4242<br><span class='color-var'>tech</span>.<span class='color-text'>damage</span> <span class='color-symbol'>*=</span> 1.5<br>gun: <strong>nail gun</strong> and <em>missiles</em> 0123456789 ()[]{}"
out = os.environ.get('OUT', '/tmp/t492'); os.makedirs(out, exist_ok=True)
with sync_playwright() as p:
    b = p.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--no-sandbox'])
    pg = b.new_page(viewport={'width': W, 'height': H}, device_scale_factor=1)
    pg.goto('file:///tmp/t477/web/index.html'); pg.wait_for_timeout(1500)
    pg.evaluate("simulation.startGame()"); pg.wait_for_timeout(1500)
    pg.evaluate("(h)=>{const e=document.getElementById('text-log');e.innerHTML=h;e.style.display='inline';simulation.paused=true;build.pauseGrid()}", HTML); pg.wait_for_timeout(500)
    pg.evaluate("()=>{for(const d of document.querySelectorAll('#pause-grid-left details'))d.open=true}"); pg.wait_for_timeout(500)
    r = pg.evaluate("()=>{const e=document.querySelector('#console-log-details .pause-details .pause-grid-module');const q=e.getBoundingClientRect();return [q.left,q.top,q.width,q.height,getComputedStyle(e).fontSize,getComputedStyle(e).lineHeight]}")
    pg.screenshot(path=f'{out}/logp_chrome.png'); b.close()
env = dict(os.environ, NGON_WINDOW=WH, NGON_AUTOPLAY='80', NGON_AUTOPLAY_SHOT='60', NGON_LOG_TEST=HTML, NGON_AUTOPLAY_PAUSE='1', NGON_PG_OPEN='1', NGON_PGL_DUMP=f'{out}/pgl.txt', SDL_AUDIODRIVER='dummy'); env.pop('SDL_VIDEODRIVER', None)
subprocess.run(['xvfb-run', '-a', '-s', '-screen 0 2200x1200x24', os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'ngon')], cwd=out, env=env, timeout=300, capture_output=True)
c = Image.open(f'{out}/shot_60.bmp').convert('RGB'); ch = Image.open(f'{out}/logp_chrome.png').convert('RGB')
cy = [l.split() for l in open(f'{out}/pgl.txt') if l.startswith('D 2')][0]; cTop = float(cy[4]) + 8   # (the details' box top + border 1 + padding 7: the nested module)
x0, y0, x1, y1 = int(r[0]), int(r[1]), int(r[0] + r[2]) + 1, int(r[1] + r[3]) + 1
c0 = int(cTop)
print('module top: Chrome', round(r[1], 3), 'C', round(cTop, 3))
bb = np.asarray(ch.crop((x0, y0, x1, y1))).astype(int); best = None
for dy in (0, 1):   # (the two layouts' fractional tops differ: the C's rows may start one lower; the best of the two is the font's own comparison)
    a = np.asarray(c.crop((x0, c0 + dy, x1, c0 + dy + (y1 - y0)))).astype(int); d = np.abs(a - bb).max(axis=2)
    if best is None or (d > 4).sum() < (best[0] > 4).sum(): best = (d, a, dy)
d, a, dy = best; print('C rows shifted by', dy)
print('chrome module', [round(v, 3) if isinstance(v, float) else v for v in r], '| px off >4:', int((d > 4).sum()), '>32:', int((d > 32).sum()), 'max', int(d.max()), 'of', d.size)
Image.fromarray(np.hstack([a, bb, np.repeat(np.minimum(255, d * 4)[:, :, None], 3, 2)]).astype('uint8')).save(f'{out}/logp_cmp.png')
