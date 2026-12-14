# Chrome 153's #info panels (turn 491): python3 tools/info_probe.py N  (N = 0 settings, 1 controls, 2 updates, 3 about) writes info_N.png and info_N.json
# (every box and text run of that open panel at 1300 x 800) in the current directory. Needs playwright, /usr/bin/google-chrome, the n-gon page at /tmp/t477/web.
import io, json, sys
from PIL import Image
from playwright.sync_api import sync_playwright
W,H=1300,800
JS="""(sel)=>{const out=[];const root=document.querySelector(sel);
const walk=(e)=>{const cs=getComputedStyle(e);const r=e.getBoundingClientRect();
 out.push({tag:e.tagName,id:e.id,cls:e.className&&e.className.baseVal!==undefined?e.className.baseVal:e.className,r:[r.left,r.top,r.width,r.height],fs:cs.fontSize,fw:cs.fontWeight,col:cs.color,bg:cs.backgroundColor,bd:cs.borderTopWidth+' '+cs.borderTopColor+' '+cs.borderRadius,pad:cs.padding,lh:cs.lineHeight,ff:cs.fontFamily,op:cs.opacity});
 for(const c of e.childNodes){ if(c.nodeType===3&&c.textContent.trim()){const rg=document.createRange();rg.selectNodeContents(c);for(const q of rg.getClientRects())out.push({text:c.textContent.trim().slice(0,60),r:[q.left,q.top,q.width,q.height],parent:e.tagName});}
 else if(c.nodeType===1) walk(c);} };
walk(root);return out}"""
which=sys.argv[1]
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox','--allow-file-access-from-files'])
    pg=b.new_page(viewport={'width':W,'height':H})
    pg.goto('file:///tmp/t477/web/index.html'); pg.wait_for_timeout(7500)
    if which!='none':
        pg.evaluate(f"(()=>{{const d=[...document.querySelectorAll('#info details')][{which}]; d.open=true;}})()"); pg.wait_for_timeout(400)
    pg.mouse.move(5,5); pg.wait_for_timeout(200)
    Image.open(io.BytesIO(pg.screenshot())).save(f'info_{which}.png')
    json.dump(pg.evaluate(JS,'#info'),open(f'info_{which}.json','w'),indent=0)
    b.close()
