"""Textwerkzeug im Zeichen-Editor (Weboberflaeche, headless Chromium mit simulierter API):
Eingabefenster, Schriftliste aus RB_FONT_NAMES, Farbe aus der Palette, schwebender Block, Verschieben,
Festsetzen/Verwerfen, Rueckgaengig, Symbole, Parität mit dem Lauftext-Maler.
Aufruf: python tests/test_browser_text_0804.py [Screenshot-Ordner]
Nicht geprueft: echtes iPhone/Safari."""
import re, sys, json
from pathlib import Path
from playwright.sync_api import sync_playwright
ROOT = Path(__file__).resolve().parents[1]
SHOTS = Path(sys.argv[1]) if len(sys.argv) > 1 else None
_src = (ROOT / 'tests/test_browser_ui_0804.py').read_text(encoding='utf8')
_ns = {'__file__': str(ROOT / 'tests/test_browser_ui_0804.py'), 'sys': sys, 're': re, 'json': json, 'Path': Path}
exec(_src[:_src.index('with sync_playwright() as pw:')].replace('SHOTS = Path(sys.argv[1]) if len(sys.argv) > 1 else None', 'SHOTS = None'), _ns)
boot, check, fails, html = _ns['boot'], _ns['check'], _ns['fails'], _ns['html']

def cellpos(page, cx, cy):
    return page.evaluate("([cx,cy])=>{const r=ADC.getBoundingClientRect(),c=adCellSize();return {x:r.left+AD.ox+(cx+.5)*c,y:r.top+AD.oy+(cy+.5)*c}}", [cx, cy])
def count(page):
    return page.evaluate("AD.frames[AD.cur].reduce((n,v)=>n+(v?1:0),0)")
def shot(page, name):
    if SHOTS: SHOTS.mkdir(parents=True, exist_ok=True); page.screenshot(path=str(SHOTS / name))

with sync_playwright() as pw:
    browser = pw.chromium.launch(headless=True, args=['--no-sandbox', '--disable-dev-shm-usage'])
    ctx, page, errs = boot(browser, 844, 390, touch=False)
    page.evaluate("navigate('editor')"); page.wait_for_timeout(200)
    page.evaluate("adOpen([new Uint8Array(64*16),new Uint8Array(64*16)],{})"); page.wait_for_timeout(400)
    check(page.locator('[data-tool="text"]').first.is_visible(), 'Werkzeug „Text“ sichtbar')
    page.locator('[data-tool="text"]').first.click()
    check(page.evaluate("AD.tool")=='text', 'Werkzeug gewaehlt')
    # Tippen ins Bild -> Fenster
    p = cellpos(page, 20, 8); page.mouse.click(p['x'], p['y']); page.wait_for_timeout(150)
    check(page.locator('#adTextDlg').is_visible(), 'Antippen oeffnet das Textfenster')
    check(page.locator('#adTextGo').is_disabled(), 'leer: „Einsetzen“ gesperrt')
    names = page.evaluate("[...document.querySelectorAll('#adTextFonts button')].map(b=>b.textContent)")
    check(names == page.evaluate("RB_FONT_NAMES"), f'Schriftliste = gemeinsame Schriftliste {names}')
    check(page.locator('#adTextColors button').count() == 7, '7 Farben im Fenster')
    # Rot, Original Normal
    page.locator('#adTextColors button[data-c="4"]').click()
    page.locator('#adTextFonts button').nth(0).click()
    page.fill('#adTextInput', 'Hi'); page.wait_for_timeout(100)
    check(page.locator('#adTextGo').is_enabled(), 'Text da: „Einsetzen“ frei')
    page.keyboard.press('Enter'); page.wait_for_timeout(150)
    check(not page.locator('#adTextDlg').is_visible() and page.locator('#adTextBar').is_visible(), 'Enter setzt ein, Leiste ✓/✗ sichtbar')
    f = page.evaluate("({x:AD.flt.x,y:AD.flt.y,w:AD.flt.w,h:AD.flt.h,cols:[...new Set(AD.flt.px)]})")
    check(sorted(f['cols']) == [0, 4], f'Block rot ({f["cols"]})')
    check(count(page) == 0, 'Block schwebt noch, Bild unveraendert')
    # Paritaet mit dem Lauftext-Maler: gleiche Pixel
    ref = page.evaluate("""()=>{const toks=rbTokensOf('Hi',[],[],4,3),out=[];rbDrawTokens(null,toks,3,rbTop(3),0,0,(x,y,n)=>{if(n)out.push(x+','+y)});
      const xs=out.map(s=>+s.split(',')[0]),ys=out.map(s=>+s.split(',')[1]),x0=Math.min(...xs),y0=Math.min(...ys);return out.map(s=>{const[a,b]=s.split(',');return (a-x0)+','+(b-y0)}).sort().join(';')}""")
    got = page.evaluate("(()=>{const f=AD.flt,o=[];for(let j=0;j<f.h;j++)for(let i=0;i<f.w;i++)if(f.px[j*f.w+i])o.push(i+','+j);return o.sort().join(';')})()")
    check(ref == got, 'Pixel entsprechen dem Lauftext-Maler')
    shot(page, 'text_float.png')
    # Verschieben per Ziehen
    x0 = f['x']; q = cellpos(page, f['x'] + 1, f['y'] + 2)
    page.mouse.move(q['x'], q['y']); page.mouse.down(); r = cellpos(page, f['x'] + 11, f['y'] + 2); page.mouse.move(r['x'], r['y'], steps=6); page.mouse.up(); page.wait_for_timeout(100)
    check(page.evaluate("AD.flt.x") == x0 + 10 and page.evaluate("!!AD.txt"), 'Ziehen verschiebt, Block bleibt schwebend')
    # Farbe wechseln -> Block neu
    page.locator('#adColors button[data-c="2"]').click()
    check(page.evaluate("[...new Set(AD.flt.px)].sort().join()") == '0,2', 'Palettenfarbe aendert den schwebenden Text')
    # Aendern: Schrift Fett
    page.locator('#adTextEdit').click(); page.wait_for_timeout(100)
    check(page.input_value('#adTextInput') == 'Hi', 'Aendern zeigt den Text')
    w0 = page.evaluate("AD.flt.w"); page.locator('#adTextFonts button').nth(1).click(); page.fill('#adTextInput', 'Hallo'); page.locator('#adTextGo').click(); page.wait_for_timeout(100)
    check(page.evaluate("AD.flt.w") > w0 and page.evaluate("AD.flt.x") == x0 + 10, 'Text/Schrift geaendert, Lage bleibt')
    # Festsetzen
    page.locator('#adTextOk').click(); page.wait_for_timeout(100)
    n1 = count(page)
    check(n1 > 10 and page.evaluate("!AD.flt&&!AD.txt") and not page.locator('#adTextBar').is_visible(), f'✓ setzt fest ({n1} Pixel)')
    page.locator('#adUndo').click(); page.wait_for_timeout(100)
    check(count(page) == 0, 'Rueckgaengig nimmt den Text in einem Schritt zurueck')
    page.locator('#adRedo').click(); page.wait_for_timeout(100)
    check(count(page) == n1, 'Wiederherstellen bringt ihn zurueck')
    # Verwerfen
    page.locator('#adClear').evaluate("e=>0") if False else None
    p = cellpos(page, 5, 4); page.mouse.click(p['x'], p['y']); page.wait_for_timeout(100)
    page.fill('#adTextInput', 'Weg'); page.keyboard.press('Enter'); page.wait_for_timeout(100)
    u = page.evaluate("AD.undo.length"); page.locator('#adTextNo').click(); page.wait_for_timeout(100)
    check(count(page) == n1 and page.evaluate("!AD.flt&&!AD.txt&&AD.undo.length")==u-1, '✗ verwirft ohne Spur')
    # alle Schriften rendern etwas; Mini grossgeschrieben
    for i in range(4):
        r = page.evaluate("(i)=>{const r=adTextRender('Äpfel ç $ €',i,7);return r?[r.w,r.h]:null}", i)
        check(r is not None and r[0] > 10, f'Schrift {i} rendert ({r})')
    # Breiter als das Bild
    r = page.evaluate("adTextRender('Ein langer Text ueber die ganze Tafel hinaus',0,7).w")
    check(r > 64, f'Text darf breiter als 64 sein ({r}), wird beim Festsetzen beschnitten')
    # Symbol aus dem Symbolfenster
    p = cellpos(page, 40, 8); page.mouse.click(p['x'], p['y']); page.wait_for_timeout(100)
    page.locator('#adTextSym').click(); page.wait_for_timeout(300)
    check(page.evaluate("getComputedStyle(document.getElementById('symbolOverlay')).zIndex")=='500' and page.locator('#symbolOverlay').is_visible(), 'Symbolfenster liegt ueber dem Editor')
    page.locator('#symbolOverlay .symbol-grid button').first.click(); page.wait_for_timeout(100)
    val = page.input_value('#adTextInput')
    check(len(val) >= 1, f'Symbol landet im Textfeld ({val!r})')
    page.locator('#symbolClose').click(); page.wait_for_timeout(150)
    check(page.evaluate("!document.getElementById('symbolOverlay').classList.contains('over-editor')"), 'z-Index wieder normal')
    check(page.locator('#adTextGo').is_enabled(), 'Symbol ergibt einen Block')
    page.locator('#adTextGo').click(); page.wait_for_timeout(100)
    shot(page, 'text_symbol.png')
    page.evaluate("adSetTool('pen')"); page.wait_for_timeout(50)
    check(page.evaluate("!AD.flt&&!AD.txt") and count(page) > n1, 'Werkzeugwechsel setzt fest')
    page.evaluate("document.getElementById('adBack').click()") if False else None
    check(not errs, f'keine JS-Fehler {errs[:2]}')
    ctx.close(); browser.close()
print('FAILS:', len(fails))
sys.exit(1 if fails else 0)
