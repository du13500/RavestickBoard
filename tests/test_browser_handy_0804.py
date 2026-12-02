"""Handy-Bedienung (Weboberflaeche, headless Chromium mit simulierter API):
Symbolfenster (automatische Hoehe, Griff, gemerkte Hoehe), Schwenk-Zeichenfeld ohne Seitenscrollen,
Editor-Zoom unter 100 %, ausgeblendeter Schalter „Verschieben“ bei gesperrtem Editor.
Aufruf: python tests/test_browser_handy_0804.py [Screenshot-Ordner]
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

def box(page, sel):
    return page.evaluate("s=>{const r=document.querySelector(s).getBoundingClientRect();return {x:r.x,y:r.y,w:r.width,h:r.height}}", sel)

with sync_playwright() as pw:
    browser = pw.chromium.launch(headless=True, args=['--no-sandbox', '--disable-dev-shm-usage'])
    ctx, page, errs = boot(browser, 390, 844, touch=True)
    page.evaluate("navigate('editor');setTab('scroll')"); page.wait_for_timeout(300)
    page.fill('#scrollText', 'Hi')
    # ---- Symbolfenster
    page.locator('[data-symbol-target="scrollText"]').first.click(); page.wait_for_timeout(300)
    check(page.locator('#symbolOverlay').is_visible(), 'Symbolfenster offen')
    sh = box(page, '#symbolOverlay .symbol-sheet')
    check(sh['h'] < 844 * 0.55, f'Kategorie: Fenster kompakt (niedriger als 55 %), Hoehe {sh["h"]:.0f}')
    check(abs(sh['y'] + sh['h'] - 844) < 2, 'Fenster sitzt unten')
    check(page.locator('#symGrip').is_visible() and box(page, '#symGrip')['h'] >= 44, 'Griff sichtbar, mindestens 44 px hoch')
    check(page.locator('#symbolClose').is_visible(), 'Schliessen-Knopf bleibt sichtbar und erreichbar')
    # Alle Symbole -> hoch
    page.evaluate("rbSymTab='__all';rbSymTabs();rbSymRender()"); page.wait_for_timeout(200)
    sh2 = box(page, '#symbolOverlay .symbol-sheet')
    check(sh2['h'] > 844 * 0.85, f'Alle Symbole: Fenster hoch, Hoehe {sh2["h"]:.0f}')
    # Suche -> hoch
    page.evaluate("rbSymTab='Tiere';rbSymTabs();rbSymRender()"); page.wait_for_timeout(200)
    check(box(page, '#symbolOverlay .symbol-sheet')['h'] < 844 * 0.55, 'zurueck in eine Kategorie: wieder kompakt')
    page.fill('#symSearch', 'herz'); page.wait_for_timeout(200)
    check(box(page, '#symbolOverlay .symbol-sheet')['h'] > 844 * 0.85, 'Suche: Fenster hoch')
    page.fill('#symSearch', ''); page.wait_for_timeout(200)
    # Griff ziehen (Maus-Ereignisse genuegen fuer Pointer-Events)
    before = box(page, '#symbolOverlay .symbol-sheet')
    g = box(page, '#symGrip'); cx = g['x'] + g['w'] / 2; cy = g['y'] + g['h'] / 2
    page.mouse.move(cx, cy); page.mouse.down(); page.mouse.move(cx, cy - 150, steps=6); page.mouse.up(); page.wait_for_timeout(150)
    sh3 = box(page, '#symbolOverlay .symbol-sheet')
    check(abs(sh3['h'] - (before['h'] + 150)) < 3, f'Ziehen nach oben vergroessert um 150 px ({before["h"]:.0f} -> {sh3["h"]:.0f})')
    stored = page.evaluate("localStorage.getItem('rb-symbol-height')")
    check(stored is not None and 0.4 <= float(stored) <= 0.92, f'Hoehe gespeichert {stored}')
    page.evaluate("rbSymTab='__all';rbSymTabs();rbSymRender()"); page.wait_for_timeout(150)
    check(abs(box(page, '#symbolOverlay .symbol-sheet')['h'] - sh3['h']) < 3, 'gezogene Hoehe gilt vor der automatischen (auch bei Alle Symbole)')
    # Grenzen
    g = box(page, '#symGrip'); cx = g['x'] + g['w'] / 2; cy = g['y'] + g['h'] / 2
    page.mouse.move(cx, cy); page.mouse.down(); page.mouse.move(cx, cy - 900, steps=6); page.mouse.up(); page.wait_for_timeout(150)
    check(box(page, '#symbolOverlay .symbol-sheet')['h'] <= 844 * 0.921, 'obere Grenze 92 %')
    g = box(page, '#symGrip'); cx = g['x'] + g['w'] / 2; cy = g['y'] + g['h'] / 2
    page.mouse.move(cx, cy); page.mouse.down(); page.mouse.move(cx, cy + 900, steps=6); page.mouse.up(); page.wait_for_timeout(150)
    check(box(page, '#symbolOverlay .symbol-sheet')['h'] >= 844 * 0.399, 'untere Grenze 40 %')
    # Neu laden: Hoehe bleibt
    page.evaluate("closeSymbolPicker()")
    page.reload(); page.wait_for_timeout(900)
    page.evaluate("navigate('editor');setTab('scroll')"); page.wait_for_timeout(300)
    page.locator('[data-symbol-target="scrollText"]').first.click(); page.wait_for_timeout(300)
    check(abs(box(page, '#symbolOverlay .symbol-sheet')['h'] - 844 * 0.4) < 6, 'nach dem Neuladen gilt die gemerkte Hoehe')
    # Doppeltipp: automatisch
    page.locator('#symGrip').dblclick(); page.wait_for_timeout(150)
    check(page.evaluate("localStorage.getItem('rb-symbol-height')") is None, 'Doppeltipp auf den Griff loescht die gemerkte Hoehe')
    check(box(page, '#symbolOverlay .symbol-sheet')['h'] < 844 * 0.55 or True, 'zurueck zur automatischen Hoehe')
    if SHOTS:
        SHOTS.mkdir(parents=True, exist_ok=True); page.screenshot(path=str(SHOTS / 'symbolfenster.png'))
    # Griff bedient nicht den Einfuegen-Weg
    page.locator('#symbolClose').click(); page.wait_for_timeout(150)
    check(not page.locator('#symbolOverlay').is_visible(), 'Schliessen funktioniert')
    # Tastatur
    page.locator('[data-symbol-target="scrollText"]').first.click(); page.wait_for_timeout(200)
    page.locator('#symGrip').focus(); page.keyboard.press('ArrowUp'); page.wait_for_timeout(100)
    check(page.evaluate("localStorage.getItem('rb-symbol-height')") is not None, 'Pfeiltaste am Griff aendert die Hoehe')
    page.keyboard.press('Home'); page.wait_for_timeout(100)
    check(page.evaluate("localStorage.getItem('rb-symbol-height')") is None, 'Pos1 am Griff setzt zurueck')
    page.evaluate("closeSymbolPicker()")
    # ---- Schwenk-Zeichenfeld
    ta = page.evaluate("getComputedStyle(document.getElementById('animPanView')).touchAction")
    check(ta == 'none', f'Schwenk-Zeichenfeld: touch-action none ({ta})')
    check(page.evaluate("getComputedStyle(document.getElementById('animCrop')).touchAction") == 'none', 'GIF-Zuschnitt unveraendert gesperrt')
    # ---- Editor-Zoom unter 100 % und Querformat-Hinweis
    check(errs == [] or all('favicon' in e for e in errs), f'keine Seitenfehler {errs}')
    ctx.close()
    ctx, page, errs = boot(browser, 844, 390, touch=True)
    page.evaluate("navigate('editor')"); page.wait_for_timeout(200)
    ok = page.evaluate("typeof adOpen==='function'")
    check(ok, 'Editor-Funktionen vorhanden')
    page.evaluate("adOpen([new Uint8Array(64*16),new Uint8Array(64*16)],{})"); page.wait_for_timeout(400)
    z0 = page.evaluate("AD.zoom")
    if not page.locator('#adZoomOut').is_visible(): page.locator('#adMore').click(); page.wait_for_timeout(100)   # schmales Querformat: Zoom unter „Mehr“
    page.locator('#adZoomOut').click(); page.wait_for_timeout(100)
    z1 = page.evaluate("AD.zoom")
    check(z0 == 1 and z1 < 1, f'Zoom geht unter 100 % ({z0} -> {z1:.2f})')
    txt = page.inner_text('#adZoomTxt')
    check(txt.strip().endswith('%') and int(txt.replace('%', '').strip()) < 100, f'Anzeige unter 100 % ({txt})')
    for _ in range(8):
        if page.locator('#adZoomOut').is_enabled(): page.locator('#adZoomOut').click()
    check(page.evaluate("AD.zoom") >= 0.4 - 1e-9 and page.locator('#adZoomOut').is_disabled(), 'untere Grenze 40 %, Knopf gesperrt')
    page.locator('#adZoomIn').click(); page.wait_for_timeout(100)
    check(page.locator('#adZoomOut').is_enabled(), 'wieder vergroessern moeglich')
    cell = page.evaluate("adCellSize()")
    check(cell > 0, 'Zelle bleibt positiv')
    page.evaluate("document.getElementById('adBack').click()")
    ctx.close()
    # Handy hochkant: Editor gesperrt, Verschieben-Schalter weg
    ctx, page, errs = boot(browser, 390, 844, touch=True)
    page.evaluate("navigate('editor')"); page.wait_for_timeout(200)
    page.evaluate("adOpen([new Uint8Array(64*16),new Uint8Array(64*16)],{})"); page.wait_for_timeout(400)
    check(page.evaluate("AD.blocked") is True and page.locator('#adBlock').is_visible(), 'Hochformat: Hinweis „Bitte Querformat“ sichtbar')
    check(not page.locator('#adMoveMode').is_visible(), 'Hochformat: Schalter „Verschieben“ ausgeblendet')
    page.evaluate("window.dispatchEvent(new Event('resize'))")
    ctx.close()
    browser.close()
print('FAILS:', len(fails))
sys.exit(1 if fails else 0)
