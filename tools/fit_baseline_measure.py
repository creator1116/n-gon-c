# Chrome 153 at device scale 1: glyph baseline row and decoration rows for random (size, line-height, fractional top) line boxes
from playwright.sync_api import sync_playwright
from PIL import Image
import numpy as np, random, json, sys
fam=sys.argv[1]; N=int(sys.argv[2]); seed=int(sys.argv[3])
R=random.Random(seed)
game=[11.0989,13.0125,14.352,12.064,9.4341,12.1992,11.0606,19.2,10.25]
cells=[]
for k in range(N):
    s=R.choice(game) if k%3==0 else round(R.uniform(8,24),4)
    L=R.choice([16.769,20.2259,24.96,s*1.2,s*1.3,s*1.5,round(R.uniform(s*1.05,s*1.8),4)])
    L=max(L,s*1.05)
    f=round(R.uniform(0,1),4)
    cells.append((s,L,f))
C=9; W=140; H=64
html=''.join(f'<div style="position:absolute;left:{10+(k%C)*W}px;top:{20+(k//C)*H+f}px;font:{s}px {fam};line-height:{L}px;white-space:pre"><span>H</span><i style="display:inline-block;width:0;height:0"></i><span style="text-decoration:underline">  </span><span style="text-decoration:line-through">  </span></div>' for k,(s,L,f) in enumerate(cells))
rows=(N+C-1)//C
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox'])
    pg=b.new_page(viewport={'width':10+C*W,'height':40+rows*H},device_scale_factor=1)
    pg.set_content(f'<body style="margin:0;background:#fff">{html}</body>'); pg.screenshot(path='m.png'); js=pg.evaluate("""()=>[...document.querySelectorAll('body>div')].map(d=>{const r=d.getBoundingClientRect(),i=d.querySelector('i').getBoundingClientRect();return [r.top,i.top]})"""); b.close()
im=255-np.array(Image.open('m.png').convert('L')).astype(float)
out=[]
for k,(s,L,f) in enumerate(cells):
    x0=10+(k%C)*W; y0=20+(k//C)*H
    reg=im[y0:y0+H, x0:x0+W-2]
    hw=max(2,int(s*0.5))
    dk=np.where(reg[:, :hw].max(1)>100)[0]
    base=int(dk.max()+1)
    xs=[c for c in np.where(reg.max(0)>0)[0] if c>int(s*0.75)+1]
    mid=(min(xs)+max(xs))//2
    def band(a,bb):
        r=np.where(reg[:,a:bb].mean(1)>180)[0]
        return [int(r.min()-base),int(r.max()-r.min()+1)] if len(r) else None
    out.append(dict(s=s,L=L,f=f,base=base,dtop=js[k][0]-y0,jb=js[k][1]-y0,ul=band(min(xs)+2,mid-2),st=band(mid+2,max(xs)-2)))
json.dump(out,open(f'j_{seed}.json','w'))
print(len(out),'cells')
