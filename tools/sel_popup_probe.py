# turn 481: Chrome 153's <select> popups in the pause menu's right column. The popup is a page Blink writes itself
# (InternalPopupMenu::WriteDocument, internal_popup_menu.cc at 153.0.8010.12) with list_picker.js / picker_common.js; headless
# screenshots do not show that window, so this rebuilds its document from the same sources (/tmp/lp153, raw.githubusercontent.com
# chromium/chromium/153.0.8010.12/third_party/blink/renderer/core/html/forms/...) with the real select's config, runs it, and reads the
# window rect list_picker.js asks for (setWindowRect) and its pixels.
# python3 tools/sel_popup_probe.py "<NGON_PAUSE_TECHS list>" out.json ; the C: NGON_SEL_DUMP=1 (SELHIT / SELPOP lines on stderr)
from playwright.sync_api import sync_playwright
import json, sys, os
W=int(os.environ.get('NGON_W','1600')); PT=sys.argv[1]; OUT=sys.argv[2]; L='/tmp/lp153/'
rd=lambda f: open(L+f).read()
def doc(opts, sel, fs, anchor):
    css=rd('picker_common.css')+rd('list_picker.css')
    css+="option, optgroup {padding-top: 4px;}\noption {padding-bottom: 4px;min-block-size: 24px;display: flex;align-items: center;}\n"
    css+="option {display: block;align-content: center;min-inline-size: 24px;min-block-size: 24px;box-sizing: border-box;}\n"
    args={'selectedIndex':sel,'baseStyle':{'backgroundColor':'rgb(239, 239, 239)','color':'rgb(0, 0, 0)','textTransform':'none','textAlign':'start','fontSize':fs,'fontStyle':'normal','fontVariant':'','fontFamily':'Arial'},
          'children':[{'label':o,'value':i,'style':{}} for i,o in enumerate(opts)],'anchorRectInScreen':anchor,'zoomFactor':1,'scaleFactor':1,'isRTL':False,'paddingStart':4}
    stub="window.__rect=null;window.pagePopupController={setWindowRect:(x,y,w,h)=>{window.__rect=[x,y,w,h]},setValueAndClosePopup:()=>{},closePopup:()=>{},setValue:()=>{},setMenuListOptionsBoundsInAXTree:()=>{}};\n"
    return ("<!DOCTYPE html><head><meta charset='UTF-8'><meta name='color-scheme' content='only light'><style>\n"+css+"</style></head><body><div id=main>Loading...</div><script>\n"+stub+
            "window.dialogArguments = "+json.dumps(args)+";\n"+rd('picker_common.js')+rd('list_picker.js')+"</script></body>\n")
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox'])
    pg=b.new_page(viewport={'width':W,'height':900},device_scale_factor=1)
    pg.goto('file:///tmp/t477/web/index.html'); pg.wait_for_timeout(1500)
    pg.evaluate("simulation.startGame()"); pg.wait_for_timeout(1200)
    pg.evaluate("""(pt)=>{b.giveGuns("nail gun",22); b.giveGuns("missiles",22);
      for (const n of pt.split(',')) { if (n[0]==='-') tech.removeTech(tech.tech.findIndex(t=>t.name===n.slice(1)), true); else if (n) tech.giveTech(n); }
      simulation.paused = true; build.pauseGrid();}""", PT)
    pg.wait_for_timeout(300)
    sels=pg.evaluate("""()=>[...document.querySelectorAll('#pause-grid-right select')].map(s=>{const r=s.getBoundingClientRect();
      const x=Math.round(r.left), y=Math.round(r.top); return {card:s.closest('.pause-grid-module').id, onchange:s.getAttribute('onchange'), raw:[r.left,r.top,r.width,r.height],
      anchor:{x:x,y:y,width:Math.round(r.right)-x,height:Math.round(r.bottom)-y}, opts:[...s.options].map(o=>o.label), sel:s.selectedIndex, fs:parseFloat(getComputedStyle(s).fontSize)}})""")
    pp=b.new_page(viewport={'width':W,'height':900},device_scale_factor=1)
    for k,s in enumerate(sels):
        open(f'/tmp/selpop{k}.html','w').write(doc(s['opts'],s['sel'],s['fs'],s['anchor']))
        pp.goto(f'file:///tmp/selpop{k}.html'); pp.wait_for_timeout(250)
        s['rect']=pp.evaluate("()=>window.__rect"); s['scroll']=pp.evaluate("()=>document.querySelector('select').scrollTop")
        r=s['rect']; pp.screenshot(path=f'/tmp/selpop{k}.png', clip={'x':0,'y':0,'width':r[2],'height':r[3]})
    json.dump(sels,open(OUT,'w'),indent=0)
    for s in sels: print(s['card'], s['onchange'][15:40], s['anchor'], 'rect', s['rect'], 'scroll', s['scroll'], 'sel', s['sel'], len(s['opts']))
    b.close()
