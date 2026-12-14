from playwright.sync_api import sync_playwright
import sys
sizes=[float(x) for x in sys.argv[2:]]; fam=sys.argv[1]
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox'])
    for s in sizes:
        ctx=b.new_context(); pg=ctx.new_page()
        pg.set_content(f'<div style="position:absolute;top:0;line-height:100px;font:{s}px {fam}"><span>H</span><i style="display:inline-block;width:0;height:0"></i></div>')
        A,D=pg.evaluate("()=>{const a=document.querySelector('span').getBoundingClientRect(),b=document.querySelector('i').getBoundingClientRect();return [b.top-a.top,a.bottom-b.top]}")
        print(s,A,D, round(s*1854/2048,4) if 'Arial' in fam else round(s*1901/2048,4)); ctx.close()
    b.close()
