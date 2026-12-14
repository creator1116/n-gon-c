from playwright.sync_api import sync_playwright
from PIL import Image
import numpy as np, math
F=math.floor; Rn=lambda v:F(v+.5)
f32=np.float32
def S(px): return F(float(f32(f32(px)*f32(100))))/100
def A(px,mono): return Rn((1901 if mono else 1854)*S(px)/2048)
def T(px,mono): return math.ceil(A(px,mono)/3+max(1,S(px)/10)/2-.5)
def G(px): return max(1,math.ceil(max(1,px/10)/2))
cells=[(s,'Arial,sans-serif',False) for s in (11.0989,13.0125,14.352,12.064,12.1992,15.5384,18.2175,20.0928,13.0125*12.064/12.064/0.92)]+[(s,'monospace',True) for s in (9.4341,11.0606,12.1992,19.2,10.25)]
html=''.join(f'<div style="position:absolute;left:10px;top:{20+i*60+0.37*i%1}px;font:{s}px {fam};line-height:40px;white-space:pre"><span>H</span><span style="text-decoration:underline">  </span><span style="text-decoration:line-through">  </span></div>' for i,(s,fam,mo) in enumerate(cells))
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox'])
    pg=b.new_page(viewport={'width':300,'height':40+60*len(cells)},device_scale_factor=1)
    pg.set_content(f'<body style="margin:0;background:#fff">{html}</body>'); pg.screenshot(path='pin.png'); b.close()
im=255-np.array(Image.open('pin.png').convert('L')).astype(float)
ok=0
for i,(s,fam,mo) in enumerate(cells):
    reg=im[20+i*60:20+i*60+58, 10:290]
    base=int(np.where(reg[:, :max(2,int(s*0.5))].max(1)>100)[0].max()+1)
    xs=[c for c in np.where(reg.max(0)>0)[0] if c>int(s*0.75)+1]; mid=(min(xs)+max(xs))//2
    def band(a,bb):
        r=np.where(reg[:,a:bb].mean(1)>180)[0]; return (int(r.min()-base),int(r.max()-r.min()+1))
    ul=band(min(xs)+2,mid-2); st=band(mid+2,max(xs)-2); th=max(1,F(s/10))
    m=(ul==(G(s),th) and st==(-T(s,mo),th)); ok+=m
    print(f'{s:8.4f} {"mono " if mo else "Arial"} chrome ul {ul} strike {st} | C ul ({G(s)}, {th}) strike ({-T(s,mo)}, {th}) {"OK" if m else "MISS"}')
print(ok,'/',len(cells))
