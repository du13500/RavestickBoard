## Technischer Nachtrag v0.8.4: Handy, Zeichensatz, Textwerkzeug, Host-/Origin-Prüfung (02.12.2026)

- **Firmware:** gegenüber 0.8.3 geändert: `FW_VERSION` („0.8.4-dev“), `RavestickBoard_Assets.h` (91 Zeichen je Original-Schrift, erzeugt mit `tools/generate_glyphs.py`), `FONT[]` und `displayCp()` im Sketch, Host-/Origin-Prüfung, neu erzeugtes `RavestickBoard_WebUI.h` (HTML 524.029 Byte, gepackt 149.355 Byte). `tests/test_build_0804.py` vergleicht die übrigen Firmwaredateien mit `RavestickBoard_v0_8_3` (SKIP, wenn der Ordner fehlt).
- **Zeichen:** Original-Schriften 35 Byte je Zeichen (Codepunkt u16, Breite, 16 Zeilen u16, Bit `Breite−1−x`). Engschrift/Mini 5 × 7 in `FONT[]`. Mini zeigt nur Großbuchstaben (`displayCp`: ç→Ç, ş→Ş, ğ→Ğ, ı→I). Apostroph-Varianten werden vor der Darstellung auf `'` abgebildet (Web `RB_APOSTROPHES`).
- **Host/Origin:** `rbHostIsIp(host)` (vier Zifferngruppen, optional `:Port`, leerer Host erlaubt), `rbOriginOk(host, origin)` (Origin leer oder genau `http://` + Host); Origin-Kopf wird über `collectHeaders` gesammelt; 403 über `respond`; Zähler `httpOriginRejected` in der Diagnose.
- **Textwerkzeug:** `adTextRender(text, fontIdx, color)` ruft `rbTokensOf` und `rbDrawTokens` mit einem Sammler (`sink`, ohne Beschnitt an der Tafelbreite) auf und schneidet auf die Pixelgrenzen zu. Zustand `AD.txt = {text, font}` neben `AD.flt` (Pixelblock) und `AD.sel`; `adCommitFloat` beendet den Textmodus; Verwerfen über `adRollback`. Das Symbolfenster bekommt die Klasse `over-editor` (z-index 500 über dem Editor).
- **Symbolfenster:** `rbSymLayout()` entscheidet je Render zwischen automatisch (Klasse `tall` bei „Alle Symbole“/Suche) und gemerkter Höhe (`sized`, CSS-Variable `--sym-h`, Schlüssel `rb-symbol-height`).

## Technischer Nachtrag v0.8.3: 1:1, Bahn, Verlauf, Formen, Mischfarben (27.11.2026)

- **Firmware:** gegenüber 0.8.2 nur `FW_VERSION` („0.8.3-dev“) und das neu erzeugte `RavestickBoard_WebUI.h` (HTML 510.744 Byte, gepackt 145.780 Byte). `tests/test_build_0803.py` vergleicht weiter mit `RavestickBoard_v0_7_2` (SKIP, wenn der Ordner fehlt).
- **Bahn:** `animPan.bend`/`bendOn`; Mittelpunkt `animPanCenter(t)` = Mischung der Mittelpunkte von Start und Ende + `bend·4t(1−t)`, Breite `s.w·(e.w/s.w)^t`; `animPanFrame(k)` benutzt beides. Der Griff sitzt bei t = 0,5, `animPanBendTo` rechnet die Zeigerposition auf `bend` zurück. Kachelmodus: kein Biegen.
- **1:1:** `animOneG()` liefert den zwischengespeicherten Vergrößerungsfaktor (`animImp.oneG`), `animOneApply()` setzt Rahmen beziehungsweise Zuschnitt; Breite = 64 · Faktor, Höhe = Breite / 4.
- **Verlauf der Import-Maske:** `AH` hält JSON-Abzüge der Bedienelemente (`ANIM_HIST_IDS`), des Zuschnitts, des Pixelfaktors und des Schwenkzustands; `animHistSoon` bucht entprellt nach change/click/pointerup/wheel, `animHistBase` legt den Grundzustand in `animRender` an, `animHistGo(±1)` stellt wieder her, `animHistClear` in `animReset`.
- **Editor-Formen:** `adShapePx(kind,x0,y0,x1,y1,fill)` rastert Linie (Bresenham), Rechteck (Rand oder gefüllt) und Ellipse (normierter Zellmitten-Test mit Nachbarprüfung); `adShapeRedraw` zeichnet die Vorschau, das Loslassen ist ein Undo-Schritt (`adBegin`). `adNew()` legt ein leeres Bild an, `#adAdd` dupliziert.
- **Mischfarben:** `RB_MIX` (Farbcodes R=4, G=2, B=1, Y=6, C=3, W=7), `rbSendMix` erzeugt zwei oder drei Vollfarben-Bilder zu 1 ms und überträgt sie über `/api/anim/put` (`temp:'1'`) und `/api/anim/send {temp:'1'}` wie „Nur senden“; die Flimmergrenze liegt bei etwa 62 Hz (1 ms Standard).

## Technischer Nachtrag v0.8.2: Pixelgrafik, Lebenszyklus des Entwurfs, Audit-Korrekturen (27.11.2026)

- **Firmware:** gegenüber 0.7.2 nur `FW_VERSION` („0.8.2-dev“), fünf bereinigte Kommentar-/Diagnosetexte und das neu erzeugte `RavestickBoard_WebUI.h` (HTML 497.446 Byte, gepackt 141.496 Byte). `tests/test_build_0802.py` vergleicht mit `RavestickBoard_v0_7_2` (SKIP, wenn der Ordner fehlt).
- **Pixelgrafik:** `RbAnim.majority(rgba,sw,sh,r)` zählt je Tafelpixel die acht Farben (Kanal ≥ 128, Alpha < 128 = schwarz) im Quellbereich (`r` = Rechteck des Quellbildes im 64 × 16-Feld wie `fitRect`) und nimmt die häufigste; `RbAnim.pixelScale` = größter gemeinsamer Teiler der Farbwechsel-Positionen in Zeilen und Spalten (1 bei Rauschen, über 32 verworfen). `animKindApply(kind,jump)` setzt Farbumsetzung und – bei Pixelgrafik mit `jump` – den 1:1-Rahmen (`animPanDefaults(64·Faktor)` beziehungsweise Ausschnitt `w = 64·Faktor/Breite`). `animCountColors` zählt exakt in Bändern und bricht über 16 ab. Schwenk-Fenster (`animPanWindow`) sind in Pixelgrafik bis 512 Pixel breit, sonst 64 × 16; `animRenderOne` nimmt dort den ganzen Rahmen als Fläche. `animSrcPixels` merkt sich die Pixeldaten je Quell-Canvas (`WeakMap`).
- **Lebenszyklus:** `animHasUnsaved`, `animSavingNow`, `animLeaveOk`, `animBeginSource(same)`, `animFlush`, `animPanStop`, `animSaveLock` (Sperre per `inert`); `animSaveImport` merkt sich die Generation (`animLoadSeq`) und die Phase (`upload`/`saved`/`send`) für getrennte Meldungen. `animInt` normalisiert Eingaben, `plan` rundet; `animPanLimitEnd` begrenzt den Versatzpfad. Editor: `AD.hold.trimmed`, Tastaturwache bei `AD.blocked`, `adClose` räumt auf. GIF: `lzwDecode` wirft bei unvollständigen oder ungültigen Daten.

## Technischer Nachtrag v0.8.1: Schwenk mit zwei Rahmen, Editor-Layouts, Rückfrage (26.11.2026)

- **Firmware:** gegenüber 0.7.2 unverändert bis auf `FW_VERSION` („0.8.1-dev“); `RavestickBoard_WebUI.h` ist aus `web/index.html` neu erzeugt (`python tools/sync_web.py`; HTML 486.134 Byte, gepackt 138.023 Byte). `tests/test_build_0801.py` hält fest, dass die Firmware gegenüber 0.7.2 nur in Version und Web-Header abweicht. Der Ordner heißt `RavestickBoard_v0_8_1`.
- **Schwenk-Zustand:** `animPan={img,iw,ih,ow,oh,n,wrap,lock,tile,act,s:{x,y,w},e:{x,y,w}}` in Quellbild-Pixeln, Höhe immer `w/4`. `animPanFrame(k)`: Breite `s.w·(e.w/s.w)^t` (bei gleichen Breiten konstant), Mitte linear, bei Umlauf modulo Bildgröße; `animPanWindow(k)` schneidet das Fenster am Bildrand zu (außen schwarz), bei Umlauf mit gekachelten Kopien. Ausgabe sind 64 × 16-Quellbilder (`animImp.sources`), Anpassung „Original“, danach die normale Pipeline. Zeigerbedienung auf `#animPanView` mit gefrorener Ansicht während des Ziehens (`animPan.geo`), damit sich der Maßstab nicht unter dem Finger ändert. `animPanTileFix` rechnet Kachelmodus (gleich breit, Schritt = Breite/Höhe, ganze Kacheln). Größe des Bildes: `ANIM_IMG_MAX=4096`, Verkleinerung mit Hinweis.
- **Ungespeichertes:** `animImp.dirty`, `animLeaveOk()`, `rbAnimLeave` (in `navigate()`), `beforeunload`; `animLoadSeq` verwirft spät fertig werdendes Laden; `animFreeImages()` setzt Canvas-Größen auf 0.
- **Editor:** `adBegin`/`adRollback` (Redo und „geändert“ nur bei echter Änderung), `adClipRect` (Auswahl immer auf der Fläche), `AD.move` (Pfeile wählen oder schieben), `adApplyLayout` mit `AD.large`/`AD.compact` (`AD_LARGE_W=820`, `AD_LARGE_H=560`, `AD_COMPACT_W=760`), `adCompactMove` hängt Ansicht und Zoom unter „Mehr“; Sperrentscheidung nach gemessener Fläche.

## Technischer Nachtrag v0.8.0: Schwenk, Frame-Editor, Kleinpaket (26.11.2026)

- **Firmware:** gegenüber 0.7.2 unverändert bis auf `FW_VERSION` ("0.8.0-dev"); `RavestickBoard_WebUI.h` ist aus `web/index.html` neu erzeugt (`python tools/sync_web.py`; HTML 469.685 Byte, gepackt 132.647 Byte, vorher 121.757 Byte). Ein Test (`tests/test_build_0800.py`) hält fest, dass sich die übrigen Dateien gegenüber `RavestickBoard_v0_7_2` nicht unterscheiden. Das Format der Animationen (Kopf 27 Byte, 384 Byte je Bild, Chunks von 1200 Byte mit CRC-32, Routen `/api/anim/put`, `/api/anim/send`) ist unverändert; Schwenk und Editor erzeugen nur Bilder (je 1024 Bytes, Wert 0 bis 7 = R·4 + G·2 + B) für den vorhandenen Weg `RbAnim.buildPayload`.
- **Schwenk:** `animPan` hält n, Start, Ende, Versatz und Rand. `animPanWindow(k)` schneidet das Fenster an Position `animPanPos(k)` = Start + k · Versatz aus dem Quellbild (Stoppen: begrenzt auf 0 bis Bildgröße − 64 bzw. − 16; Umlauf: modulo Bildgröße, das Bild wird dafür gekachelt gezeichnet) und zeichnet es auf eine 64 × 16-Fläche. Diese Flächen sind die Quellen (`animSetSources`) der normalen Pipeline (`animRenderOne` mit `RbAnim.quantize`). Maßstab „Original“ rechnet 1 Bildpixel = 1 Tafelpixel, die übrigen Stufen skalieren das Bild vorab mit dem Browser. Sinnvolle Grenzen: 2 bis 79 Frames; die Größen Frames, Ende, Versatz sind über `animPanEdit` gekoppelt (zuletzt geänderte Größe gewinnt, die dritte wird gerechnet).
- **Editor:** `#animDraw` ist eine feste Ebene über der Seite (`ad-lock` am `html` sperrt das Scrollen). Zeichenfeld: ein `canvas`, die Zellgröße ist `AD.base · AD.zoom` (`AD.base` aus `adMetrics`, `AD_MINCELL` = 6, `AD_MAXCELL` = 60). Eingabe über Pointer-Events (`touch-action:none`); bis zu zwei aktive Zeiger, der zweite startet die Zoom-Geste (`mode:'pinch'`, Verankerung am Mittelpunkt), nach einem Stift-Kontakt (`pointerType === 'pen'`) werden Finger-Berührungen 1,5 Sekunden lang ignoriert (Handballen). Bilder sind `Uint8Array(1024)` mit Copy-on-write: `adBegin()` legt einen Schnappschuss (Liste der Verweise plus aktuelles Bild) auf den Rückgängig-Stapel und ersetzt dann das aktuelle Bild durch eine Kopie; **Änderungen am Bild dürfen erst nach `adBegin()` über die danach gelesene Referenz laufen** (ein Fehler im Füllwerkzeug, der beim Testen auffiel, schrieb vorher in die alte Kopie). Auswahl: `adLift()` löst den Ausschnitt in `AD.flt` (schwebend, Wert 0 ist durchsichtig) und `adCommitFloat()` legt ihn beim Loslassen wieder ab; der Schritt ist ein einziger Rückgängig-Schritt. Layout: `adApplyLayout()` schätzt aus `visualViewport` die Zellgröße (`min((Breite − 20) / 64, (Höhe − 116) / 16)`) und sperrt bei weniger als 6 sowie bei Hochformat mit Breite unter `AD_PHONE_W` (600); der Hinweistext unterscheidet Hochformat und zu kleines Fenster. Ein iPad hochkant (820 × 1180) bleibt offen.
- **Übergabe:** `onDone(frames)` ersetzt in der Import-Maske die Quelle (`animImp.stored` = die gezeichneten Bilder) beziehungsweise im Bearbeiten-Modus die Bilder der gespeicherten Animation; Speichern geht über denselben Weg wie bisher (Name, Zeit, `RbAnim.buildPayload`, Hochladen mit Prüfsumme). Nichts wird in der Firmware zwischengespeichert; „Zurück“ verwirft nach Rückfrage.
- **Tempo-Hinweis:** `pixel-range.rb-fixed` setzt die Schriftgröße der Zahl auf 0 und zeigt per `::after` „fest 80“ (die Zeilenhöhe bleibt, damit nichts springt); gesetzt wird die Klasse aus dem Status (`programPlaying`).
- **Laptop-Breite:** Ab 1000 Pixeln Fensterbreite hat die Seite immer einen Scrollbalken-Platz (`html{overflow-y:scroll;scrollbar-gutter:stable}`). Ursache der Unterschiede war, dass kurze Ansichten ohne Balken sieben Pixel breiter waren als lange mit Balken. Der Test misst mit klassischem Balken (Chromium ohne `--hide-scrollbars`).
- **Backup-Knöpfe:** Die gelbe Knopffarbe von 0.7.2 ist entfernt; `rb-working` zeigt nur noch den Laufbalken (`::after`, `rbWorkBar`).

## Technischer Nachtrag v0.7.2: Oberfläche und Mischfarben (26.11.2026)

- **Firmware:** gegenüber 0.7.1 unverändert bis auf `FW_VERSION` ("0.7.2-dev"); `RavestickBoard_WebUI.h` ist aus `web/index.html` neu erzeugt (`python tools/sync_web.py`). Ein Test (`tests/test_build_0702.py`) hält fest, dass sich die übrigen Dateien nicht unterscheiden.
- **Ambiente-Überschrift:** `#view-ambience h2` hat denselben Außenabstand wie Bibliothek und Programme (`margin:0 0 8px`), `#view-ambience .inner-panel` denselben Innenabstand oben, links und rechts (9/10/10 Pixel, mit `!important`, weil die Regeln für breite Fenster 17 Pixel setzen). Am Laptop richtet sich die Seite nach Programme und Animationen (die Bibliothek sitzt wegen der Vorschau-Spalte weiter links).
- **Arbeitsanzeige am Backup:** Die Klasse `rb-working` (setzt die vorhandene Export-Hülle und `rbImportProgress`) färbt Export- und Import-Knopf in `--rb-accent` und zeichnet mit `::after` einen Laufbalken (`@keyframes rbWorkBar`, 1,2 s); bei `prefers-reduced-motion` steht statt der Bewegung eine feste Leiste. Das pulsierende Symbol aus 0.7.0 bleibt entfernt.
- **Programm-Maske:** Der Absatz „Blocktexte sind bei Tempo 60–90 kalibriert …“ ist entfernt. Die Zeitabschätzung der Programmgruppen (`v042AfterJob`) ist unverändert: Blocktexte `Seiten · 795 ms · (100 − Tempo) / 10`, Texte und Laufbänder aus Breite und Tempofaktor mit 35 Prozent Aufschlag. Zahl aus dem Test von 0.7.1: 40 Seiten bei Tempo 80 = 63.600 ms; die Tafel zeigte danach noch zwei Seiten, bis der nächste Eintrag ankam. Nachgemessen wird mit einer Stoppuhr über einen vollen Durchlauf, erst dann wird die Formel geändert.
- **Mischfarben:** `docs/farbmischung/` hat sieben Dateien; ab 8 ms je Bild flimmert die Mischung leicht (62,5 Hz bei zwei Bildern).

## Technischer Nachtrag v0.7.1: Programmtempo, Oberfläche (23.11.2026)

- **Programmtempo:** `RB42_PROGRAM_SPEED` (80) in `RavestickBoard_v042.h`; `v042RunCollection()` und `v042RunShortcut()` setzen `pendingSpeed` und `rb42ProgramSpeed` beim Programmstart. Der Status meldet `speed=pendingSpeed`, die Oberfläche gleicht den Regler daran an (`syncGlobalControls`). Während eines Programms bleibt der Regler gesperrt; die Blocktext-Dauer ist nur bei 60 bis 90 gemessen, bei fester 80 ist sie damit gedeckt.
- **Senden im Programm (Klarstellung):** `rbProgStopReply` antwortet mit 409 nur, solange der Zustand `queued` oder `sending` ist (ein Programmschritt wird gerade übertragen). Wartet das Programm in der Anzeigedauer, geht der gesendete Inhalt sofort hinaus und beendet das Programm ohne Meldung; der Zähler „Programm durch Senden beendet“ zählt nur den ersten Fall.
- **Oberfläche:** `#scrollColors2` mit acht Spalten wie `#scrollColors` (Palettenknopf als achter Platz in Zeile 1); `animPlaySync()` sperrt Play bei `controllerBusy`; `body.rb-prog-edit` blendet das Bedienfeld in der Programm-Maske aus; das Kurzwahl-Fenster hat Escape, Tabulator-Falle und Fokusrückgabe.
- **Mischfarben:** `docs/farbmischung/` (Text-Raster, 64 × 16, Bilder durch `---`).

## Technischer Nachtrag v0.7.0: WLAN-Puffer, Senden während Programm, Upload-Schutz, Kurzbefehle (21.11.2026)

- **WLAN-Puffer:** `wifiBuffersInit()` vor `WiFi.softAP()`: bei Einstellung „begrenzt“ `Network.begin()` und `esp_wifi_init()` mit `WIFI_INIT_CONFIG_DEFAULT()` plus `static_rx_buf_num` 4, `dynamic_rx_buf_num` 8, `dynamic_tx_buf_num` 32, `tx_buf_type` 1, `cache_tx_buf_num` 4 (wie Arduino bis auf die 8). Arduinos `wifiLowLevelInit()` ruft danach `esp_wifi_init()` erneut auf und bekommt `ESP_OK`, weil das WLAN schon initialisiert ist (arduino-esp32 3.3.12 / IDF 5.5 im Quelltext geprüft). Bei „Arduino-Standard“ tut die Firmware nichts. Fehler → `wifiBufInitErr`, Arduino-Standard bleibt aktiv.
- **Einstellungen:** NVS `rbwifi`: `buf` (1 begrenzt, 0 Standard; Voreinstellung 1), `sec` (0 WPA2, 1 WPA2/WPA3). `GET /api/wifi` liefert `custom`, `standard` (nur das öffentliche Standardpasswort aus dem Sketch), `buf`, `bufActive`, `rxDynamic`, `sec`, `secActive`. `POST /api/wifi/settings` mit `buf`, `sec`, optional `restart=1` (Neustart in `wifiPoll()`, sobald kein Auftrag läuft, nach Abmelden aller Stationen). `sec` wirkt über `wifiApRestart`; `wifiApStart()` versucht `WIFI_AUTH_WPA2_WPA3_PSK` und fällt bei Fehlschlag auf `WIFI_AUTH_WPA2_PSK` zurück. BOOT-Taste: Passwort und `sec` zurück.
- **Senden während Programm:** `rbProgStopReply(uri)` vor `rbTxReply` und in `reserveJob`: läuft ein Programm und die Route ist eine Inhaltsroute (`rbContentPath`), wird `rbProgStopReq` gesetzt und 409 `{ok:false,busy:true,retry:true}` gesendet; `rbProgStopApply()` in `loop()` (vor `v042Tick` und nach `v042AfterJob`) verwirft den nächsten Programmschritt, setzt `autoProgram=false` und ruft `v042StopProgram()`. `/api/collections/stop` antwortet sofort mit 200. Status: `program` (im Busy-Status), `programPlaying`. Oberfläche: `RB_CONTENT_PATHS`, `rbProgSet`, `api()` wiederholt bei `retry` nach `rbWaitTxEnd` (höchstens dreimal).
- **Animations-Upload:** Feld `up` (bis 8 Hexziffern, je Upload zufällig in der Oberfläche) bei jedem Stück und bei `abort`; `rb61Up.owner`, `rb61Up.lastMs`. Fremde Kennung während eines aktiven Uploads → 409 bzw. `abort` ohne Wirkung. `rb61UpPoll()` in `loop()` verwirft nach `RB61_UP_STALE_MS` (60 s) ohne Stück und löscht `up.tmp`. Uploads ohne Kennung (ältere Oberfläche) zählen als Kennung 0.
- **Umbenennen:** `onAnimRename` kopiert die Datei mit neuem Kopf nach `/rb-anim/ren.tmp`, prüft die Größe und ersetzt das Original mit `rb61MoveOver()` (rename, sonst über `.bak` wie beim Ersetzen). `ren.tmp` wird beim Start entfernt.
- **Backup:** `scope: {library, programs, animations, shortcuts}`; `v42BackupNeeds()` ergänzt die Bibliothekseinträge der gewählten Programme und die Ziele der Kurzwahlen. Leere `shortcuts` bei abgewählten Kurzwahlen. Import: Animationen mit `rev` `00000000` werden nach Name, Bildzahl und Zeit vorgemerkt und bei Bedarf über die Nutzlast verglichen.
- **Kurzbefehle:** `/api/text` ohne `color`/`mode`/`layout` nimmt 7 (weiß), `scroll`, 3 („Original - Normal“). Feste Routen in `docs/KURZBEFEHLE.md`, geprüft von `tests/host_routes_0700.py`.
- **Design-Tokens:** `:root` am Anfang des Stylesheets: `--rb-bg`, `--rb-ink`, `--rb-panel`, `--rb-panel-line`, `--rb-panel-pad`, `--rb-btn`, `--rb-accent`, `--rb-accent-ink`, `--rb-send`, `--rb-send-ink`, `--rb-danger`, `--rb-field`, `--rb-field-line`, `--rb-label`, `--rb-hint`, `--rb-small`, `--rb-fs-page`, `--rb-fs-section`, `--rb-fs-label`, `--rb-fs-hint`, `--rb-fs-small`. `--rb-on` verweist auf `--rb-send`.

## Technischer Nachtrag v0.6.1.11: Speicher, Korrekturen, Backup, WLAN-Passwort (17.11.2026)

- **Seitenband (`rb42Band`):** Zeiger statt festem Feld. `rb42BandReserve()` legt bei Bedarf `RB42_BAND_LIMIT` (79) Seiten an (`sizeof(PageRecord)` × 79, rund 8 KB) – in `v042SendBlock`, `v042RunShortcut` (Blocktext), `v042SendDraftBand` und am Anfang von `rb42QueueStep` (auch das Laufband nutzt Platz 0 als Kachel). `loop()` gibt es frei, wenn kein Auftrag ansteht, kein Programm spielt und der Zustand weder `queued` noch `sending` ist. Fehlschlag: 503 „Zu wenig Arbeitsspeicher für den Blocktext …“, Zähler in der Diagnose. `RB_BAND_DYNAMIC 0` = fester Puffer wie bisher.
- **Antworten:** `v042GetBlock`, `v042GetCollection`, `v042GetShortcuts` nutzen `JsonChunkWriter` (Stücke bis 1 KB). Heap-Schutz `httpRouteGuarded`: frei ≥ 22.000 Byte **und** größter Block ≥ 8.000 Byte, sonst 503 mit `Retry-After: 1`.
- **Bibliotheks-Journal beim Start:** die zwei Lesepuffer `LibraryMeta a,b` (je rund 810 Byte) liegen nur während `libraryBegin` auf dem Heap (`std::unique_ptr`, `std::nothrow`).
- **Programmstopp:** `v042StopProgram()` (Vorwärtsdeklaration vor `RavestickBoard_Library.h`, Definition in `v042.h` hinter den `rb43`-Zuständen) setzt `rb42ProgramPlaying`, `rb43CurrentGroup`, `rb43Playback` und `rb42NextMs` zurück; aufgerufen aus `onLibrarySend` (Text) und `onProgramShow`.
- **Markierung „auf der Tafel“:** `rbOnClearIf` steht jetzt hinter dem erfolgreichen Schreib- oder Löschschritt (Bibliothek speichern/löschen, Blocktext speichern, Programm speichern/löschen, Animation ersetzen/löschen).
- **Bluetooth:** die Adresse wird hinter dem Vor-Scan gebildet; `signApply` setzt `bleSignAddrType` auf 0; ein Fehlschlag von `rbBleSubscribe` beendet den Auftrag vor den Daten (Markierung bleibt). Abbruchtext je Auftragsart, der Teil „nicht bestätigt“ bleibt (die automatische Wiederholung erkennt ihn daran).
- **WLAN-Passwort:** NVS-Namensraum `rbwifi`, Schlüssel `pw`. `wifiPasswordLoad()` vor `WiFi.softAP`; `GET /api/wifi` (`custom`), `POST /api/wifi/password` (`pw` oder `reset=1`), AP-Neustart in `wifiPoll()` 1,5 s nach der Antwort über `softAPdisconnect(false)` und `softAP(…)`. BOOT-Taste: `RB_WIFI_RESET_PIN` 9 mit `INPUT_PULLUP`, 5 s LOW im Betrieb → `wifiPasswordStore(nullptr)` (`Preferences::clear`) und AP-Neustart.
- **Backup Format 3:** `animations: [{id, name, frames, ms, crc, data}]` mit `data` = Base64url der Nutzlast (wie `/api/anim/get`), `crc` = CRC-32 als acht Hexziffern; dazu `animSkipped` (beschädigte, nicht gesicherte). Import über `animUploadPayload` (Stücke zu 1200 Byte über `/api/anim/put`, wie beim Speichern), Wiedererkennung an `[name, rev, frames, ms]`.
- **Freigabe:** `RB_RELEASE` (0) → `RB_TEST_HANG` und `RB_DEV_SAMPLER` folgen ihm. Im Timer `httpSampleTimer` steht der Wächter vor `#if RB_DEV_SAMPLER`.
- **NimBLE-Version:** `rbBleLibVersion()` in `RavestickBoard_Ble.h` liest `NIMBLE_CPP_VERSION_STR` oder die Einzelmakros aus `NimBLECppVersion.h` (ab 2.4), falls vorhanden; die Makronamen sind nicht gegen den Quelltext der Bibliothek geprüft.
- **Oberfläche:** `rbCoalesce(key, fn, join)` fasst `refreshLibrary`, `v42RefreshPrograms`, `v42RefreshShortcuts` und `animLoad` zusammen; `rbLoadLists` wartet 200 ms zwischen den Listen. Play-Taste `#animPlay`, `animPlay()`; `animSelect()` zeigt nur das Vorschaubild.

## Technischer Nachtrag v0.6.1.10: Bluetooth-Unterbau NimBLE (15.11.2026)

**Stand:** im Quellcode vorhanden; am Rechner geprüft mit `tests/host_scan_06110.py` und `tests/host_sign_06110.py` (echter Sketch-Code und echte Hilfsdatei gegen eine Attrappe der NimBLE-2.x-Klassen in `tests/host/nimble/`) und `tests/test_build_06110.py`. Der **Arduino-Compile gegen die echte Bibliothek gelang** (15.11.2026, Felix); der **Hardwaretest steht aus.**

- **Bibliothek:** NimBLE-Arduino (h2zero, Apache-2.0), Bibliotheksverwalter. Standard ist Version 2.x; `#define RB_NIMBLE_V1 1` vor dem Include schaltet die Hilfsdatei auf 1.4.x. Die Bluedroid-Includes (`BLEDevice.h` usw.) und alle `BLE…`-Typen sind aus dem Sketch entfernt (Build-Test).
- **Hilfsdatei `RavestickBoard_Ble.h`:** `RbScanCallbacksBase`/`RbAdvArg` (Rückruf-Basisklasse und Parametertyp je Version), `rbBleScanConfig` (Rückrufe, aktiv/passiv, Intervall 100, Fenster 99, `setMaxResults(0)`: nur Rückrufe, keine Ergebnisliste), `rbBleScanBegin` (nicht blockierend; 2.x in ms, 1.4.x in Sekunden), `rbBleScanWait` (wartet höchstens Dauer + 1,5 s oder bis der Treffer-Merker gesetzt ist, stoppt dann selbst), `rbBleAddress` (Adresse + Adressart), `rbBleConnect` (Timeout `RB_BLE_CONNECT_MS` 7000 ms), `rbBleWaitMtu` (bis zu 1,5 s auf MTU ≥ `DATA_CHUNK + 32` warten), `rbBleSubscribe` (ersetzt `registerForNotify`).
- **Adressart:** NimBLE verbindet nur mit der richtigen Adressart (0 = public, 1 = random). Sie kommt aus `dev->getAddressType()` im Vor-Scan bzw. in der Tafelsuche (`bleSignAddrType`). Ohne Treffer gilt public. *Risiko:* Wird die Tafel nie gehört (Ergebnis „ohne Aussage“) und nutzt sie random, scheitert das Verbinden.
- **Verbindungs-Timeout:** 7 s statt 10 s, weil NimBLE ab 2.5 einen fehlgeschlagenen Verbindungsaufbau selbst bis zu zweimal wiederholt (3 × 7 s = 21 s < `RB_HANG_RESTART_MS` 25 s). Ältere 2.x-Stände wiederholen nicht.
- **MTU:** `NimBLEDevice::setMTU(247)` vor dem Verbinden; die Aushandlung läuft asynchron, daher wird in `rbBleWaitMtu` gewartet, bevor die einmalige Neuverbindung bei ungültiger MTU geprüft wird. Die Zeile `MTU=… Text-Payload=… Pakete=…` bleibt.
- **Scan-Rückruf:** setzt nur Merker (`scanSignSeen`, `scanAnyAdv`, `scanRssiRaw`, `bleSignAddrType`); `stop()` wird nie aus dem Rückruf aufgerufen (in älteren 2.x-Ständen riskant).
- **Unverändert:** Bestätigung je Paket (Benachrichtigung, Zeitgrenze), Abbruch-Logik und `rbTxDataStarted`, Hang-Wächter, Absturzspur, RAM-Phasen, alle Auftragsarten, Web-Oberfläche und alle HTTP-Routen.

## Technischer Nachtrag v0.6.1.9: schlanke Animationsliste, Vorschau-Route, Abbruch-Merker, Stationsendungen (14.11.2026)

**Stand:** im Quellcode vorhanden und am Rechner geprüft (Hosttest `tests/host_animfs_0619.py` mit dem echten Code aus `RavestickBoard_Anim.h`, Chromium, Render-Parität). Arduino-Compile und Hardware offen.

- **`GET /api/anim/list`:** pro Animation `id`, `name`, `frames`, `ms`, `bytes`, `rev` und der Beschädigt-Merker, **ohne** `thumb`. `rev` ist `%02x%02x%02x%02x` der vier CRC-Bytes aus dem Dateikopf `Rb61AnimHeader` (448 Byte, CRC-32 in `crc[4]`, Vorschaubild `thumb[384]`), also `%08x` der CRC-32. Die Liste liest weiter nur die Köpfe, nicht die Frames.
- **`GET /api/anim/thumb?ids=3,5,7`:** Antwort `{"ok":true,"heap":<frei>,"items":[{"id":3,"thumb":"<Base64-URL, 384 Byte>"},…]}`, gebaut in **einem** String mit vorab reservierter Länge. `RB61_THUMB_MAX` = 3 Bilder je Antwort (weitere IDs werden ignoriert); unbekannte oder beschädigte IDs fehlen in `items`; ohne gültige ID **400**. **503** mit `Retry-After: 1` und `httpHeapDeferred++`, wenn der freie Heap unter `RB61_GET_MIN_HEAP` (24.000 Byte) oder der größte Block unter `RB61_GET_MIN_BLOCK` (10.000 Byte) liegt – dieselbe Schwelle wie bei `/api/anim/get`.
- **Web (Vorschaubilder):** `ANIM_THUMB_BATCH` = 3, bei 503 bis zu `ANIM_THUMB_TRIES` = 80 Versuche im Abstand `ANIM_THUMB_WAIT_MS` = 450 ms; Zwischenspeicher `localStorage['rb619-athumb']` mit `{id: [Stempel, Base64]}`, Stempel `rev:frames:ms:bytes` (`animStamp`); nicht mehr vorhandene Animationen fallen beim Speichern heraus. Die Kacheln zeigen bis zum Eintreffen einen Platzhalter.
- **Abgebrochene Übertragung:** `rbTxDataStarted` (Firmware) wird gesetzt, wenn die Datenpakete eines Auftrags beginnen, und am Auftragsende zurückgesetzt. Ist der Auftrag nicht erfolgreich und `rbTxDataStarted` war gesetzt, löscht die Firmware `rbOnClear()` und das vorgemerkte Ziel (`rbPendKind`, `rbPendId`); davor (Verbindung gescheitert, nichts übertragen) bleibt die Markierung.
- **Diagnose Stationen:** `rbStationEnds()` liest über `esp_wifi_ap_get_sta_list` die letzten drei MAC-Bytes und das Signal jeder verbundenen Station (`xx:xx:xx (-dBm)`, Trennzeichen „, “; „-“ ohne Station, „?“ bei Fehler) und trägt sie in `WLAN Clients: N [..]` und in das Ereignis „Verbundene Clients“ ein. Nie die ganze Adresse.
- **Stilzeichen:** U+009E (früher Umkehren) ist seit 0.6.1.9 eine **reservierte, ignorierte** Marke: Web und Firmware lassen sie beim Zeichnen und Zählen aus (alte Texte bleiben lesbar); `rbTextReversed`/`rbReverseBuffer` entfallen. U+009D bleibt.
- **Symboltabelle:** Nr. 59 = Heißluftballon (`{0x1F388, 59}`), der alte Fächer-Codepunkt `{0x1FAAD, 59}` bleibt als Alias (ältere Texte zeigen den Ballon). Die Zahl der Sprites bleibt 85; `SYMBOL_TABLE` enthält 78 Einträge (7 Platzhalter ohne Menüeintrag), der Reiter „Alle Symbole“ zeigt alle 78. Die Firmware-Tabelle `RB_SYMBOL_CP` wird weiter von Hand gepflegt (der Generator schreibt nur die Sprites).
- **Web (Animationen):** Raster = `#animGrid` als Standardmaske (eigene Scrollfläche), Kachelauswahl lädt nichts; Stift und Senden oben; die Liste ist die Untermaske mit Zurück-Pfeil. Beim Laden einer Animation (`animBusy`) sind alle Schaltflächen gesperrt. Das „Auf der Tafel“-Symbol malt `rb43PaintIcons` über `data-rb-icon='plane'`; `rb43Lucide` wird beim Start nicht aufgerufen (`RB43_LUCIDE` steht dort noch in der Totzone).

## Technischer Nachtrag v0.6.1.8: Symbole, Färben, Umkehren, „auf der Tafel“ (14.11.2026)

**Stand:** im Quellcode vorhanden und am Rechner geprüft (Render-Parität Web ↔ Firmware, Hosttests mit dem echten Sketch-Code, Chromium). Arduino-Compile und Hardware offen.

- **Symboldaten:** 85 Sprites × 128 Byte (zwei Pixel je Byte); `RB_SYMBOL_COUNT = 85`, in Web `sprites.length === 85*128`. Quelle `assets/symbole_0618.txt`, Erzeugung `tools/generate_assets.py`. Weniger als 16 Zeilen: senkrecht mittig, Rest nach unten. Waagerecht zählt die belegte Breite (`bounds`, `symbolBounds()`).
- **Färbekanäle:** Palettenindex, der ersetzt wird (Augen: 1; Herz 3, Auto 69, Zapfsäule 68, Pfeile 42–45, Strohhalm 61: alle Pixel). Zeichnen in Web (`symColor`, `drawTokens`) und Firmware (`TextStyle.tint`, `drawToken`) gleich; Parität im Test.
- **Stilzeichen:** U+009D (Tönung für das nächste Zeichen) und U+009E (Umkehren). Umkehren: Puffer in der Zeilenfarbe füllen, Buchstaben löschen (`rbReverseBuffer`); Lauftext füllt mindestens 64 Spalten durchgehend.
- **„Auf der Tafel“:** NVS-Namensraum `rbon`, Schlüssel `k` (1 Bibliothek, 2 Programm, 3 Ambiente mit Farbe 1–7, 4 Animation) und `i` (Nummer); Status-JSON `onKind`, `onId`. Gesetzt am Ende eines erfolgreichen Auftrags (`rbOnPending` beim Einreihen, `rbOnSet` nach `runJob`), gelöscht bei Bearbeiten, Löschen, Überschreiben und Tafelwechsel (`rbOnClear`, `rbOnClearIf`).
- **Absturzspur und Tafel:** `httpBegin` schreibt `web:<uri>` als Phase; `/api/sign/forget` löscht die gespeicherte Tafel (NVS `rbsign`).
- **Web:** Verbindungshinweis nach 5 s (`RB_DOWN_AFTER_MS`), Zeitlimit der Statusabfrage 3 s, `rbDownText` unterscheidet „nie geantwortet / offline“ von „antwortet nicht“; `rbSignLoad` wiederholt bis zu dreimal.

## Technischer Nachtrag v0.6.1.0 bis 0.6.1.7: Animationen als Dateien (3.11.2026, fortgeschrieben 12.11.2026)

**Stand:** im Quellcode vorhanden und am Rechner geprüft (Dateispeicher mit dem echten Sketch-Code gegen ein Dateisystem im Speicher; Nutzlast gegen die unabhängige Referenz; Weboberfläche in Chromium). Arduino-Compile, echtes LittleFS, Webserver und BLE-Senden aus der Datei sind offen.

**Aufteilung:** Die Weboberfläche zerlegt und wandelt alles um (GIF-Decoder, Bildstreifen, Text-Raster, Farbreduktion auf die sieben LED-Farben, Planung der Bildfolge) und baut die **Nutzlast des Befehls `0x04`** (Format siehe Nachtrag 0.6.0.0). Die Firmware speichert und sendet nur. Der Browser lädt Nutzlast, Vorschaubild und Name hoch; es gibt keinen Gesamtpuffer im ESP32.

**Neu in 0.6.1.7 (Hardwaretest von 0.6.1.6):**
- *Nur Datenübertragungen:* `rbTxLongJob(Job)` = TEXT, PAGE, AMBIENCE, BAND, ANIM; nur dann ist `rbTxActive` gesetzt (Sperre, Webantworten im Auftrag, `busy` im Status). Web sperrt nur bei `busy`; Abfrage während der Sperre etwa jede Sekunde.
- *Status:* zusätzlich `boot` (Zufallskennung je Start, `esp_random() | 1`), `up` (Sekunden seit Start), `restart` (`hang`, wenn die Absturzspur den Wächter-Neustart zeigt; `crash` bei Reset-Grund Panic/Interrupt-/Task-/sonstiger Watchdog; sonst leer) und `restartPhase` (Phase aus der Absturzspur). Der kleine Status während einer Übertragung enthält `boot` ebenfalls.
- *Hänger-Erkennung (Web):* `/api/status` mit Zeitlimit 4 s; nach mindestens zwei Fehlschlägen und mehr als 6 s seit der letzten Antwort `rbDown` (gleiche Sperre wie bei einer Übertragung, Text „ESP32 antwortet nicht …“). Erste erfolgreiche Antwort hebt auf; neue Kennung mit `restart` → einmalige Meldung (`localStorage` `rb-restart-ack`).
- *Rahmen:* `body.rb-frame #appShell` ist `position:fixed` (oben/unten 0, seitlich 12 px bzw. am Laptop links 256 px), `html.rb-frame-doc` sperrt das Scrollen von Dokument und Body.
- *Exporte:* `RbExportOut` (512 Byte auf dem Stapel) für `http.txt` und `ram.txt`, `rbExportWaitHeap()` vor jedem Stück (bis 250 ms, Schwelle 14.000 Byte), auch für den Diagnosebericht.

**Neu in 0.6.1.6 (Hardwaretest von 0.6.1.5: keine Webantwort während einer Übertragung, B5/F9):**
- *Webantworten innerhalb eines Auftrags:* `loop()` setzt `rbTxActive` für die Dauer von `runJob` (einschließlich der einen Wiederholung). An den Wartestellen des Auftrags – Warten auf die Bestätigung eines Pakets (`tx_wait_notify`), 60 ms nach einer Bestätigung (`tx_after_ack`), 650 ms nach dem Verbinden (`ble_after_connect`), Pause am Auftragsende (`job_end`), 400 ms vor der Wiederholung (`job_retry`) – ruft `rbServeWebDuringTx()` höchstens alle `RB_TX_WEB_EVERY_MS` = 250 ms `web.handleClient()` auf. Pausen laufen über `rbTxDelay()` (Schritte zu 10 ms).
- *Antworten während `rbTxActive`:* Jede Route läuft über `httpRoute`/`httpRouteGuarded` (im Sketch gibt es nur noch diese zwei `web.on`) und `onNotFound`; statt des Handlers antwortet `rbTxReply()`: `GET /api/status` → 200 `{"state":"sending","busy":true,"message":"Übertragung läuft …"}`; `GET /` → 503 Warteseite (≈0,5 KB, `meta refresh` 3 s, `Retry-After: 3`); alles andere → 409 `{"ok":false,"busy":true,"message":"Übertragung läuft."}` mit `Retry-After: 2`. Alle Antworten sind feste Texte (kein `String`-Aufbau, keine Datei, kein großer Puffer); der Stapel des laufenden Auftrags trägt nur `handleClient` und die Antwort. Die normale Spur `rbPhase` wird nach jedem Aufruf auf die Phase des Auftrags zurückgesetzt.
- *Messung:* `rbTxWebCalls`, `rbTxWebStatus`, `rbTxWebWait`, `rbTxWebBusy`, `rbTxWebMaxMs`; `rbTxStackBefore` (freier Stapel direkt vor dem ersten Aufruf seit dem Start) und `rbTxStackAfter` (kleinster Wert nach einem Aufruf). In Text- und JSON-Diagnose (`txWeb`) und im RAM-Export.
- *Schalter:* `#define RB_WEB_DURING_BLE 1`; mit 0 kehrt `rbServeWebDuringTx` sofort zurück (Verhalten von 0.6.1.5; `rbTxActive` bleibt gesetzt, ändert dann aber nichts, weil nichts aufgerufen wird).
- *Browser:* `rbTxOn` (Klasse `html.rb-tx`) sperrt per CSS alles Sendende und Ändernde (`pointer-events:none`, blass) und zeigt `.rb-tx-pill` absolut auf dem Bedienfeld. Auslöser: Status mit `busy` (sofort) oder zweimal hintereinander `sending`/`queued` (kurze Steuerbefehle wie Helligkeit sperren so nicht sofort), eine 202-Antwort auf einen eigenen Auftrag (außer Helligkeit, Tempo, Modus, Ein/Aus) oder eine 409-`busy`-Antwort. Ende: Status ohne busy; Notbremse nach 120 s ohne Bestätigung. `api()` schickt während `rbTxOn` keine POST-Anfrage (Fehler 409 lokal) und wiederholt GET bei 409 `busy` alle 1,5 s bis 90-mal. `poll()` fragt während `rbTxOn` höchstens alle 2,4 s.
- *Schrift:* `rbFontInit()` statt einmaligem `fetch('/api/font')`: über `api()` (mit 503- und 409-Wiederholung), danach im Hintergrund alle 2 s (später 5 s), bis sie da ist; dann wird die Vorschau neu gezeichnet.
- *Blocktext 40 Seiten:* `PAGE_LIMIT` und `RB42_PAGES` = 40; `RB42_PAGES_V1` = 25 und `RB42BlockV1` beschreiben die alten Dateien. `rb42ReadBlock` liest bei passender alter Größe mit `rb42ReadBlockV1File` direkt in `rb42Block` (Kopf gleich, alte Prüfsumme geprüft, Rest geleert, neue Prüfsumme gesetzt); geschrieben wird immer das neue Format. Mehr RAM: 2 × 15 × 102 Byte ≈ 3,1 KB (`boardPages` und `rb42Block.pages`).
- *Mini einzeilig:* `align` wird bei `layout == 2` nicht mehr auf mittig gezwungen (drei Stellen in der Firmware, `drawLine` im Browser).
- *Rahmen:* `body.rb-frame` (gesetzt von `rbFrameSync()` für Kurzwahl, Bibliothek, Ambiente und die Listenansichten von Programmen und Animationen): `#appShell` 100dvh als Spalte, die Ansicht füllt den Rest, Listen (`#libList`, `#animList`, `#v42Programs`) mit `overflow-y:auto`, `#rbDock` als letztes Element ohne Abstand nach unten.

**Neu in 0.6.1.5 (Hardwaretest von 0.6.1.4: System-Minimum 400 Byte, Wächter-Neustart in `anim_get`):**
- *Abruf:* höchstens 1200 Byte Nutzlast je Antwort; die ganze Antwort (etwa 1,9 KB) entsteht in einem vorab reservierten `String` und geht mit `web.send` in einem Stück hinaus, nachdem die Datei geschlossen ist. Gemessen war, dass jeder 3000er-Teil den freien Heap kurzzeitig um 13 bis 23 KB senkte, weit mehr als die eigentlichen Daten; der Puffer der Sendekette (lwIP/WLAN), viele kleine Chunks und der Dateipuffer sind die **vermutete** Ursache (aus den Messreihen geschlossen, nicht am Gerät bewiesen). 503, wenn freier Heap < 24.000 Byte oder größter Block < 10.000 Byte (`ESP.getMaxAllocHeap()`) oder `reserve` scheitert; Feld `heap` für die Pause im Browser.
- *Lesende Routen:* `httpRouteGuarded()` antwortet unter 20.000 Byte freiem Heap mit 503 und `Retry-After: 1` (Liste siehe CHANGELOG). Die Oberfläche wiederholt lesende Anfragen bis 8-mal nach 450 ms. Status, Diagnose und Exporte sind nie geschützt, damit man den Zustand gerade dann sehen kann.
- *Startseite:* unter 22.000 Byte eine Warteseite (503, `meta refresh` 2 s, Notausgang `/?force=1`); mit gültigem ETag weiter 304.
- *Modus nach einer Animation:* Ist der letzte erfolgreiche Auftrag eine Animation oder unbekannt (`rb61LastKind != 1`), sendet ein Text-, Seiten-, Block- oder Ambiente-Auftrag den Modus (`0x06`) zusätzlich hinter den Daten. Anlass: Die Tafel zeigte im Test den ersten Inhalt nach einer Animation mit Linkslauf, obwohl der Modus vor den Daten gesetzt war. Ob die Wiederholung das behebt, ist offen.
- *Reihenfolge:* `/rb-anim/order.bin`, je ID zwei Byte (little endian). Fehlt die Datei oder ist sie leer oder beschädigt, gilt aufsteigend nach ID; unbekannte und doppelte Einträge werden übergangen, nicht genannte IDs aufsteigend angehängt. Neue Animation ans Ende, gelöschte heraus.

**Neu in 0.6.1.4:**
- *Abruf in Teilen:* `GET /api/anim/get?id=&off=&len=` (siehe Routentabelle). Grund: Der Webserver (`WebServer` des Arduino-Cores) sendet über `sendContent` in Stücken, die sich bei langsamem Empfänger in den Sendepuffern von lwIP und WLAN stauen; bei einer Antwort mit bis zu 40 KB Base64 und nur etwa 30 KB freiem Heap fiel dieser auf 1.640 Byte (Block 820 Byte, System-Minimum 352 Byte), eine Anfrage dauerte 5,5 s. Die Ursache im Puffer ist eine **Schlussfolgerung** aus den Messreihen, hier nicht reproduzierbar. Gegenmaßnahmen: Antwort auf höchstens 3000 Byte Nutzlast (rund 4 KB Text), Heap-Schutz mit Schwelle 16.000 Byte (503), kleine Stapelpuffer (600 Byte roh, 804 Byte Text; der kleinste freie Stapel lag bei 4.856 Byte von 8 KB).
- *Kleinste freie Nummer:* `rb61NewId()` sucht von 1 bis 9999 die erste Nummer, für die `LittleFS.exists(rb61Path(id))` falsch ist und keine Kurzwahl `types[i] == 4 && ids[i] == id` verweist (`rb61IdReferenced`). Bei beschädigter Kurzwahl-Datei (`rb42ShortcutsDamaged`) gilt höchste vorhandene Nummer + 1 (nie eine Nummer, auf die eine unlesbare Kurzwahl zeigen könnte). Es gibt keinen dauerhaften Zähler. Eine Kurzwahl kann damit auf eine fehlende Animation zeigen (Kachel „Animation fehlt“), bis sie neu belegt oder geleert wird; eine neue Animation übernimmt diese Nummer erst, wenn die Kurzwahl nicht mehr darauf zeigt.
- *Löschen:* nur die Datei; keine Kurzwahl-Schreibvorgänge.
- *Gesperrte Tasten:* rein in der Weboberfläche, Status-Feld `animActive` (seit 0.6.1.0).

**Neu in 0.6.1.3 (Aufräum-Build):**
- *Prüfsumme:* Standard-CRC-32 (zlib, Polynom `0xEDB88320`, Prüfwert für „123456789“ = `0xCBF43926`). Web: Tabellenverfahren; Firmware: bitweise ohne Tabelle (`rb61Crc32Update`), 256-Byte-Puffer, `rb61FileCrc` ruft `rbPhase("anim_crc")`, damit der Wächter bei großen Dateien nicht anschlägt. Geprüft wird (1) am Ende des Uploads (Datei neu lesen, fängt Übertragungs- und Schreibfehler), (2) in `rb61PrepareAnimFile` vor dem Senden. Dateien ohne Flag (0.6.1.0 bis 0.6.1.2) werden nicht geprüft.
- *Lesefehler:* `rb60CopyAnimSlice` setzt bei fehlgeschlagenem `seek` oder `read` (oder zu wenigen Bytes) `rb61ReadFailed`; `rb61PrepareAnimFile` setzt es zurück; `runJob` bricht in der MTU-Vorprüfung (nach der Schleife, vor `rawBrightness`) und in der Sendeschleife (nach `makeChunk`, vor `framePacket`) ab. Die MTU-Vorprüfung selbst bleibt (Befund N2 bewusst nicht umgesetzt: sie schützt vor zu langen Paketen).
- *Stapel:* `rbStackFreeMin()` = `uxTaskGetStackHighWaterMark(nullptr)` (auf ESP-IDF in Bytes), Diagnose-Text, JSON `minStack`, `ram.txt`.
- *Entfernt:* Route `/api/anim/duplicate`.

**Datei `/rb-anim/a<ID>.rba`** (ID 1 bis 9999, Dezimalzahl im Namen):

| Bereich | Größe | Inhalt |
|---|---|---|
| Kopf `Rb61AnimHeader` | 448 Byte (`static_assert`) | Kennung `RBA1`, Bildzahl (u16, 2–79), Zeit je Bild (u16, 1–2000 ms), Länge der Nutzlast (u32 = 27 + Bilder × 384), Flags (Bit 0 = Prüfsumme vorhanden, seit 0.6.1.3; andere Bits machen den Kopf ungültig), Namenslänge (1–40), Name (UTF-8, mit 0 abgeschlossen), Prüfsumme (CRC-32 der Nutzlast, 4 Byte little endian, Bytes 55–58, nur mit Flag), Füllbytes bis 64, Vorschaubild 384 Byte (erstes Bild, Ebenen R, G, B zu je 128 Byte) |
| Nutzlast | 27 + Bilder × 384 | genau die Bytes, die an die Tafel gehen |

Eine Datei gilt nur, wenn Kennung, Wertebereiche, Länge der Nutzlast und Dateigröße (448 + Nutzlast) zusammenpassen. Sonst erscheint sie in der Liste mit `broken` (zählt zu den 40 und lässt sich löschen, nicht senden).

**Routen** (Antworten JSON `{ok, message, id?}`; Fehlerstatus 400 Eingabe, 404 nicht gefunden oder beschädigt, 409 Controller beschäftigt oder Reihenfolge/Limit, 500 Dateisystem, 503 Dateisystem nicht eingerichtet, 507 kein Platz):

| Route | Zweck |
|---|---|
| `GET /api/anim/list` | `{ok, ready, max (79 Bilder), limit (40), free, total, items:[{id, name, frames, ms, broken, bytes, thumb}]}` (Bytes des Dateisystems; Vorschaubild als Base64); seit 0.6.1.5 in der Reihenfolge aus `order.bin` und unter 20.000 Byte Heap 503 |
| `GET /api/anim/get?id=[&off=][&len=]` | in Teilen: `{ok, id, name, frames, ms, total, off, n, heap, data}` mit `total` = Länge der Nutzlast, `off` = Anfang dieses Teils, `n` = Bytes in diesem Teil, `heap` = freier Heap beim Start (seit 0.6.1.5), `data` = Base64-URL ohne Füllzeichen; `off` Standard 0, `len` Standard und Höchstwert 1200 (0.6.1.4: 3000); 400 bei Abschnitt außerhalb, 404, 503 bei freiem Heap unter 24.000 Byte, größtem Block unter 10.000 Byte oder fehlendem Antwortpuffer (0.6.1.4: nur Heap unter 16.000) |
| `POST /api/anim/move` (0.6.1.5) | `id`, `to` (neuer Platz ab 0); schreibt `order.bin`; 400 bei unbekannter ID oder ungültigem Platz, 500 wenn die Datei nicht geschrieben werden kann |
| `POST /api/anim/put` | `off`, `data` (Base64-URL ohne Füllzeichen, höchstens 1200 Byte roh); erstes Stück (`off=0`) mit `frames`, `ms`, `total`, `name`, `thumb`, `crc` (seit 0.6.1.3, nur Ziffern, höchstens `0xFFFFFFFF`, sonst 400; bei Abweichung am Ende 422 und Upload verworfen); `abort=1` verwirft. Schreibt `up.tmp`, beim letzten Stück Prüfung und `rename` auf die kleinste freie Nummer (seit 0.6.1.4, siehe oben; 507, wenn keine frei ist) |
| `POST /api/anim/send` | `id`; startet den Auftrag `ANIM` mit `rb61PendingAnimId`; Antwort 202 |
| `POST /api/anim/rename`, `/delete` | `id` (und `name`); `/delete` entfernt nur die Datei und lässt Kurzwahlen unberührt (0.6.1.3 leerte sie noch, 0.6.1.4 nicht mehr; ADR-2026-11-04-J). `/duplicate` ist seit 0.6.1.3 entfernt |
| `POST /api/anim/put` mit `replace=<ID>` (0.6.1.2, Bearbeiten) | wie `put`, aber die Datei `a<ID>.rba` wird beim Abschluss ersetzt (`rename`; scheitert es, wird die alte Datei nach `a<ID>.rba.bak` verschoben, dann `rename`, bei Erfolg `.bak` entfernt, sonst zurückbenannt; `rb61RecoverBackups()` beim Start holt ein übrig gebliebenes `.bak` zurück, wenn das Original fehlt, sonst entfernt es es); die ID muss vorhanden und unbeschädigt sein (sonst 404), nicht mit `temp`; das Limit von 40 gilt nicht; geprüft wird weiterhin freier Platz für die komplette neue Datei plus Reserve |
| `POST /api/anim/put` mit `temp=1` (0.6.1.2) | wie `put`, aber das Ziel ist `/rb-anim/send.rba` (ID 60000): kein Listeneintrag, kein 40er-Limit; nur `POST /api/anim/send` mit `temp=1` sendet sie; `rb61DropTemp()` löscht sie nach dem Auftrag und vor jedem neuen Upload, `up.tmp` wird beim Start entfernt |

Urlencodierte POST-Körper mit Base64-URL (`-` und `_`, ohne Füllzeichen), weil der Arduino-`WebServer` einfach, aber nicht für große Binärkörper gebaut ist; ein Stück ist etwa 1,6 KB. Der Webserver ist einfädig; während eines BLE-Auftrags (`rb61Busy`) lehnen die Schreibrouten mit 409 ab.

**Kurzwahl Typ 4 (0.6.1.2):** `RB42Shortcuts` speichert Typ 4 und die Animations-ID (keine Namenskopie: die Kachel zeigt den aktuellen Namen). `/api/shortcuts/set` prüft mit `rb61AnimExists(id)`, `v042RunShortcut` ruft `rb61QueueAnim(id)` (setzt `rb61PendingAnimId`, Modus 0, Auftrag `ANIM`, Zustand `queued`). Beide Funktionen stehen in `RavestickBoard_Anim.h`, `RavestickBoard_v042.h` kommt davor; deshalb stehen die Vorwärtsdeklarationen im Sketch.

**Ausschnitt-Rahmen (Weboberfläche, 0.6.1.2):** `crop = {cx, cy, w}`, alle Werte als Anteil der Quellbreite bzw. -höhe; die Rahmenhöhe folgt aus `w · 16/64`. `cropRect` bildet das Quellbild so ab, dass der Rahmen genau die 64 × 16 Tafelpixel füllt (`scale = 64 / (w · Quellbreite)`); die Voreinstellungen werden dadurch exakt als Rahmen ausgedrückt (`cropFor`). Zeigerereignisse laufen auf `#animCrop` (`touch-action: none`, damit der Browser nicht scrollt oder zoomt); zwei Zeiger = Zwei-Finger-Geste.

**Senden:** `onAnimSend` -> `rb61PrepareAnimFile(id)` liest und prüft den Kopf und setzt Länge und Zeit; der Auftrag `ANIM` mit `rb60AnimPattern = ANIM_FILE` liest die Chunks über `rb60CopyAnimSlice` (Dateiposition 448 + Versatz). Ablauf, Antwortcodes und Wiederholungen wie im Animationstest; **kein `0x07`, kein `0x06`** (Hardwaretest 0.6.0.2: ohne Wirkung bei Animationen). Dauer bei 79 Bildern etwa 55 s (Adam: 0,2 s je Paket); der Wächter (25 s) wird je Paket über `rbPhase()` gefüttert.

**`animActive`:** `rb61LastKind` (0 unbekannt, 1 Text/Bild, 2 Animation) wird nach jedem erfolgreichen Auftrag gesetzt; `/api/status` liefert `animActive` = (Art 2). Die Weboberfläche sperrt den Tempo-Regler (und erklärt es), solange das gilt. Nach Neustart des ESP32 ist die Art unbekannt (der Regler bleibt frei). Die Tafel behält die Animation über das Ausschalten; nach dem Neustart des ESP32 weiß die Firmware es nicht.

**Aufbau des Sketchs:** Die neue Datei ist eine `.h` und bekommt von der Arduino-IDE keine automatischen Prototypen. Alles, was der Sketch schon vor ihrer Einbindung braucht (`ANIM_FILE`, `RB61_META_BYTES`, `rb61PendingAnimId`, `rb61LastKind`), steht oben im Sketch (nur Konstanten und Variablen vor der ersten Funktion, Regel aus 0.6.0.2). Eingebunden hinter `RavestickBoard_Library.h` (braucht `libraryMounted` und `LittleFS`) **und hinter `RavestickBoard_v042.h`** (braucht `rb42ProgramPlaying`); `rb61AnimBegin()` läuft nach `libraryBegin()`. **Regel für alle `.h`-Dateien:** Sie werden an der Stelle ihrer `#include`-Zeile eingefügt; jeder benutzte Name muss davor deklariert sein, und die IDE erzeugt für Funktionen in `.h`-Dateien keine Prototypen. In 0.6.1.0 war das verletzt (Compile-Fehler); `tests/decl_order.py` prüft die Reihenfolge des zusammengesetzten Sketchs näherungsweise.

**Weboberfläche (`RbAnim`):** reine Funktionen in einem eigenen `<script>`-Block (Nutzlast bauen, Base64, GIF-Decoder, Raster, Streifen, Farbumsetzung, Planung) vor dem Hauptskript, die Oberfläche (Ansicht `view-animations`) hinter den Hilfsfunktionen vor `init()`. GIF: zwischenzeitlich auf höchstens 192 Pixel Kantenlänge verkleinert, höchstens 300 Quellbilder; Einpassen `contain|cover|stretch|orig` mit Verschiebung; Farbreduktion auf die sieben Farben (Bits R=4, G=2, B=1) mit Schwelle, Floyd-Steinberg oder Bayer. Text-Raster: ein Zeichen je Pixel aus `.RGBCMYW` (zusätzlich `K`, `0` und Leerzeichen als „aus“, Groß- und Kleinschreibung egal); Tabulator-getrennte Zellen (Excel, höchstens ein Zeichen je Zelle, leere Zelle = aus) oder direkt aneinandergeschriebene Zeichen; eine Zeile ohne Tabulator und ohne Zeichen oder eine Zeile mit `---` am Anfang trennt Bilder; höchstens 512 × 512 Zeichen je Bild; ein 64 × 16 großes Raster entspricht 1:1 der Tafel, andere Größen werden wie GIF-Bilder eingepasst.

**Bekannte Grenzen:** Die Größe der LittleFS-Partition wird nicht aus der Partitionsdatei gelesen; `rb61FreeFor` nutzt `totalBytes()`/`usedBytes()` zur Laufzeit. 80 Bilder sind in der Oberfläche gesperrt (die Tafel lehnt sie laut Adam ab; an unserer Tafel ungetestet). Die Helligkeit (`0x08`) wird bei Animationen nicht gesendet; ihre Wirkung ist ungeklärt.

## Technischer Nachtrag v0.6.0.0/0.6.0.1: Animationstest (Befehl 0x04) und Antwortcodes (3.11.2026)

**Stand:** im Quellcode vorhanden und am Rechner geprüft; Arduino-Compile und Hardwaretest offen. Quelle der Formatfakten: Protokolldokumentation und Kodierer des OpenSign-Projekts (Adam Schulz, MIT). Unser Code ist eigenständig geschrieben und wurde lokal byte-genau gegen OpenSigns Kodierer abgeglichen.

**Nutzdaten (`0x04`, gespeicherte Animation):**

| Bereich | Größe | Inhalt |
|---|---|---|
| Kopf | 24 Byte | Nullen |
| Frameanzahl | 1 Byte | 2 bis 79 |
| Zeit je Frame | 2 Byte | Millisekunden, big endian (kleiner = schneller; Gegenteil zu `0x07`) |
| Ebene Rot, Grün, Blau | je Frames × 128 Byte | nacheinander über alle Frames; je Frame 64 Spalten zu 2 Byte, höchstes Bit = oberste Zeile |

Gesamtgröße 27 + Frames × 384 Byte. Grenze etwa 30 KiB (30 720 B): 79 Frames = 30 363 B passen, 80 Frames = 30 747 B nicht (die Tafel antwortet mit Status 0x04 „Datenlänge“). Die 30-KiB-Grenze stammt aus Adams Messung an seiner Tafel; an unserer ist sie ungeprüft.

**Paketierung:** wie beim Text. Chunks zu 128 Byte mit dem Kopf `Opcode (04), 00, gesamt (u16), Nr. (u16), Länge (u8), Daten, XOR` (XOR über alle Bytes nach dem Opcode), Rahmen `01 … 03` mit Escape (`02 x` steht für x − 4), Länge u16. Die Daten entstehen beim Senden Stück für Stück aus dem Muster (`rb60CopyAnimSlice`), analog zum Tile-Streaming, es gibt keinen Gesamtpuffer.

**Antwort der Tafel je Chunk:** `01 | Länge (00 05) | Befehl 00 Nr.(2) Status | 03`. Status 0 in Ordnung, 6 Prüfsummenfehler (Paket neu senden), 1–5 Fehler (Abbruch; 4 „Datenlänge“). Die Firmware liest die Antwort in der Benachrichtigung (`rb60ParseAck`, Kopie in einen kleinen Puffer, Auswertung in `sendPacket`) und zählt sie (`ackOk`, `ackNak`, `ackFatal`, `ackOther`). Nur wenn `rb60AckStrict` gesetzt ist (Animationsauftrag), ist Status ≠ 0 ein Fehlschlag; sonst bleibt `sendPacket` bei seinem bisherigen Verhalten. In 2 979 aufgezeichneten Antworten eines fremden Protokolls war der Status immer 0; die Fehlerfälle sind aus der Protokollbeschreibung übernommen und an unserer Tafel ungeprüft.

**Auftragsablauf `ANIM`:** Verbinden (Vor-Scan wie bisher), kein Tempo (`0x07`), kein Modus vorab, Daten in Chunks (bei Status 6 bis zu zwei Wiederholungen je Chunk), trennen. (Bis 0.6.0.2 folgte optional `0x06` mit einem wählbaren Modus; der Hardwaretest zeigte keine Wirkung, ab 0.6.1.0 entfällt er.) Route `POST /api/anim/test` mit `pattern` (`colors|bar|limit`), optional `n`, `ms`, `mode` (`keep|static|scroll`); Antwort 202 wie bei den anderen BLE-Aufträgen. Muster: *Farben* (7 Frames, eine LED-Farbe je Frame in der Reihenfolge blau, grün, cyan, rot, magenta, gelb, weiß, 700 ms), *Balken* (16 Frames, 60 ms, Eckpixel rot oben links und blau unten rechts), *Grenze* (79 oder 80 Frames, ab 0.6.0.1 300 ms, zuvor 40 ms; Balkenfarbe wechselt alle 8 Frames durch sechs Farben). **Seit 0.6.0.1** zeigt jedes Frame seine Nummer (Frame + 1, zweistellig, Ziffern 3×5 doppelt gross, 14 × 10 Pixel ab Spalte 25, Zeile 3; Farbfläche schwarz, Balken grün, Grenze weiß; die Nummer hat Vorrang vor dem Balken, die Eckpixel liegen außerhalb). Die Ziffern sind eine eigene Tabelle (`RB60_DIGITS`), nicht die Schriften des Sketchs.

**Aufbau des Sketchs (Arduino-Prototypen):** Die Arduino-IDE setzt automatisch erzeugte Funktionsprototypen vor die erste Funktionsdefinition der `.ino`. Jeder Typ (`enum`, `struct`, `class`), der in irgendeiner Funktionssignatur vorkommt, muss deshalb vor der ersten Funktion definiert oder vorab deklariert sein; vor der ersten Funktion dürfen nur Konstanten, Variablen und Typen stehen. In 0.6.0.1 war das verletzt (Animationsfunktionen vor `enum RamStage`), in 0.6.0.2 steht die erste Funktion (`rbPhase`) hinter den Typen und die Animationsfunktionen davor wieder dahinter. `tests/arduino_prototypes.py` prüft die Regel.

**Nicht verändert:** Stilmarken, Tile-Streaming für Text und Blockband, Tafelverwaltung, Wächter, Diagnose-Gerüst. Aufgehobene Aussagen weiter unten: „`0x04` nicht implementiert“ gilt ab 0.6.0.0 nur noch für eine *Funktion* (Animationen als Bereich); der Test ist vorhanden.

## Technischer Nachtrag v0.4.4.0 (31.10.2026): Stilmarken im Text

Farbe und Schrift pro Zeichen reisen als C1-Steuerzeichen im UTF-8-Text (je 2 Byte, Breite 0):

| Code | Bedeutung |
|---|---|
| U+0090 | Zeilenfarbe (Grundfarbe der Zeile) |
| U+0091..U+0097 | Farbe 1..7 |
| U+0098..U+009B | Schrift Original Normal / Fett / Engschrift / Mini (einzeilig) |
| U+009C | Schrift der Zeile (Grundlayout) |
| U+009D | (seit 0.6.1.8) gilt nur für das **nächste** Zeichen: ein färbbares Symbol bekommt die folgende Farbmarke als Färbung; nicht färbbare Symbole und Buchstaben ignorieren sie |
| U+009E | (seit 0.6.1.8) **Umkehren** am Zeilenanfang: Fläche in der Zeilenfarbe, Buchstaben aus |

Eine Marke gilt für die folgenden Zeichen derselben Zeile bis zur nächsten Marke. Bei Zweizeilig Mini werden Schriftmarken ignoriert, Farbmarken gelten. Zuordnung Schrift → Layout: [3, 4, 0, 2]. Die Oberkante richtet sich bei abweichender Schrift nach dem Layout der Marke (Layout 0 → 1, Layout 2 → 4, sonst 0). Symbole behalten ihre Eigenfarben. `measureText`, `drawInlineUtf8` und `drawInlineUtf8Window` teilen sich `styleApply` und `drawToken`; Streaming-Kacheln tragen den Zustand über Chunk-Grenzen. `decodeText` (Blockseiten) überspringt die Marken. Beim Verketten von Programmeinträgen steht zwischen den Texten `\xC2\x90\xC2\x9C`. Das Bibliotheksfeld fasst 1600 Byte einschließlich Marken. Ohne Marken ist die Ausgabe pixelgleich zu 0.4.3.4.

### Nachtrag v0.5.0.0: Tafelverwaltung

`signMine` (gespeicherte eigene Tafel) und `signActive` (aktuelle Tafel) sind `SignRef` {Adresse `aa:bb:cc:dd:ee:ff` klein geschrieben, Name nur ASCII ohne `"` und `\`}. `signLoad()` liest beim Start den NVS-Namespace `rbsign` (Schlüssel `addr`, `name`); ohne gültige Adresse ist keine Tafel eingerichtet und `runJob()` bricht mit „Keine Tafel eingerichtet“ ab. Vor-Scan und `bleClient->connect()` nutzen `signActive.addr`; der Adresstyp bleibt 0xFF (unbekannt) wie in den Vorversionen. Der Suchlauf (`signScanRun()`, `POST /api/sign/scan`) ist ein aktiver Scan über `RB_SIGN_SCAN_S` = 4 s, blockiert die Schleife wie jeder BLE-Auftrag (Spur `ble_scan_list`, der 25-s-Wächter greift nicht), sammelt höchstens zwölf Geräte (Dubletten: stärkstes Signal, Name übernommen) und liefert Tafeln (Name enthält „cool“, Dienst FFF0 oder gespeicherte Tafel) vor sonstigen Geräten, je Gruppe nach Signalstärke. Ist die Liste voll, verdrängt nur eine Tafel das schwächste Nicht-Tafel-Gerät. Wechsel (`save`, `use`, `back`) trennen eine bestehende Verbindung und setzen `bleLast` zurück; sie werden mit 409 abgewiesen, solange ein Auftrag läuft. `use` auf die gespeicherte Adresse gilt als Meine Tafel. Die Diagnose nennt nur die Art der Tafel und die Zahl der Wechsel, nie Adressen.

Die Weboberfläche (ab 0.5.0.1 ohne Chip in der Kopfzeile) zeigt Signalstärke aus dem RSSI: ≥ −60 `signal`, ≥ −70 `signal-high`, ≥ −80 `signal-medium`, ≥ −90 `signal-low`, sonst `signal-zero`. Zoom-Sperre: `touch-action: manipulation` auf allen Elementen (spezifischere Regeln wie `pan-y` und `none` bleiben wirksam), Viewport ohne Skalierung, `gesturestart/-change/-end` unterdrückt.

### Nachtrag v0.4.6.0: Stilmarken auf Blockseiten, Bluetooth-Zeichen bei Übertragung

`renderBlockPage` und der Kachel-Renderer `rb42RenderPageTile` messen und zeichnen jede Zeile über `rbPageLineWidth`/`rbPageDrawLine`. Enthält eine Zeile Marken (U+0090..U+009C), läuft sie über `measureText`/`drawInlineUtf8`, sonst unverändert über `decodeText`/`drawInline`. Das Seitenformat bleibt: `char line1[48], line2[48]`, die Marken liegen im Text (2 UTF-8-Bytes je Marke, 47 Bytes nutzbar). `onProgramSet` prüft die Breite aus der Darstellung (höchstens 64 Spalten) und lehnt sonst ab. Die Seite verwaltet den Stil in `RBSX.scroll`/`RBSX.page`; `RBS.a`/`RBS.b` sind Zugriffsfunktionen auf den Bereich des sichtbaren Editors, Verlauf je Bereich in `rbHX`.

Das Bluetooth-Zeichen nutzt keinen neuen Firmwarewert: `api0` setzt bei HTTP 202 (Auftrag angenommen) einen Zeitstempel; nach 3,5 s ohne Antwort wird „verbunden“ gezeigt, die erste Statusantwort (nicht `queued`/`sending`) löscht den Zeitstempel. Eine echte Zwischenmeldung des ESP ist nicht möglich, solange der Webserver im Auftrag blockiert.

### Nachtrag v0.4.5.1: Vor-Scan der Tafel

`runJob()` ruft vor einem *neuen* Verbindungsaufbau `bleScanForSign()` auf (nicht bei bestehender Verbindung, nicht bei der MTU-Neuverbindung). Der Scan ist passiv (`setActiveScan(false)`), Intervall 100, Fenster 99, Dauer höchstens `RB_PRESCAN_S` Sekunden; die Rückruffunktion vergleicht die Adresse der Werbung ohne Beachtung der Groß-/Kleinschreibung mit der Adresse der aktiven Tafel (`signActive`, ab 0.5.0.0; vorher fest im Code) und ruft beim Treffer `BLEDevice::getScan()->stop()`. Entscheidung: gesehen → verbinden; nicht gesehen, aber mindestens ein anderes Gerät gehört → kein Verbindungsversuch; nichts gehört → verbinden wie bisher (der Scan ist dann nicht aussagekräftig, etwa bei unpassender Rückruf-Signatur oder gestörtem Funk). Der Scan blockiert wie der Verbindungsaufbau die Hauptschleife; der Hang-Wächter kennt die Phase `ble_scan`. `/api/status` meldet `bleLink` und `bleLast`; die Seite wählt daraus das Bluetooth-Zeichen im Kopf.

Zur Messung des Heap-Tiefstands außerhalb von Anfragen speichert der 20-ms-Sampler zusätzlich die zuletzt beendete Anfrage, den zeitlichen Abstand und das Minimum davor. Das Minimum fällt dabei zwischen zwei Abtastungen; 20 ms können kürzere Spitzen verfehlen.

### Nachtrag v0.4.5.0: Gesten im Zeichen-Fenster und WLAN-Grenze

Die Zeichenfelder haben `touch-action: pan-y`: Der Browser übernimmt senkrechtes Wischen als Scrollen und meldet dann `pointercancel`; waagerechte Bewegungen bleiben Zeigerereignisse. Nach 8 px Bewegung entscheidet das Skript: waagerecht (oder Maus) = Markieren, mit Zeigerfang und `touchmove`-`preventDefault`, senkrecht = Geste verwerfen. Ein Tipp ohne Bewegung schaltet das Zeichen um; ein zweiter Tipp auf dasselbe Zeichen innerhalb 400 ms überträgt den Zustand auf das Wort (`rbzSelectWord`). Die Kopfzone liegt außerhalb des Scrollbereichs (kein `sticky`), das Schrumpfen hat eine Hysterese (an ab 60 px, aus unter 8 px), damit die veränderte Höhe das Scrollen nicht zurücksetzt. Die Farbleiste unten blendet ein `IntersectionObserver` am großen Farbblock ein und aus. Im Editor schrumpft die Vorschau nur, wenn die Seite danach noch mehr als etwa 260 px Scrollbereich hat.

`RB_AP_MAX_CLIENTS` ist 2. Zählt nur WLAN-Stationen am Access Point; die BLE-Verbindung zur Tafel ist davon unabhängig.

### Nachtrag v0.4.4.2: Anfragen und Sortieren in der Weboberfläche

Der Arduino-`WebServer` arbeitet Anfragen nacheinander ab. Gemessen mit 0.4.4.1: `/api/library` ≈ 940 ms (liest und prüft jeden Eintrag vollständig), `/api/collections` ≈ 300 ms. Die Weboberfläche vermeidet deshalb Anfragen: Listen tragen einen Zeitstempel (`rbFresh`), Seitenwechsel holen sie nur nach 60 s neu; `api()` zählt laufende Anfragen (`rbBusy`) und die Statusabfrage pausiert bis zu 6 s lang, solange eine andere läuft; Sortieren ordnet lokal um und stellt die Befehle in eine Kette (`rbQueueMove`), damit sie in Klickreihenfolge beim ESP32 ankommen. Listenabrufe warten auf die Kette und verwerfen ihr Ergebnis, wenn inzwischen neue Sortierbefehle anstehen. Nach einem Fehler wird die Liste einmal abgeglichen (abgekoppelt von der Kette, sonst wartet der Abgleich auf sich selbst).

### Nachtrag v0.4.4.1: Reihenfolge der Programme

`POST /api/collections/move` mit `id` (Programm-ID) und `to` (neue Position ab 0) verschiebt ein Programm in der Liste. Die Reihenfolge liegt in `/rb-lib/porder.bin` (je Programm ein Byte mit der ID, höchstens 24 Byte). `GET /api/collections` liefert zuerst die Programme in gespeicherter Reihenfolge, danach alle übrigen aufsteigend nach ID. Fehlende, doppelte oder ungültige IDs in der Datei werden ignoriert; ohne Datei gilt aufsteigende ID. Programmdateien (`p<id>.bin`) und Bibliotheksformat bleiben unverändert. Fehler: 400 bei ungültiger ID oder Position, 500 bei Schreibfehler. Die Datei ist nicht Teil des JSON-Backups.

## Ergänzung v0.3.5

### v0.3.5 – zusätzliche Steuer- und Symbolcodes

- `0x09 0x00` Display AUS, `0x09 0x01` Display EIN gemäß CoolLEDX-Referenztreiber; auf unserer Hardware noch **nicht** geprüft. UI kennt nur zuletzt gesendeten Befehl, liest den physischen Zustand nicht aus.
- Tempo `0x07` bisheriges Mapping 60..100 → 153..255 (`round(255 × slider / 100)`). Keine Laufzeitkalibrierung.
- 34 Sprite-Matrizen à 128 Byte (16×16×4 Bit); Indizes 0..23 alte Original-App, 24 Ravestick-Banane, 25 Kussmund, 26 Blume, 27 Biene, 28 Ente, 29 Kuh, 30 Kaktus, 31 UFO, 32 UFO mit grünem Strahl, 33 Alien. Vier neue App-Motive aus Screenshots beprobt, sechs eigene Motive.
- `🌼` und das historische Alias `🌹` zeigen beide Bitmap 26. UFO+Strahl über `🛸` + VS15 (U+FE0E) → interner PUA-Code U+E34D, analog zur Ravestick-Banane.
- Alle Symbole in Mini-Zweizeile bleiben 16 px hoch, Überlappung ist bewusst zulässig. Für Blume reduziert `tokenGap` den rechten Abstand um ein Pixel in Firmware **und** JS-Vorschau.

---

# RavestickBoard · Technische Bestandsaufnahme

**Aktualisiert: 25.10.2026 · Auf Hardware geprüft: v0.3.3; neues Modus-Feature v0.3.4 noch ungetestet.**

**Mess- und Architektur-Nachtrag:** In v0.3.3 erfolgreich: 650 Zeichen / 30.689 B und 301 gemischte Zeichen / 30.695 B. `107 + 6 × max(64, Pixelspalten)` ist die aktuelle Payloadformel, mit bewusst **vorläufigem 30-KiB-Softwarebudget**. Der frühere 600-Zeichen-Grenzwert ist seit v0.3.3 entfernt. Die tatsächliche Grenzgröße des LED-Boards bleibt unbekannt; BLE-Paketquittung beweist keine sichtbare Grafik. Siehe [`archive/ENTWICKLUNGSSTAND_v0.3.4_2026-10-25.md`](archive/ENTWICKLUNGSSTAND_v0.3.4_2026-10-25.md).

Dieses Dokument unterscheidet **durch Nutzer am konkreten Board bestätigt**, **im Quellcode vorhanden** und **für spätere Versionen geplant**. Die Firmware des LED-Boards wird nicht verändert. Historische v0.1.x-Einschränkungen sind weiter unten separat aufgeführt.

## Techniknotiz v0.3.3 – experimentelles Lauftext-Datenbudget (25.10.2026)

**Nur Lauftext**: Keine festen 600 Codepoint-Arrays mehr; UTF-8 wird mithilfe eines iterativen Decoders zweimal gescannt (Breitenmessung und Rendering). Variation-Selector U+FE0F wird übersprungen, Banane + U+FE0E bleibt das getrennte Ravestick-Piktogramm. Die tatsächlichen `tokenWidth()`-Maße aus Originalschrift/Symbolsprite plus ein Pixel Abstand je Zeichen ergeben die Bildbreite. Ein Terminatorabstand am Zeilenende wird nicht gezählt. Für Mini Zweizeilig zählt die **maximale** Breite der beiden synchronen Zeilen, nicht deren Summe; jede Zeile besitzt eine eigene RGB-Farbe. Der Frontend-Rechner benutzt dieselben Glyphenbreiten und berechnet `107 + 6 × max(64, Breite)` Bytes. Vorläufiges Budget `30*1024=30720` Bytes, maximale Spaltenzahl `floor((30720-107)/6)=5102`. Beide Seiten prüfen das Budget; Text wird nicht stillschweigend gekürzt.

Header: Der bekannte Protokoll-Header bleibt 107 Bytes groß, die ursprünglichen 80 Formatplätze werden nicht erweitert. Bitmapdaten folgen danach. **BLE-Paket-Notifications allein sind kein Anzeigebeleg**. Bei knappen zusammenhängenden RAM-Blöcken kann selbst unterhalb von 30 KiB eine dynamische Allokation fehlschlagen; dann keine BLE-Übertragung. NVS-PageRecord-Schema und historische Blockseiten bleiben unverändert. v0.3.3 wurde am 25.10.2026 vom Nutzer erfolgreich hardwaregetestet.

## 1. Geräte und Entwicklungsumgebung

| Komponente | Aktueller Teststand |
| --- | --- |
| Controller | TENSTAR ROBOT ESP32-C3 Super Mini, 160 MHz, 4 MB Flash laut `esptool` |
| Arduino | IDE 2.3.10, Espressif Arduino-ESP32 3.3.12, `ESP32C3 Dev Module` |
| USB | USB-C, `USB CDC On Boot: Enabled`; Firmware **ausschließlich per USB**, kein OTA |
| Partitionsschema | `No OTA (2MB APP/2MB SPIFFS)`; tatsächliche Partitionen bestimmen nutzbare Bytes |
| Tafel | Original-CoolLEDX, **64×16 Pixel**, sieben LED-Farben, Advertising-Firmwarekennung `06` |
| Tafeladresse | ab 0.5.0.0 nicht mehr im Code: „Meine Tafel“ liegt im NVS (Namespace `rbsign`), eine fremde Tafel nur im RAM; jede Tafel hat ihre eigene Adresse |
| BLE | Service `0000fff0-0000-1000-8000-00805f9b34fb`, Characteristic `0000fff1-0000-1000-8000-00805f9b34fb` (Read, Notify, Write Without Response) |
| Wi-Fi | ESP32-AP `RavestickBoard` (bis 0.6.1.4 `CoolLED1248`), Passwort `Banane1248!`, Browser `http://192.168.4.1`; **bewusst dokumentiertes Testpasswort** |

Die ursprünglichen Advertising-Daten laut BLE-Scan: `e1ebff0000037ec31000400106` (mit Herstellerkennung; enthält die getestete MAC, Höhe `0x10`, Breite `0x0040`, Farbmodus `01` und Firmwarekennung `06`). Der Nutzer hat bestätigt, dass der zuletzt übertragene Inhalt auf der Tafel ohne BLE-Verbindung und nach deren Stromtrennung erhalten bleibt.

## 2. Datenfluss

```text
Browser (iPhone, Laptop)
  └─ WLAN/AP → ESP32-C3-Webserver (lokal, ohne Internet)
                  ├─ HTML/CSS/JavaScript aus `RavestickBoard_WebUI.h`
                  ├─ Blockseiten/NVS und BLE-Auftragsverwaltung
                  └─ BLE FFF0/FFF1 → originale CoolLEDX-Tafel
```

Nach der ersten v0.2.0-Kompilierungsfehlermeldung (`'function' does not name a type`) wurde die Weboberfläche aus der `.ino` in **`RavestickBoard_WebUI.h`** ausgelagert. **Beide Dateien müssen im selben Sketch-Verzeichnis liegen.** `tools/sync_web.py` dient der Synchronisation des separaten Webquellcodes. Die korrigierte Fassung wurde vom Nutzer erfolgreich geflasht.

## 3. BLE-Protokoll und Übertragung

- Gerätespezifischer Rahmen: Start `0x01`, Big-Endian-Länge, Byte-Escaping der Werte `0x01..0x03`, Ende `0x03`.
- Text-/Bildübertragung nutzt **RGB-Bitebenen**, Spaltenreihenfolge, 16 Pixel Höhe = zwei Bytes pro Spalte und Kanal. Acht Zustände einschließlich Schwarz, davon sieben leuchtende Kombinationen.
- Nutzdaten werden für BLE in Blöcke mit bis zu **128 Bytes Rohdatenteil** samt Blockmetadaten/XOR-Prüfsumme übertragen. Notification und tatsächliche Bilddarstellung müssen separat bewertet werden.
- **`0x08` Helligkeit**: als eigenständiger Steuerbefehl auf unserer Hardware bereits getestet. Das aktuelle Webinterface führt einen eigenen Helligkeitsauftrag aus, aber noch **keine durchgängige Live-Aktualisierung während der Fingerbewegung**.
- **`0x07` Geschwindigkeit**: im bisherigen Lauftext-Sendeablauf verwendet. UI-Wert 1–100 wird aktuell auf Rohwert 0–255 skaliert; eine Entsprechung zur Original-App-Zahl **80** ist **nicht** nachgewiesen. Ein Live-Speed-Regler ohne Textupload fehlt.
- **`0x06` Anzeigemodus**: kurzer, eigenständiger Steuerbefehl mit *einem Byte Moduswert*. In v0.3.4 sind die Referenzwerte über das Live-Dropdown ohne Bild-Upload erreichbar. **Nur `0x01` und `0x02` sind auf der konkreten Tafel bestätigt**, übrige Namen stammen aus der [CoolLEDX-Referenzimplementierung](https://github.com/UpDryTwist/coolledx-driver/blob/main/src/coolledx/__init__.py):

  | `0x06`-Parameter | Referenzbezeichnung | Status am Ravestick |
  |---|---|---|
  | `0x01` | Standbild | getestet |
  | `0x02` | Linkslauf | getestet |
  | `0x03` | Rechtslauf | offen |
  | `0x04` | Aufwärts | offen |
  | `0x05` | Abwärts | offen |
  | `0x06` | Schneeflocke | offen |
  | `0x07` | Bild/Picture | offen |
  | `0x08` | Laser | offen |

  **Nicht verwechseln:** Die Moduswerte `0x04`, `0x06` und `0x08` sind Parameter des Befehls `0x06`, keine selbstständigen Opcodes. Der separate **Opcode `0x04` für gespeicherte Animationen** ist hiervon unabhängig. Ein Moduswechsel bestätigt noch keinen autonomen Szenenwechsel/keine Unterstützung einer bestimmten Animation.
- **`0x04` gespeicherte Animation**: OpenSign meldet autonome Animationen auf **einem anderen Referenzboard** (ca. 30 KiB, 79 Frames passen, 80 nicht). *Historisch (v0.2.0):* nicht implementiert. **Seit v0.6.0.0** als Animationstest vorhanden (siehe Nachtrag oben), **auf unserer Hardware ungetestet.**

### Verbindungskonflikte und Uploadverhalten

Die aktuelle Firmware verbindet sich für eine Übertragung zum Board, schickt Steuerbefehle und Daten und trennt anschließend. Während die Original-App die BLE-Verbindung belegt, kann ein Auftrag scheitern. Unter v0.1.1 wurde das automatische Wiederfunktionieren nach Freigabe durch die Original-App beobachtet, ohne ESP32-Neustart. **Eine dauerhaft offene Verbindung für Echtzeitregler ist noch nicht implementiert.**

Die vom LED-Board eingeblendete **Prozentanzeige erscheint bei jedem vollständigen Inhaltsupload** und lässt sich mit den bisherigen Steuerbefehlen nicht einfach im ESP32-Webinterface verbergen. Separate Modus-/Helligkeitsbefehle sollen dieses Verhalten vermeiden.

## 4. v0.2.0: Blockeditor und Seitenübertragung

| Eigenschaft | Tatsächlich umgesetzt |
| --- | --- |
| Seitenstruktur | `PageRecord`: UTF-8-Zeilen `line1[48]`, `line2[48]` (je maximal 47 gespeicherte Textbytes plus Abschluss), Layout, Ausrichtung, Farben, Dauer |
| Seitenanzahl | Maximal **12** Seiten in NVS (`Preferences`, Namespace `rbpages`, Schema 1) |
| Zeilenlimit | Maximal **10 Unicode-Codepoints pro Zeile**; zusätzlich Begrenzung der Bytefelder beachten |
| Anzeigedauer | **5–60 Sekunden je Seite**, gerechnet **nach** vollständig erfolgtem BLE-Upload |
| Große Zeile | 5×7-Glyphen mit vertikaler Verdopplung; aktuell ungefähr y=1 bis y=14 |
| Zwei Mini-Zeilen | 5×7-Glyphen bei y=0–6 sowie y=8–14; dazwischen **eine** unbeleuchtete Pixelreihe |
| Farben und Ausrichtung | Zwei separate Zeilenfarben (je 1–7), links/zentriert/rechts; keine Mischfarben pro Zeichen |
| Text-Payload | 24 führende Nullbytes + Textlänge + 80 Byte Zeichenmetadaten + 2 Byte Pixel-Länge + **384 Byte 64×16-Bitfelddaten** = **491 Bytes**, normalerweise **vier Datenchunks** |
| Steuerung | Manuelle Einzelseite oder automatischer ESP32-Seitenplayer; **jeder Wechsel vollständiger BLE-Upload** |
| Datenspeicherung | NVS-Blockseiten bleiben nach Browserreload und Controllerneustart erhalten; **kein automatischer Player-Neustart** |

**Am 23.10.2026 real bestätigt:** Start, iPhone-Webseite, Seiten anlegen/duplizieren/verschieben, Farbtrennung, zweizeilige Großbuchstaben-Minischrift, automatische Seitenfolge, individuelle Dauer, NVS-Persistenz und wiederholte Übertragungen. **13/14 ursprüngliche Testpunkte positiv, einzeiliger Schrift-Test ohne Ergebnis.** Das ist kein vollständiger Regressionstest aller API-Pfade.

**Wichtige Produktarchitektur:**

- **Seite:** Individuell gestaltetes Bild/Objekt.
- **Programm:** Eine oder mehrere Seiten, die *idealerweise mit einem* Transfer auf der Tafel autonom ablaufen. **Noch nicht implementiert.**
- **Playlist:** Mehrere Programme, deren Wechsel per ESP32/BLE erfolgen dürfen. **Der v0.2.0-Seitenplayer liefert dafür eine technische Grundlage, aber noch keine vollständige Programmbibliothek.**

## 5. Speicher und Diagnose

- **Vorhanden:** NVS für die aktuellen Blockseiten; RAM-Ringpuffer für Diagnose (56 Einträge); Fehler-/Transferzähler seit Boot; Status und TXT-Bericht.
- **Noch nicht vorhanden:** LittleFS-Programmbibliothek, dauerhaft gespeicherte Lauftext-Entwürfe, Browser-Reiterwiederherstellung, JSON-Backup/Import, Ordner/Tags/Favoriten.
- **Geplant:** LittleFS im vorhandenen ESP32-Flash für benannte Programme; Ex-/Import für externe Sicherung. microSD am ESP32-C3 via SPI nur **optionale spätere Erweiterung**, nicht für die heutige Textbibliothek nötig.
- **Speicheranzeigen:** `ESP.getSketchSize()` und Größe der **laufenden App-Partition** für rechnerisch freie App-Bytes; kein belegbarer SPIFFS/LittleFS-Verbrauch, solange kein Dateisystem gemountet wird. `ESP.getFreeHeap()`, `ESP.getMinFreeHeap()`, `ESP.getMaxAllocHeap()` für RAM-Diagnose.
- **Sicherheit:** AP-Passwort steht bewusst im Quelltext; kein zweites Weblogin. Der fehlende Geheimnischarakter ist bekannt und akzeptiert. Änderung per Weboberfläche bleibt geplant.

## 6. Schnittstellen von v0.2.0

| Methode/Pfad | Funktion |
| --- | --- |
| `GET /` | Weboberfläche aus Header |
| `GET /api/status` | Lauf-/Auftragsstatus |
| `GET /api/font` | Gemeinsame Glyphentabelle für Browser und Controller |
| `GET /api/diagnostics` | Diagnosestatus (JSON) |
| `GET /api/diagnostics.txt` | Vollständiger Diagnose-TXT-Export |
| `GET /api/program` | Aktuelle gespeicherte Seiten und Playerstatus |
| `POST /api/program/set` | Seite ändern und in NVS sichern |
| `POST /api/program/add` | Seite hinzufügen/duplizieren |
| `POST /api/program/delete` | Seite löschen |
| `POST /api/program/move` | Seite verschieben |
| `POST /api/program/show` | Seite einzeln übertragen |
| `POST /api/program/start` | ESP32-Seitenabfolge starten |
| `POST /api/program/stop` | Abfolge stoppen |
| `POST /api/text` | Lauftext/Standbild übertragen |
| `POST /api/brightness` | Helligkeit separat übertragen |

Alle genannten Schnittstellen sind **im korrigierten v0.2.0-Code vorhanden**. Dies bedeutet nicht, dass jede Fehlerbehandlung bereits hardwaregetestet wurde.

## 7. Historische Entwicklungsstufen

- **FirstText / v0.1.0:** Erster BLE-Text; eigene 5×7-Engschrift, ursprünglich Großbuchstaben und bei Überbreite automatischer Lauftext (Prototyp-Regel, später aufgegeben).
- **v0.1.1:** Diagnose im Browser und TXT-Export **auf Hardware bestätigt**. Log bewusst RAM-only. Erste Beobachtung von BLE-Konkurrenz mit Original-App und Wiederaufnahme nach Freigabe.
- **v0.1.2:** Unicode/Kleinbuchstaben, `GET /api/font`, 64×16-Punktvorschau, explizite Standbild-/Scrollwahl, Diagnose-Kopieren, Korrektur der App-Platz-Rechnung; nach erstem Typfehler kompilierte Korrekturfassung. Einzelne Glyphen sind unbefriedigend.
- **v0.2.0:** Separater Blockeditor, NVS-Seiten und Seitenplayer; erste `.ino` hatte JavaScript-/Arduino-Prototyp-Kollision, **Korrektur 1** trennt WebUI-Header ab; danach erfolgreich getestet.

## 8. Noch zu prüfen

Siehe [`ROADMAP.md`](ROADMAP.md) und [`THEMENSPEICHER.md`](THEMENSPEICHER.md): exakte Schriftkorrekturen (g/p/q/y, Ä/Ö/Ü, ß/ẞ), Mini stets in Versalien, Mini-einzeilig, Pixelüberlauf, Originalfonts Normal und Bold, Dauerlast/Heap, Live-Modus/SPEED/BRIGHTNESS, Animation `0x04`, native Blocktexte, bibliotheksfähiges Datei-/Objektmodell.

## 24.10.2026 · v0.3.0-Entwicklungszweig (nur Browser-/Quelltextprüfung)

- Weiterhin drei Sketch-Dateien im selben Verzeichnis: `.ino`, `RavestickBoard_WebUI.h`, `RavestickBoard_Assets.h`. Webquelltext wird per `tools/sync_web.py` synchronisiert.
- 82 Glyphen Normal + 82 Bold aus dem Archiv v02: pro Glyph Unicode-BMP `uint16` (LE), belegte Breite `uint8`, 16 Zeilen à `uint16` (LE). **35 Bytes pro Glyph**, 2 × 82 × 35 = 5.740 Bytes Pixel-/Metadaten.
- 24 rekonstruierte Originalsymbole sowie ein eigenes Bananensymbol. 16×16 Pixel mit 4-bit RGB-Code pro Pixel, **128 Bytes je Symbol**, 25 × 128 = 3.200 Bytes. 0=aus; RGB-Bits 4/2/1 für Rot/Grün/Blau.
- Sichtbare Symbolbreite = Differenz der äußersten tatsächlich beleuchteten Spalten +1; 1 Pixel Abstand vorläufig. **Original-App-Vorschub nicht abgeglichen.**
- Bei Emoji `🍌` wird Hersteller-Banane verwendet; `🍌︎` (U+1F34C + VS15) ist als separates Text-Token für die selbst gestaltete Ravestick-Banane reserviert. Browser/ESP32 interpretieren die Auswahl gleich. Das ist eine **projektspezifische** Unterscheidung, kein Unicode-Standard für Bananenarten.
- Farbcodierung des Herzens über ❤️ 💛 💚 🩵 💙 💜 🤍; C++ und JS verwenden denselben RGB-Farbcode. Die 16×16-Herzmaske wird umgefärbt. **Seit 0.6.1.8:** Das Menü bietet nur noch das rote Herz; die anderen Herz-Emojis werden in alten Texten weiter so dargestellt, neue Herzfarben entstehen über die Zeichenfarbe (Stilzeichen U+009D, siehe Nachtrag v0.6.1.8).
- Layoutwerte in `PageRecord.layout`: 0 Engschrift 14px; 1 Mini zwei Zeilen; 2 Mini eine Zeile **horizontal und vertikal zentriert**; 3 Normal; 4 Bold. Das bestehende NVS-Schema 1 und die Recordgröße bleiben unverändert.
- `/api/speed` sendet `0x07`, `/api/mode` sendet `0x06`, `/api/brightness` bleibt `0x08`, jeweils **ohne vollständige Bilddaten**. BLE-Verbindung für Folgekommandos maximal ca. 2,5 Sekunden inaktiv behalten; Hersteller-App-Koexistenz muss getestet werden.
- `localStorage` sichert Browser-Entwurf und Reiter, **nicht** als plattformübergreifende Controllerbibliothek. NVS behält die gespeicherten Blockseiten.
- **Nicht implementiert (Stand v0.3.x; seitdem teils nachgeholt):** native Programme ohne Prozentanzeige, pixelgenaue frei formatierte Zeichenabschnitte. Gespeicherte `0x04`-Animationen gibt es seit v0.6.0.0 als Test (kein Import, kein Editor), die Bibliothek seit v0.4.x als Flash-Dateien. Animationsdateien auf LittleFS sind für 0.6.1.0 geplant.
- **Sicherheit:** Kein reales Arduino-Kompilat/ESP32- oder LED-Tafel-Testprotokoll für v0.3.0 vorhanden. Änderungen nicht als hardwarebestätigt kennzeichnen.


## Technischer Nachtrag v0.3.2 (25.10.2026)

**Lauftext und BLE:** Controllerdatenpuffer `MAX_CHARS=600`, `MAX_COLUMNS=10.200`, RGB-Bilddaten bis 61.200 Bytes, Gesamtpayload bis 61.307 Bytes (einschließlich 107-Byte-Header). In v0.3.2 Korrektur 1 waren beide Felder statisch angelegt (122.507 Bytes dauerhaft). **Korrektur 2** allokiert dynamisch nur einen tatsächlich benötigten Payload-Puffer und rendert die RGB-Bilddaten direkt ab Byte 107. Freigabe erfolgt nach dem Übertragungsauftrag auch bei Fehlern. Für sehr lange Texte bleibt ausreichend zusammenhängender freier Heap eine Voraussetzung. Header-Formatplätze 25–104 reichen nur für 80 Zeichencodes, Feld 24 wird experimentell auf höchstens 80 gesetzt. Pixelmatrix und Paketanzahl können dennoch darüber hinausgehen. Das reale Boardverhalten ist ausdrücklich **unbekannt**. Bei Validierung werden UTF-8-Codepoints statt JS-UTF-16-Codeunits gezählt, die beiden Mini-Zeilen gemeinsam. Die Payloadlänge und Paketnummern sind 16-Bit-Werte.

**Layoutcodes (Speicherschema unverändert):** `0=Engschrift`, `1=Mini Zweizeilig`, `2=Mini Einzeilig`, `3=Standard`, `4=Standard Bold`. Für zweizeiligen Lauftext werden die beiden 7-Pixel-Zeilen auf eine gemeinsame Breite gerendert und synchron horizontal bewegt. Gleiche Farbe, keine neue Blockseitenstruktur.

**Webinterface:** v0.3.1 hatte im HTML des Symbol-Overlays einen fehlenden schließenden `</div>`-Tag. Dadurch wurden Status und Diagnose als weitere Flex-Kinder im Overlay angeordnet, was den schmalen, unlesbaren Dialog sowie überlagernde Statusfelder erklärt. In v0.3.2 ist die Hierarchie korrigiert und mit einem emulierten 375-Pixel-Mobilviewport auf eine 351-Pixel-Dialogbreite geprüft. Dies ist ein Browser-Smoketest, noch kein Test in mobilem Safari. Der Browserentwurf bleibt auf dem Endgerät in `localStorage`, NVS-Blockseiten auf dem ESP32.
