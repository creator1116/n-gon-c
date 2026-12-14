# decoration rows against the glyph baseline row at every quantized size S = k/100 (8.00 .. 24.00), device scale 1
from playwright.sync_api import sync_playwright
from PIL import Image
import numpy as np, sys, json
fam=sys.argv[1]; ks=list(range(800,2401))
C=10; W=130; H=60
html=''.join(f'<div style="position:absolute;left:{10+(i%C)*W}px;top:{20+(i//C)*H}px;font:{k/100+0.0004}px {fam};line-height:40px;white-space:pre"><span>H</span><span style="text-decoration:underline">  </span><span style="text-decoration:line-through">  </span></div>' for i,k in enumerate(ks))
rows=(len(ks)+C-1)//C
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox'])
    pg=b.new_page(viewport={'width':10+C*W,'height':40+rows*H},device_scale_factor=1)
    pg.set_content(f'<body style="margin:0;background:#fff">{html}</body>'); pg.screenshot(path='d.png'); b.close()
im=255-np.array(Image.open('d.png').convert('L')).astype(float)
out={}
for i,k in enumerate(ks):
    s=k/100; x0=10+(i%C)*W; y0=20+(i//C)*H; reg=im[y0:y0+H, x0:x0+W-2]
    base=int(np.where(reg[:, :max(2,int(s*0.5))].max(1)>100)[0].max()+1)
    xs=[c for c in np.where(reg.max(0)>0)[0] if c>int(s*0.75)+1]; mid=(min(xs)+max(xs))//2
    def band(a,bb):
        r=np.where(reg[:,a:bb].mean(1)>180)[0]; return (int(r.min()-base),int(r.max()-r.min()+1))
    out[k]=(band(min(xs)+2,mid-2),band(mid+2,max(xs)-2))
prev=None
for k in ks:
    if out[k]!=prev: print(k/100, 'ul',out[k][0],'strike',out[k][1])
    prev=out[k]
json.dump({str(k):v for k,v in out.items()},open(sys.argv[2],'w'))
