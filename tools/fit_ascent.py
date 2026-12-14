# Blink's integer ascent / descent per font size, read from layout: an inline span's box is baseline - A .. baseline + D
from playwright.sync_api import sync_playwright
import json, sys
fam=sys.argv[1]; lo,hi,st=8.0,24.0,0.001
n=int(round((hi-lo)/st))+1
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox'])
    pg=b.new_page(viewport={'width':800,'height':600})
    pg.set_content('<body style="margin:0"></body>')
    out=pg.evaluate("""([fam,lo,st,n])=>{const r=[];const d=document.createElement('div');d.style.cssText='position:absolute;top:0;left:0;line-height:100px;font-family:'+fam;
      const sp=document.createElement('span');sp.textContent='H';const m=document.createElement('i');m.style.cssText='display:inline-block;width:0;height:0';
      d.appendChild(sp);d.appendChild(m);document.body.appendChild(d);
      for(let k=0;k<n;k++){const s=+(lo+k*st).toFixed(4);d.style.fontSize=s+'px';const a=sp.getBoundingClientRect(),b=m.getBoundingClientRect();r.push([s,b.top-a.top,a.bottom-b.top,b.top]);}return r;}""",[fam,lo,st,n])
    b.close()
json.dump(out,open(sys.argv[2],'w')); print(len(out))
