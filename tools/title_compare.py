# Title page vs Chrome 153 (turn 490): python3 tools/title_compare.py 1300 800  (then 1600 900, 1920 1080). Needs playwright, /usr/bin/google-chrome, the n-gon page at /tmp/t477/web, ./ngon built. Waits 7.5 s for the CSS animations to finish; prints pixels over 4 levels for the page and each button / #info (the training button's animated fill differs by phase).
import io, sys, os, subprocess, json, numpy as np
from PIL import Image
from playwright.sync_api import sync_playwright
W=int(sys.argv[1]); H=int(sys.argv[2]) if len(sys.argv)>2 else 900
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox','--allow-file-access-from-files'])
    pg=b.new_page(viewport={'width':W,'height':H},device_scale_factor=1)
    pg.goto('file:///tmp/t477/web/index.html'); pg.wait_for_timeout(7500); pg.mouse.move(5,5); pg.wait_for_timeout(300)
    R=pg.evaluate("""(()=>{const o={};for(const id of ['start-button','training-button','experiment-button','info']){const e=document.getElementById(id);if(!e)continue;const r=e.getBoundingClientRect();o[id]=[r.left,r.top,r.width,r.height];}return o})()""")
    print(json.dumps(R))
    Image.open(io.BytesIO(pg.screenshot())).convert('RGB').save(f'ch_{W}x{H}.png')
    b.close()
if os.path.exists('shot_4.bmp'): os.remove('shot_4.bmp')
env=dict(os.environ, NGON_WINDOW=f'{W}x{H}', NGON_AUTOPLAY='8', NGON_AUTOPLAY_SHOT='4')
subprocess.run(['/home/claude/n-gon-c/ngon'],env=env,capture_output=True,timeout=120)
c=np.array(Image.open('shot_4.bmp').convert('RGB')).astype(int)
Image.fromarray(c.astype('uint8')).save(f'c_{W}x{H}.png')
h=np.array(Image.open(f'ch_{W}x{H}.png').convert('RGB')).astype(int)
d=np.abs(c-h).max(2)
print('total >4:',int((d>4).sum()),'of',d.size)
for k,v in R.items():
    x,y,w,hh=v; x0,y0=int(x)-2,int(y)-2; x1,y1=int(x+w)+3,int(y+hh)+3
    print(k,[round(t,2) for t in v],'>4:',int((d[y0:y1,x0:x1]>4).sum()),'max',int(d[y0:y1,x0:x1].max()))
Image.fromarray(((d>4)*255).astype('uint8')).save(f'd_{W}x{H}.png')
