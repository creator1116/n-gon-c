#!/usr/bin/env python3
"""turn 492: powerUps.instructions' <pre> (monospace 16 px, line-height 24) in Chrome 153 vs the C (NGON_AUTOPLAY_INSTR). usage: tools/instr_compare.py [WxH]
Compares the white module's interior at the same position (both centre the grid); prints pixels > 4 off."""
import sys, os, subprocess
from playwright.sync_api import sync_playwright
from PIL import Image
import numpy as np
WH = sys.argv[1] if len(sys.argv) > 1 else '1600x900'; W, H = map(int, WH.split('x'))
out = os.environ.get('OUT', '/tmp/t492'); os.makedirs(out, exist_ok=True)
with sync_playwright() as p:
    b = p.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--no-sandbox'])
    pg = b.new_page(viewport={'width': W, 'height': H}, device_scale_factor=1)
    pg.goto('file:///tmp/t477/web/index.html'); pg.wait_for_timeout(1500)
    pg.evaluate("simulation.startGame()"); pg.wait_for_timeout(1500)
    pg.evaluate("powerUps.instructions.effect()"); pg.wait_for_timeout(800)
    r = pg.evaluate("()=>{const e=document.querySelector('#choose-grid pre').getBoundingClientRect();const g=document.querySelector('#choose-grid .grid-container').getBoundingClientRect();return [e.left,e.top,e.width,e.height,g.left,g.top,g.width,g.height]}")
    pg.screenshot(path=f'{out}/instr_chrome.png'); b.close()
env = dict(os.environ, NGON_WINDOW=WH, NGON_AUTOPLAY='80', NGON_AUTOPLAY_SHOT='60', NGON_AUTOPLAY_INSTR='1', SDL_AUDIODRIVER='dummy'); env.pop('SDL_VIDEODRIVER', None)
subprocess.run(['xvfb-run', '-a', '-s', '-screen 0 2200x1200x24', os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'ngon')], cwd=out, env=env, timeout=300, capture_output=True)
c = np.asarray(Image.open(f'{out}/shot_60.bmp').convert('RGB')).astype(int); ch = np.asarray(Image.open(f'{out}/instr_chrome.png').convert('RGB')).astype(int)
gx, gy, gw, gh = int(r[4]), int(r[5]), int(r[6]), int(r[7])
x0, y0, x1, y1 = gx, gy, min(W, gx + gw), min(H, gy + gh)
d = np.abs(c[y0:y1, x0:x1] - ch[y0:y1, x0:x1]).max(axis=2)
print('pre', [round(v, 2) for v in r[:4]], 'grid', r[4:], '| px off >4:', int((d > 4).sum()), '>32:', int((d > 32).sum()), 'max', int(d.max()), 'of', d.size)
Image.fromarray(np.hstack([c[y0:y1, x0:x1], ch[y0:y1, x0:x1], np.repeat(np.minimum(255, d * 4)[:, :, None], 3, 2)]).astype('uint8')).save(f'{out}/instr_cmp.png')
