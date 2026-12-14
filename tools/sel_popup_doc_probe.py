# turn 481: Chrome 153's <select> popup (InternalPopupMenu::WriteDocument) rebuilt as a page and measured
import json, sys
from playwright.sync_api import sync_playwright
L='/tmp/lp153/'
rd=lambda f: open(L+f).read()
def doc(opts, sel, fs, anchor):
    css=rd('picker_common.css')+rd('list_picker.css')
    css+="option, optgroup {padding-top: 4px;}\noption {padding-bottom: 4px;min-block-size: 24px;display: flex;align-items: center;}\n"
    css+="option {display: block;align-content: center;min-inline-size: 24px;min-block-size: 24px;box-sizing: border-box;}\n"
    args={'selectedIndex':sel,'baseStyle':{'backgroundColor':'rgb(239, 239, 239)','color':'rgb(0, 0, 0)','textTransform':'none','textAlign':'start','fontSize':fs,'fontStyle':'normal','fontVariant':'','fontFamily':'Arial'},
          'children':[{'label':o,'value':i,'style':{}} for i,o in enumerate(opts)],
          'anchorRectInScreen':anchor,'zoomFactor':1,'scaleFactor':1,'isRTL':False,'paddingStart':4}
    stub="window.__rect=null;window.pagePopupController={setWindowRect:(x,y,w,h)=>{window.__rect=[x,y,w,h]},setValueAndClosePopup:(a,v)=>{window.__closed=v},closePopup:()=>{window.__closed='x'},setValue:v=>{window.__val=v},setMenuListOptionsBoundsInAXTree:()=>{}};\n"
    return ("<!DOCTYPE html><head><meta charset='UTF-8'><meta name='color-scheme' content='only light'><style>\n"+css+
            "</style></head><body><div id=main>Loading...</div><script>\n"+stub+"window.dialogArguments = "+json.dumps(args)+";\n"+rd('picker_common.js')+rd('list_picker.js')+"</script></body>\n")
CASES=json.load(open(sys.argv[1]))
res=[]
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox'])
    pg=b.new_page(viewport={'width':1600,'height':900},device_scale_factor=1)
    errs=[]; pg.on('pageerror',lambda e: errs.append(str(e)))
    for k,c in enumerate(CASES):
        open(f'pop{k}.html','w').write(doc(c['opts'],c['sel'],c['fs'],c['anchor']))
        pg.goto(f'file:///tmp/t481/pop{k}.html'); pg.wait_for_timeout(300)
        r=pg.evaluate("""()=>{const s=document.querySelector('select');const cs=getComputedStyle(s);
          const o=[...s.options].map(e=>{const r=e.getBoundingClientRect();const rg=document.createRange();rg.selectNodeContents(e);const t=[...rg.getClientRects()].map(q=>[q.left,q.top,q.width,q.height]);return [r.left,r.top,r.width,r.height,t]});
          return {rect:window.__rect, sel:[s.offsetLeft,s.offsetTop,s.offsetWidth,s.offsetHeight,s.clientWidth,s.clientHeight,s.scrollHeight], border:cs.borderTopWidth+' '+cs.borderTopColor+' '+cs.borderTopStyle, pad:cs.padding, lh:cs.lineHeight, bodyfont:getComputedStyle(document.body).font, opts:o, selidx:s.selectedIndex, focus:document.activeElement===s, sw:getScrollbarWidth()}}""")
        pg.screenshot(path=f'pop{k}.png', clip={'x':0,'y':0,'width':max(10,r['sel'][2]+4),'height':max(10,r['sel'][3]+4)})
        r['case']=c; res.append(r)
    b.close()
json.dump({'res':res,'errs':errs},open('popup_res.json','w'),indent=1)
for r in res: print(r['case']['opts'][:2], 'rect',r['rect'],'sel',r['sel'],r['border'],r['pad'],r['focus'],'sw',r['sw']); print('  ',[[round(v,3) for v in o[:4]] for o in r['opts'][:3]], [[round(v,3) for v in o[4][0]] if o[4] else None for o in r['opts'][:2]])
print(errs[:3])
