# Experiment start box vs Chrome 153 (turn 489): python3 tools/xg_box_compare.py 1300 1600 1800 2000. Needs playwright, /usr/bin/google-chrome, the n-gon page at /tmp/t477/web, ./ngon built; prints pixels over 4 levels in the box (caret column excluded).
import io, sys, os, subprocess, numpy as np
from PIL import Image
from playwright.sync_api import sync_playwright
for W in [int(v) for v in sys.argv[1:]]:
    with sync_playwright() as p:
        b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox','--allow-file-access-from-files'])
        pg=b.new_page(viewport={'width':W,'height':900},device_scale_factor=1)
        pg.goto('file:///tmp/t477/web/index.html'); pg.wait_for_timeout(1500)
        pg.evaluate("openExperimentMenu()"); pg.wait_for_timeout(800); pg.mouse.move(5,500); pg.wait_for_timeout(300)
        R=pg.evaluate("(()=>{const q=document.querySelector('.experiment-start-box').getBoundingClientRect(), i=document.getElementById('sort-input').getBoundingClientRect();return [q.left,q.top,q.width,q.height,i.left]})()")
        h=np.array(Image.open(io.BytesIO(pg.screenshot())).convert('RGB')).astype(int); b.close()
    if os.path.exists('shot_4.bmp'): os.remove('shot_4.bmp')
    env=dict(os.environ, NGON_WINDOW=f'{W}x900', NGON_AUTOPLAY='8', NGON_AUTOPLAY_EXPERIMENT='x', NGON_AUTOPLAY_SHOT='4', NGON_AP_EVENTS='3:move:5:500')
    subprocess.run(['/home/claude/n-gon-c/ngon'],env=env,capture_output=True,timeout=120)
    c=np.array(Image.open('shot_4.bmp').convert('RGB')).astype(int)
    x0,y0,x1,y1=int(R[0])-4,0,int(R[0]+R[2])+14,int(R[3])+14
    d=np.abs(c-h).max(2); ix=int(R[4]); d[33:47,ix+2:ix+8]=0   # the caret
    d=d[y0:y1,x0:x1]; print(W,'box',[round(v,2) for v in R[:4]],'>4:',int((d>4).sum()),'>0:',int((d>0).sum()),'max',int(d.max()))
