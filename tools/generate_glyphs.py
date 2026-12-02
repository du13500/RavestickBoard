#!/usr/bin/env python3
"""Ergaenzt die Schrift „Original“ (Normal und Fett) um zusammengesetzte Zeichen und schreibt sie in die
Weboberflaeche (RB_ASSET_DATA.normal/bold) und in die Firmware (RB_FONT_NORMAL/RB_FONT_BOLD, RB_ORIG_GLYPHS_PER_FACE).

Aufruf (Repo-Wurzel):  python tools/generate_glyphs.py  &&  python tools/sync_web.py

Die Zeichen entstehen aus den vorhandenen Buchstaben der Schrift (Cedille, Kroepfchen, Punkt, Dollar-Striche) und aus
dem Neuzeichnen des kleinen k in Normal. Das Skript ist wiederholbar: vorhandene Zeichen mit gleicher Nummer werden ersetzt.
Es werden keine Dateien aus dem Netz geladen.
"""
from __future__ import annotations
import base64, json, re, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
WEB = ROOT / 'web' / 'index.html'
REC = 35

def newest_firmware_dir(root):
    import re as _re
    if '--fw' in sys.argv:
        return root / 'firmware' / sys.argv[sys.argv.index('--fw') + 1]
    best = None
    for d in (root / 'firmware').glob('RavestickBoard_v*'):
        m = _re.fullmatch(r'RavestickBoard_v(\d+(?:_\d+)*)', d.name)
        if not m or not d.is_dir():
            continue
        key = tuple(int(x) for x in m.group(1).split('_'))
        if best is None or key > best[0]:
            best = (key, d)
    if best is None:
        raise SystemExit('Kein Firmware-Ordner gefunden.')
    return best[1]

def unpack(data: bytes):
    out = {}
    order = []
    for i in range(len(data) // REC):
        o = i * REC
        cp = data[o] | (data[o + 1] << 8)
        w = data[o + 2]
        rows = []
        for y in range(16):
            r = data[o + 3 + y * 2] | (data[o + 4 + y * 2] << 8)
            rows.append(''.join('#' if r & (1 << (w - 1 - x)) else '.' for x in range(w)))
        out[cp] = (w, rows)
        order.append(cp)
    return out, order

def pack(glyphs, order):
    b = bytearray()
    for cp in order:
        w, rows = glyphs[cp]
        assert len(rows) == 16 and all(len(r) == w for r in rows), (hex(cp), w)
        b += bytes([cp & 255, cp >> 8, w])
        for r in rows:
            v = 0
            for x, c in enumerate(r):
                if c == '#':
                    v |= 1 << (w - 1 - x)
            b += bytes([v & 255, v >> 8])
    return bytes(b)

def blank(w):
    return '.' * w

def put(rows, y, text, x=0):
    """Zeile y: Zeichen von text ab Spalte x einsetzen (nur '#' setzt)."""
    r = list(rows[y])
    for i, c in enumerate(text):
        if c == '#' and 0 <= x + i < len(r):
            r[x + i] = '#'
    rows[y] = ''.join(r)

def clear(rows, y0, y1):
    for y in range(y0, y1 + 1):
        rows[y] = blank(len(rows[y]))

def compress(rows, drop):
    """Zeile 'drop' (aus dem Buchstabenbereich 2..13) entfernen, den Rest nach unten schieben: Buchstabe belegt 3..13."""
    body = [rows[y] for y in range(2, 14) if y != drop]
    w = len(rows[0])
    return [blank(w), blank(w), blank(w)] + body + [blank(w), blank(w)]

def build(face, base):
    g = {}
    bold = face == 'bold'

    def copy(cp):
        w, rows = base[cp]
        return w, list(rows)

    def cedilla(rows, w):
        """Haken unter der Grundlinie (Zeilen 14 und 15) in der Mitte des Zeichens."""
        c = (w - 1) // 2
        if bold:
            put(rows, 14, '##', c)
            put(rows, 15, '###', c - 1)
        else:
            put(rows, 14, '#', c)
            put(rows, 15, '##', c - 1)
        return rows

    for src, dst in ((ord('C'), 0xC7), (ord('c'), 0xE7), (ord('S'), 0x15E), (ord('s'), 0x15F)):
        w, rows = copy(src)
        g[dst] = (w, cedilla(rows, w))
    # Ğ: Haken (Breve) ueber dem Buchstaben; der Buchstabe wird wie bei Ä um eine Zeile gestaucht
    w, rows = copy(ord('G'))
    rows = compress(rows, 7)
    x = (w - 5) // 2
    put(rows, 0, '#...#', x)
    put(rows, 1, '.###.', x)
    g[0x11E] = (w, rows)
    # ğ: Haken auf Hoehe der Umlautpunkte von ä (Zeilen 3 und 4), Buchstabe unveraendert
    w, rows = copy(ord('g'))
    put(rows, 3, '#...#', x)
    put(rows, 4, '.###.', x)
    g[0x11F] = (w, rows)
    # İ: Punkt ueber dem I (Zeile 1), I um eine Zeile gestaucht; ı: i ohne Punkt
    w, rows = copy(ord('I'))
    rows = compress(rows, 7)
    rows[1] = '#' * w
    g[0x130] = (w, rows)
    w, rows = copy(ord('i'))
    for y in range(0, 6):
        rows[y] = blank(w)
    g[0x131] = (w, rows)
    # Dollar: S mit je einem Strich ueber und unter dem Buchstaben
    w, rows = copy(ord('S'))
    c = w // 2
    put(rows, 1, '#', c)
    put(rows, 14, '#', c)
    if bold:
        put(rows, 0, '#', c)
        put(rows, 15, '#', c)
    g[ord('$')] = (w, rows)
    return g

def main():
    html = WEB.read_text(encoding='utf8')
    m = re.search(r'const RB_ASSET_DATA = (\{.*?\});\n', html, re.S)
    assets = json.loads(m.group(1))
    fw = newest_firmware_dir(ROOT) / 'RavestickBoard_Assets.h'
    for face in ('normal', 'bold'):
        glyphs, order = unpack(base64.b64decode(assets[face]))
        base = dict(glyphs)
        if face == 'normal':
            # kleines k: Ober- und Unterlaenge wie in Fett (Buchstabe endet auf der Grundlinie)
            rows = ['.......'] * 2 + ['#......'] * 4 + ['#.....#', '#....#.', '#...#..', '###....', '###....', '#...#..', '#....#.', '#.....#'] + ['.......'] * 2
            glyphs[ord('k')] = (7, rows)
        new = build(face, base)
        for cp, v in new.items():
            glyphs[cp] = v
            if cp not in order:
                order.append(cp)
        assets[face] = base64.b64encode(pack(glyphs, order)).decode()
        globals().setdefault('_n', {})[face] = (len(order), glyphs, order)
    n = _n['normal'][0]
    assert n == _n['bold'][0]
    js = json.dumps(assets, ensure_ascii=False, separators=(', ', ': '))
    html = html[:m.start(1)] + js + html[m.end(1):]
    html = re.sub(r'bs\.length!==\d+\*35', f'bs.length!=={n}*35', html)
    html = re.sub(r'for\(let i=0;i<\d+;i\+\+\)\{const off=i\*35', f'for(let i=0;i<{n};i++){{const off=i*35', html)
    WEB.write_text(html, encoding='utf8')
    # Firmware
    text = fw.read_text(encoding='utf8')
    for face, name in (('normal', 'RB_FONT_NORMAL'), ('bold', 'RB_FONT_BOLD')):
        _, glyphs, order = _n[face]
        data = pack(glyphs, order)
        lines = []
        for i in range(0, len(data), 24):
            lines.append('  ' + ', '.join(f'0x{b:02X}' for b in data[i:i + 24]) + ',')
        body = '\n'.join(lines)
        pat = re.compile(r'(static const uint8_t ' + name + r'\[\] PROGMEM = \{\n).*?(\n\};)', re.S)
        assert pat.search(text), name
        text = pat.sub(lambda mm: mm.group(1) + body + mm.group(2), text, count=1)
    text = re.sub(r'RB_ORIG_GLYPHS_PER_FACE = \d+;', f'RB_ORIG_GLYPHS_PER_FACE = {n};', text)
    text = re.sub(r'Schrift: \d+ nachgebaute Zeichen \(Normal/Fett, je \d+\)', f'Schrift: {2 * n} nachgebaute Zeichen (Normal/Fett, je {n})', text)
    fw.write_text(text, encoding='utf8')
    print(f'{n} Zeichen je Schrift; Firmware: {fw.parent.name}')

if __name__ == '__main__':
    main()
