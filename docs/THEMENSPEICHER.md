> **Lesehilfe (02.12.2026, v0.8.4-dev):** Diese Datei ist ein Sammelbecken und wächst seit 0.1. Gültig ist der **neueste Abschnitt „Stand 0.6.1.x“** weiter unten und die [ROADMAP](ROADMAP.md). Die Kästchen `[ ]` in den Abschnitten bis 0.4.x (rund 170 Stück) sind **Geschichte** und werden nicht mehr abgehakt; was davon noch offen ist, steht in den neueren Abschnitten oder in der Roadmap (Hinweis aus beiden Code-Reviews, ChatGPT F-019).

> v0.4.2.5.2-dev: Bibliotheksfavoriten-Oberfläche entfernt; acht neu belegbare Kurzwahlen und Startseitentempo umgesetzt. Nicht mehr als offene UI-Forderung führen; Hardware-Abnahme und RAM-Problematik bleiben offen.

## 29.10.2026 – Stability / UI-01

- v0.4.2.5-dev Bündelung von JSON-API-HTTP-Chunks und statische SVG-Icons bereits im HTML.
- A/B-Erkenntnis: gzip und HTTP 304 funktionieren, kritischer systemweiter Heap-Tiefstand bleibt in B sogar bei einem Client nachgewiesen. Ursachenklärung offen.
- Für nächste Versionen: Adam Schulz/OpenSign, Opcode 0x04, Fehlerbestätigungen – noch keine Codeübernahme.

# Historischer Themenstatus · v0.4.2.4.2-dev-A/B (29.10.2026; Kästchen werden nicht mehr gepflegt)

## Hardwarebestätigt unter v0.4.2.4.1-dev
- [x] Boot/Compile ohne Panic; LittleFS-Bibliothek und Kurzwahlen nach Update erhalten.
- [x] Kleine Text→Block→Text-Laufbandkombination, korrekte Farben und 16 Leer-Pixelspalten.
- [x] Gemischtes Laufband über 30 KiB vollständig über geteilte Gruppen abgespielt, keine 20-s-Abschneidung.
- [x] Normaler gemischter Programmablauf, 2×3-Kurzwahlen, acht BLE-Modi, Preview-Icons, Diagnose-Menü, Bibliothek, Backup-Zusammenführung.
- [x] 2:55 h Laufzeit mit 75/76 Jobs erfolgreich; der einzelne Fehler war „Tafel nicht erreichbar“ (nicht Pakettimeout). **Kein stabiler Speicherbetrieb bewiesen:** System-Minimum 1.076 B bei zwei WLAN-Clients.

## Aktuelles Laborexperiment – A/B
- [ ] **v0.4.2.4.2-dev-A:** HTTP-Pfade/404, 20-ms-Heap-Sampler, `/api/http.txt`; Startseite unverändert unkomprimiert. Hardwaretest offen.
- [ ] **v0.4.2.4.2-dev-B:** gleiche Instrumentierung, gzip und Hash-ETag; korrekte HTTP 200/304 prüfen. Hardwaretest offen.
- [ ] Vor jeder Reihe Neustart; 1 und 2 WLAN-Clients, 20 Reloads, unveränderte/komprimierte HTTP-200-Aufrufe, 304 separat, unbekannte System-404-Pfade dokumentieren.
- [ ] Ursachenanalyse historische Heap-Einbrüche; bisher nur zeitlicher Zusammenhang mit zweitem WLAN-Client, **kein nachgewiesener Verursacher**.

## Weitere offene Punkte
- [ ] Eigene gespeicherte Text-/Blockvarianten per **„Als neuen Eintrag speichern“** anlegen, ohne ursprüngliche ID zu überschreiben.
- [ ] Im Programm-Editor **30-KiB-Kapazitätsanzeige** einschließlich tatsächlicher Upload-Gruppierung.
- [ ] Originale Lucide-Banane ohne kurz aufblitzendes Emoji beim Seitenstart.
- [ ] Claude-Befunde F-01–F-12 und S-01–S-06 weiterverfolgen; F-06 bereits in v0.4.2.4.1 korrigiert. BLE-Retry selbst weiterhin nicht provozierbar.

---

# Aktueller Themenstatus · v0.4.2.4-dev (28.10.2026)

**Prinzip:** Historische Abschnitte darunter bleiben als Entscheidungs- und Ideenarchiv stehen. Ein `[x]` bescheinigt nur den explizit genannten Test-/Implementierungsumfang; **in der neuen Firmware nicht automatisch erneut hardwaregetestet**. Alle alten Aussagen „noch offen“ sind für ihren damaligen Versionsstand zu lesen.

## Abgeschlossen oder hardwarebestätigt

- [x] Eigenes BLE/WLAN, Text-/Blockeditor, 7 Farben, Originalfonts und 16×16-Grafiken, Inline-Symbole, NVS-/LittleFS-Speicherung.
- [x] Sechs Kurzwahlen, Bearbeitung gespeicherter Einträge unter gleicher ID; aus leeren Kurzwahlen direkt Einrichtung öffnen.
- [x] Programme aus benachbarten Lauftexten oder Blockfolgen werden verkettet, soweit das Datenbudget reicht; bei einem Einzelupload läuft die Tafel autonom.
- [x] Gemischte Programme mit ursprünglicher Standbilddarstellung wechseln automatisch (v0.4.2.2 Hardwaretest), jedoch nicht exakt synchron.
- [x] Neue alternative Verkettung **„Alles als Laufband“** über Blockseiten und unterschiedlich formatierte Texte (v0.4.2.3 Hardwaretest: kleines Laufband, Farben/Symbole korrekt).
- [x] Blockzyklus-Messungen bei Tempo 60/70/80/90, 4 Seiten 80: 6,33 s. Nicht für Lauftextgeschwindigkeit extrapolieren.
- [x] Löschung verwendeter Bibliothekseinträge, Programme rot markiert, Reparatur vor Wiedergabe; direkte Kurzwahl wird bei Löschen geleert.
- [x] Lucide-Iconplan, acht BLE-Direktmodi, MIT-Lizenz plus eigene ISC-/MIT-Drittanbieterhinweise (v0.4.2.3 / Repo).

## Für v0.4.2.4 umgesetzt, Test offen

- [ ] **STAB-24:** Geteiltes Laufband darf nicht nach fixen 20 s abgeschnitten werden; vorläufig konservative Zeitsteuerung prüfen.
- [ ] **BLE-24:** Paketabbruch (Paket 70/106 in v0.4.2.3) – einmaliger vollständiger Retry mit Neuverbindung; tatsächliches Recovery auf der LED-Tafel prüfen.
- [ ] **RAM-24:** Gemischte Laufbänder tileweise rendern; Langzeit-/Mehrfachtests und Heap-Fragmentierung prüfen.
- [ ] **UI-24:** Eine globale feste Tafelsteuerung mit wiederverwendeten Bestandselementen, kleine Kacheln wie in den Paint-Mockups. Mobiles Layout auf echter Hardware prüfen.
- [ ] **PRE-24:** Nur Lucide-Icons in Preview: Anfang, Play/Pause, Schnecke/Vogel/Hase; dynamische Symbole bleiben nach Tastenbetätigung sichtbar.
- [ ] **DOC-24:** Dokumentation/Community-Dateien aufeinander abstimmen, README in Wir-Perspektive und KI-Mithilfe beibehalten; Repository-Abnahme offen.

## Weiterhin offen / bewusst später

- [ ] Lauftextkalibrierung: reale Zykluszeit abhängig von Textpixelbreite und Tempo (mindestens zwei Messwerte bei Tempo 80); auch Blockgeschwindigkeit außerhalb Tempo 60–90 untersuchen.
- [ ] Geteilte Scrollbänder an Inhaltsgrenzen synchron mit dem tatsächlichen LED-Durchlauf wechseln; der 30-KiB-Wert ist eine vorsichtige Softwaregrenze.
- [ ] Langzeitstabilität BLE/WLAN, zeitweilige RAM-Tiefstwerte, mehrere Clients, Diagnosen bei langen Uploads; fehlende Paketbestätigungen ohne verlorenen Programmzustand behandeln.
- [ ] Pixelgenaue Fortschreibung der originalen Pixelarts und Lizenz-/Herkunftsfragen für Herstellerinhalte getrennt betrachten.
- [ ] Animationen, GIF, Countdown, Stoppuhr, Punktetafel, per Zeichen formatierbarer Text, individuelle WLAN-Zugangsdaten, BLE-Gerätesuche, mehrere Displays – keine Implementierung in v0.4.2.4.

---

# Themenstand v0.4.2.3-dev

## Ergänzung v0.4.2.3-dev – unsere neuen Themen

- **Alles als Laufband:** Alternative zu gemischten, stehenden Blockfolgen ist programmiert: Lauftext und jede 64×16-Blockseite mit 16 Leerspalten horizontal verbinden. **Noch nicht auf CoolLEDX abgenommen.** Längere Programme werden am Inhalt/Seitenrand unterteilt; Übergänge bleiben vorerst zeitgesteuert.
- **Lucide-Oberfläche:** Iconplan als lokale Inline-SVG-Sammlung, inklusive acht manueller Direktbefehle ohne aktive Auswahlmarkierung; Lizenztexte für ISC und Feather/MIT stehen in `THIRD_PARTY_NOTICES.md` und sind in `LICENSE` referenziert. Hardware- und iPhone-Test ausstehend.
- **Backup-Import:** Erkennung identischer Namen **und** Inhalte und ID-Neuzuordnung ist eingeführt, Test mit mehrfach importierten Backups noch ausstehend.
- **UI-Korrektur:** „+ Neu“ im Editor, leere Kurzwahl öffnet Einrichtung, defektes Programm in Kurzwahl optisch hervorgehoben.
- **Noch offen:** reale Lauftextzeitkalibrierung; Tempo-Sperrverhalten bei Programmende prüfen; langfristige Transaktionssicherheit von Backup-Merges; Stromausfalltests.

## Messwerte und offene Fragen zu gemischten Programmen (v0.4.2.2)

Originalmessungen auf CoolLEDX, Zeit vom Start der ersten Seite bis zu deren erneutem Erscheinen:

| Seiten | Tempo | Start | Ende | Umlauf |
|---|---|---|---|---|
| 4 | 60 | 00:01,64 | 00:14,29 | 12,65 s |
| 4 | 70 | 00:00,93 | 00:10,35 | 9,42 s |
| 4 | 80 | 00:00,30 | 00:06,61 | 6,31 s |
| 4 | 90 | 00:00,34 | 00:03,43 | 3,09 s |
| 6 | 80 | 00:09,64 | 00:19,14 | 9,50 s |

Heuristik im getesteten Bereich: `T[s] ≈ Seiten × 0,0795 × (100 - Tempo)`, nicht automatisch auf Tempo 1–59 oder 91–100 extrapolieren. Die Formel ist für Blöcke, nicht für laufende Pixelband-Texte kalibriert. Exakter Start der Darstellung nach dem BLE-Upload und Synchronisationsjitter bleiben offen. Gemischte Programmgruppen dürfen Prozentanzeigen beim notwendigen Upload haben. Direkte Nutzertests für TEXT → BAND → TEXT und leere/verwaiste Programmschritte ausführen.


- **Datenbudget prüfen:** Das vorläufige Limit von 30 KiB bleibt aus Sicherheitsgründen in der Firmware. Tatsächliche Hardwaregrenze der CoolLEDX und Verhalten jenseits 30 KiB später systematisch bestimmen, ohne unkontrolliertes Übertragen im Livebetrieb.
- **Erweiterter Editor:** Einzelne Buchstaben/Abschnitte einfärben; erst dort ist eine benutzerdefinierte Rückgängig-/Wiederholen-Historie sinnvoll. Native Texteingabe-Rücknahme bleibt im Basis-Editor erhalten.
- **BLE-Modi:** Alle acht Darstellungsmodi laut erstem Nutzer-Hardwaretest funktionsfähig, einschließlich Anwendung auf verkettete Blockbilder. Technische Kommandonummern gehören in die Dokumentation/Diagnose, nicht in die Standardauswahl.
- **Programmgruppen:** Für gemischte Gruppen erfolgt weiterhin ein Upload bei einem Wechsel des Modus; Optimierungen und Prüfung der Gruppendauer als eigene Tests.
- **Speichergrenze:** Der Bibliotheksindex erlaubt bis zu 192 IDs; variable Dateigrößen, Flash-Verbrauch und Stromausfalltests bleiben Zukunftsthemen.

---

# Stand v0.4.2-dev: Neue, noch ungetestete Firmwarefunktionen siehe [ROADMAP](ROADMAP.md) und [ENTWICKLUNGSSTAND](archive/ENTWICKLUNGSSTAND_v0.4.2.md). Die unten stehenden älteren Einträge sind Planungshistorie, nicht der aktuelle Status.

## Ergänzung v0.3.5

### v0.3.5 – Stand der Piktogramme

Kussmund, Blume, Biene, Kuh als vollständige 16×16-Farbmatrizen aus Original-App-Screenshots rekonstruiert; LED-Board-Abgleich fehlt noch. Eigene Bilder: Ravestick-Banane, Quietscheente, Kaktus, UFO, UFO mit Strahl, Alien grün/schwarze Augen. Stern y-zentriert, Blume rechts ein Pixel enger. Weiter offen: weitere Ideen aus früheren Listen (z. B. Tropfen, Katze) nach gesonderter Planung. Die Symbolüberlagerung über zwei Mini-Zeilen wird ausdrücklich beibehalten.

---

# Themenspeicher und Aufgabenregister


## Nachtrag 25.10.2026 – v0.3.4 ist ein neues Feature, keine v0.3.3-Korrektur

- v0.3.3 **auf echter Hardware bestätigt**: 650 Textzeichen / 30.689 B, 301 gemischte Zeichen / 30.695 B, zwei Farben für synchronen Mini-Lauftext; sieben gespeicherte Seiten erhalten. Die damaligen „ungeprüft“-Markierungen in älteren Abschnitten sind historisch.
- v0.3.4 führt `0x03`–`0x08` als **zusätzliche Parameter des Kommandos `0x06`** im normalen Modus-Dropdown; Tests auf der konkreten Tafel noch offen. Ein separater „Testbereich“ ist nicht gewünscht.
- Priorität: reale Namen, Wirkungen und sichtbare Prozentanzeige zu jedem Wert dokumentieren; `0x04` als Modus **nicht** mit `0x04` als eigenständigem Animationsbefehl verwechseln.

## Nachtrag 25.10.2026 – Nächste Entwicklungsschritte nach v0.3.3

- v0.3.3: Testkandidat für datenbasierten Lauftext-Editor ohne 600-Zeichenlimit, vorläufige 30-KiB-Auslastung, individuelle Farbe pro Zeile in Mini Zweizeilig (noch nicht auf echter Hardware getestet).
- Nach neuer Grenzmessung: Die Byte-Obergrenze vom tatsächlichen LED-Board-Verhalten abhängig machen, inklusive RAM-Limit des ESP32-C3. 300 × ⚠️ (30.701 B) ist knapp innerhalb des vorläufigen Budgets, 301 × ⚠️ außerhalb.
- **Bibliothek:** Einzeltexte unabhängig mit Schrift, Farben, Symbolen, Titel und ggf. Geschwindigkeit speichern und bearbeiten.
- **Verketteter Lauftext als Programm:** Auswahl mehrerer Bibliothekseinträge, Reihenfolge und Leer-Spalten frei wählbar, offline zu einem einzigen 16-Pixel-hohen Pixelstreifen zusammenstellen, einmal per BLE übertragen. Vorteil: nicht zwischen den Nachrichten erneut die Fortschrittsprozentanzeige. Die Datenkapazität muss für alle zusammengesetzten Beiträge reichen.
- Echte Blockseite mit eigener Standzeit / eigenem Modus ist **nicht** automatisch in einem verknüpften Lauftext darstellbar; dafür später Hersteller-BLE-Format genauer erforschen oder separates Ersatzkonzept.
- Fehlende Symbole (u. a. Kuss, Blume, Biene), neu gezeichnete Banane/Gummiente, selektive Zeichenformatierung, Vorschau-Rework und BLE-Seitenplayer-Stabilität bleiben auf der alten Roadmap.

## Zwischenstand 24.10.2026 · v0.3.1-Testkandidat, noch nicht hardwarebestätigt

**Nicht mit einer fertigen Abnahme verwechseln:** Für v0.3.1 sind die nachfolgenden Teilumsetzungen im Quellcode enthalten und browserseitig syntaktisch beziehungsweise per simuliertem API-Smoke geprüft, aber Arduino-Kompilierung, LED-BLE-Transfer und iPhone-Praxistest sind noch ausstehend.

- **`EDT-11`, `QA-02` (Teilumsetzung):** 80 statt 40 Lauftext-Zeichen, größere Pixelpuffer und passende Browserprüfung. Da der bestehende Protokollkopf nur 80 Zeichen-Slots vorsieht, ist darüber hinaus keine Erhöhung zugesagt. Die reale maximale Zeichen-/Pixelbreite der Tafel bleibt offen. Tests mit Symbolketten besonders wichtig.
- **`EDT-22`, `LIB-11` (Teilumsetzung):** Demotext aus dem Lauftextfeld entfernt, bisheriger `localStorage`-Schlüssel für den Browserentwurf bleibt. Dauerhafte Bibliothek und Speicherung des vollständigen Undo-Verlaufs sind weiterhin offen.
- **`EDT-15` (Teilumsetzung):** Undo und Redo für **Textänderungen in Lauftext / Zeile 1 / Zeile 2**, inklusive per Picker eingefügter Symbole, maximal 100 Zustände je Eingabefeld pro Browsersitzung. **Noch offen:** Löschen/Verschieben von Seiten, Farben, Fonts, Mehrfachauswahl, nach Reload rekonstruierter Undo-Verlauf. Kein Undo-Schritt überträgt automatisch ans Board.
- **Symbol-Picker / mobile UI (Teilumsetzung):** Knopf am jeweiligen Textfeld, Cursorposition vor Öffnen sichern, Overlay öffnen, Symbol an Position einfügen. Der alte Picker am unteren Seitenende entfällt.
- **`FNT-19` (Teilumsetzung):** Mini-Leerzeichen nun **2 Pixel interne Leerbreite + 1 Pixel Zwischenabstand**. Noch per Vergleichsbild und auf dem realen Board beurteilen. Originalschriftarten und deren Leerzeichen unverändert.
- **Vorschau/Helligkeit (Teilumsetzung):** Sticky-Vorschau und Entfernen des redundanten Helligkeit-Buttons. Helligkeitssignal bleibt am Live-Schieberegler. Vier gewünschte Schriftlabels vorrangig; alte Engschrift bleibt zusätzlich als Bestands-/Kompatibilitätseintrag sichtbar, damit gespeicherte Altseiten weiterhin bearbeitbar sind.
- **`EDT-24` offen:** Jede Zeile der zweizeiligen Mini-Blockseite separat links/zentriert/rechts ausrichten. Hierfür noch keine NVS-Migration eingebaut; bestehende Seiten niemals still überschreiben.
- **`SYM-09` bis `SYM-16` offen:** Kussmund, Blume, Biene, Sternlage, Blüten-Abstand, neue Banane und Quietscheente bleiben **geplant**, nicht in v0.3.1 enthalten.
- **🎨-Formatierungseditor und freie Hybridlayouts offen:** Nicht in v0.3.1; gezielt als gesonderte größere Entwicklungsschritte behandeln.


**Stand:** 24.10.2026, einschließlich Praxistest der v0.3.0-dev und der danach vereinbarten Änderungswünsche. Die vorherigen Einträge bleiben zur Rückverfolgbarkeit erhalten. Neue Funktionen gelten erst nach Umsetzung und Prüfung als verfügbar.  
**Status:** `[x]` = im bezeichneten Umfang durch Nutzer-/Hardwaretest bestätigt oder Dokumentationsaufgabe erledigt; `[ ]` = offen/teilweise/noch nicht abschließend verifiziert. Eine Implementierung allein ist kein Hardwaretest.  
**Prioritäten:** P0 = Basis/Fehlerdiagnose, P1 = Kerneditor, P2 = Bibliothek/Spezialprogramme, P3 = spätere Option. Die Umsetzungsreihenfolge ergibt sich aus der aktualisierten `ROADMAP.md`.

**Pflegeprinzip:** Keine Idee verschwindet. Neue Themen bekommen eine eindeutige ID. Eine Aufgabe gilt erst als erledigt, wenn Ergebnis und reales Testdatum im `CHANGELOG.md` stehen.

## A · Verbindung, Hardware, Architektur

- [x] **SYS-01 · P0** ESP32-C3 Super Mini über USB-C in Arduino IDE programmieren (22.10.2026).
- [x] **SYS-02 · P0** CoolLEDX mit BLE-Scan finden; `FFF0`/`FFF1` auslesen (22.10.2026).
- [x] **SYS-03 · P0** Helligkeit über BLE einstellen, `0xFF` sichtbar erfolgreich (22.10.2026).
- [x] **SYS-04 · P0** Eigenen mehrfarbigen Text über BLE übertragen; `FUCK YES` real sichtbar (22.10.2026).
- [x] **SYS-05 · P0** Eigenes WLAN und iPhone-Webinterface; Text `TEST 123` real sichtbar (22.10.2026).
- [x] **SYS-06 · P0** 64×16-Pixel-Daten und 7-Farben-Modus aus BLE-Advertising erkannt (22.10.2026).
- [x] **SYS-07 · P0** Ohne laufende BLE-Verbindung gespeicherte Anzeige abspielen; nach Stromverlust erhalten (Nutzerbeobachtung).
- [ ] **SYS-08 · P1** BLE-Adresse nicht hart codieren: Gerät(e) erkennen und zuordnen.
- [ ] **SYS-09 · P1** Nach fremder Verbindung durch Original-App automatisch wieder handlungsfähig werden; Wiederaufnahme in v0.1.1 beobachtet, verbindliche Tests für v0.2.0, Timeout und Statusmeldungen offen.
- [ ] **SYS-10 · P1** BLE-/WLAN-Koexistenz, Transfergrößen, Langzeitstabilität messen.
- [ ] **SYS-11 · P2** Konfiguration und nutzbare Speicherkapazität messen (Programmpartition, Dateisystem, freier RAM).
- [ ] **SYS-12 · P3** Mehr als eine LED-Tafel verwalten (Idee aus der Diskussion über weitere Boards; Nutzen/Machbarkeit prüfen).

## B · Diagnose, Troubleshooting, Wartung

- [x] **DIA-01 · P0** Diagnosebereich direkt im Webinterface. **v0.1.1 auf echter Hardware bestätigt; Regression bei neuen Versionen bleibt sinnvoll.**
- [x] **DIA-02 · P0** Diagnose-TXT-Download mit Hardware, Firmwarestand, Resetgrund, Uptime und Zeit seit Start. **v0.1.1 auf echter Hardware bestätigt; Regression bei neuen Versionen bleibt sinnvoll.**
- [x] **DIA-03 · P0** Heap frei, Minimum Heap, größter freier zusammenhängender Block. **v0.1.1 auf echter Hardware bestätigt; Regression bei neuen Versionen bleibt sinnvoll.**
- [x] **DIA-04 · P0** BLE-Verbindungs-, Disconnect-, Timeout- und Transfer-Ereignisse; BLE-Notification separat von Write-Erfolg. **Grunddiagnose in v0.1.1 auf echter Hardware bestätigt.** Detaillierte Retry-Strategie separat offen (`SYS-09`, `BLE-15`).
- [ ] **DIA-05 · P0** HTTP-Aufträge, Queue-Status und Fehlerursachen für Webinterface-Fehlersuche. Zähler/Status seit v0.1.1 vorhanden; **vollständige Fehlerpfad-Tests in v0.2.0 offen**.
- [x] **DIA-06 · P0** Begrenzter RAM-Ringpuffer für letzte Ereignisse und separate Fehlerzähler; keine dauernden Flash-Schreibzugriffe. **v0.1.1 auf echter Hardware bestätigt; Regression bei neuen Versionen bleibt sinnvoll.**
- [ ] **DIA-07 · P1** Dateisystem gesamt/belegt/frei; Speichergrenzen prüfen.
- [ ] **DIA-08 · P1** Letzten gravierenden Fehler/Resetmarker optional stromausfallsicher, nach Flashverschleiß-Abwägung.
- [x] **DIA-09 · P1** Protokollierung von Erfolgen *und* Fehlschlägen, Transferdauer, Datenmenge, Paketanzahl. **v0.1.1 auf echter Hardware bestätigt; Regression bei neuen Versionen bleibt sinnvoll.**

## C · Vorschau als LED-Dot-Matrix

- [ ] **PRE-01 · P0** Fester **64×16-Ausschnitt** statt Textbreite mitzuskalieren. **v0.1.2 implementiert; Pixelgenauigkeit gegenüber dem realen Gerät noch nicht systematisch abgenommen.**
- [ ] **PRE-02 · P0** Einzeln sichtbare **runde LED-Punkte** inklusive dunkler/unbeleuchteter Punkte und Punktabstand (nicht nur glatte Pixelblöcke). **v0.1.2 implementiert; gezielter iPhone-Vorschauregressionstest weiterhin offen.**
- [ ] **PRE-03 · P0** Lauftext im festen Fenster animieren; keine automatische Verkleinerung. **v0.1.2 implementiert; reale Geschwindigkeit unkalibriert.**
- [ ] **PRE-04 · P0** Playersteuerung: Play/Pause, Neustart und **Fast Forward** für lange Texte (1×, 2×, 4×; 8× explizit gestrichen). **v0.2.0 implementiert, 1×/2×/4×; separate systematische Vorschauprüfung noch offen.**
- [ ] **PRE-05 · P1** Optional Vorschau-Zeitleiste/Scrubbing oder Sprung zu Folgeseite, damit lange Programme schnell prüfbar sind.
- [ ] **PRE-06 · P1** Pixelvorschau für mehrere Seiten, zeilenweise Darstellung und gemischte Schriftarten/Farben.
- [ ] **PRE-07 · P1** Vorschaubewegung möglichst realitätsgetreu: Laufrichtung und Geschwindigkeitsabgleich mit echter Tafel.
- [ ] **PRE-08 · P1** Statische Seiten mit Positionierung/Überlaufmarkierung; kein ungefragter Auto-Umbruch/Schrift-Shrink.

## D · Texteditor, Modi und Seiten

- [x] **EDT-01 · P0** **Explizit** auswählen: Lauftext vs. statische Seiten; unabhängig von Textlänge. **v0.2.0 auf echter Hardware bestätigt: Lauftext- und Blockeditor getrennt.**
- [x] **EDT-02 · P1** Seiten separat erstellen, gestalten, sortieren, duplizieren, löschen.
- [ ] **EDT-03 · P1** Seiten individuell konfigurieren (Text, Font/Größe, Farbe, Position, Dauer).
- [ ] **EDT-04 · P1** Manueller Seitenwechsel und automatischer Seitenwechsel mit individuell einstellbarer Dauer.
- [ ] **EDT-05 · P1** Endlos/Einmal/Wiederholung und Pausen für Seitenfolge/Lauftext.
- [ ] **EDT-06 · P1** Auswahl eines Zeichens, Worts oder Abschnitts, Farbwahl **je Zeichen** möglich.
- [ ] **EDT-07 · P1** Auswahl eines Zeichens, Worts oder Abschnitts, **Schriftart je Zeichen** möglich.
- [ ] **EDT-08 · P1** Einstellbare Positionierung (links, mittig, rechts; bei statischer Seite präzise Koordinaten später prüfen).
- [ ] **EDT-09 · P1** Für Seiten keine automatische Textkürzung, Umbruch oder Größenänderung; Überlauf klar anzeigen.
- [ ] **EDT-10 · P1** Geschwindigkeit per Schieberegler beim Lauftext, zusätzlich tatsächliche BLE-Speed-Werte kalibrieren. **Regler/Befehl v0.1.2 vorhanden, Kalibrierung offen.**
- [ ] **EDT-11 · P1** Auf 40 Zeichen begrenzten Prototyp erweitern; realistische technische Grenzen messen.
- [ ] **EDT-12 · P2** Freie Textblöcke oder Seiten in Programmen mischen, ohne die Inhalte zu duplizieren.
- [ ] **EDT-13 · P2** Sonderzeichen, Herz/Emojis und Kombination mit eigenen Grafiken.
- [ ] **EDT-14 · P3** Mehr Gestaltungsmöglichkeiten (z. B. Farbwechsel/Verläufe) nur nach Prüfung der tatsächlichen 7-Farben-Hardware.

## E · Schriftbibliothek

- [x] **FNT-01 · P0** Engschrift als 5×7-Matrix (vertikal verdoppelt) mit großen Buchstaben etabliert und real getestet; Kleinbuchstaben seit v0.1.2 vorhanden, gestalterisch noch fehlerhaft.
- [ ] **FNT-02 · P1** Engschrift: **echte Kleinbuchstaben**, Umlaute und Zeichensatz vervollständigen. **v0.1.2 implementiert und einzelne Tests am echten Gerät; Qualitätsmängel bei g/p/q/y und Minischrift-Kleinbuchstaben, Sonderzeichen weiter testen.**
- [ ] **FNT-03 · P1** **Normal** aus Referenzaufnahmen jedes Originalzeichens rekonstruieren (separater Originalanzeigen-Chat).
- [ ] **FNT-04 · P1** **Bold** aus eigenen Originalreferenzen rekonstruieren (separat von Normal).
- [ ] **FNT-05 · P1** Hersteller-Unregelmäßigkeiten sammeln und einzeln über Übernahme oder Korrektur entscheiden; Originalreferenz behalten.
- [ ] **FNT-06 · P1** **Mini** als eigener kleiner Font: zweizeilige Großbuchstabenvariante hardwarebestätigt; **zentrierte einzeilige Mini** und automatische Versalien noch offen. Keine Originalvorlage behaupten.
- [x] **FNT-07 · P1** Zweizeilige Großbuchstaben in 16 Pixeln real getestet (23.10.2026); aktuelle Umsetzung y=0–6 und y=8–14 mit einer unbeleuchteten Trennreihe, ohne daraus ein Pflichtlayout für andere Schriften abzuleiten.
- [ ] **FNT-08 · P1** Gemeinsame Glyphentabelle in C++ für Controller und Browser (`GET /api/font`) seit v0.1.2 **implementiert**; bei neuen Zeichen auf identische Darstellung prüfen und weitere Schriften konsistent einbinden.
- [ ] **FNT-09 · P2** Anzeigebeispiele/Regressionstests für alle Zeichen und Schriften.

## F · Bibliothek, Favoriten, Automatisierung

- [ ] **LIB-01 · P2** Gespeicherte Texte/Seiten/Animationen als Bibliothek; umbenennen, bearbeiten, löschen.
- [ ] **LIB-02 · P2** Thematische Ordner/Tags/Kategorien, Suche und Favoriten.
- [ ] **LIB-03 · P2** **Acht Schnellzugriffe** auf Startseite frei belegen.
- [ ] **LIB-04 · P2** Playlist/Programm mit mehreren Seiten/Einträgen, Reihenfolge, Dauer, Wiederholung.
- [ ] **LIB-05 · P2** Programmrotation automatisch, optional zufällig.
- [ ] **LIB-06 · P2** Sofort-Nachricht anzeigen und danach ggf. zum Programm zurückkehren.
- [ ] **LIB-07 · P2** Programme/Profile für unterschiedliche Festival-Situationen.
- [ ] **LIB-08 · P2** Export/Import von Vorlagen und Programmen zum Sichern/Teilen.
- [ ] **LIB-09 · P2** Geräteinhalt nicht beim Controller-Boot ungefragt überschreiben; nur bewusst aktivierte Automatik.
- [ ] **LIB-10 · P3** Drag-and-drop-Sortierung, Zeitplan/Rotation nach Tageszeit prüfen (Zeitquelle ohne Internet klären).

## G · Spezialprogramme

- [ ] **SPC-01 · P2** Countdown mit Start/Pause/Reset, gewünschtem Ziel und eigener Tafelanzeige.
- [ ] **SPC-02 · P2** Stoppuhr mit Start/Pause/Reset.
- [ ] **SPC-03 · P2** Manuelles **Scoreboard** mit zwei oder mehr Seiten/Punktständen, z. B. ❤️/💋; nicht zwingend dreistellig.
- [ ] **SPC-04 · P2** Weiß-/Rot-Lichtmodus mit Schnellbedienung.
- [ ] **SPC-05 · P3** Grafischer Pixel-Editor und Import von Bildern/Animationen.
- [ ] **SPC-06 · P3** Musikmodus/visuelle Effekte der Original-App untersuchen und ggf. verbessern.
- [ ] **SPC-07 · P3** Technische Strategie für Countdown/Stoppuhr: Firmware der Tafel vs. periodischer BLE-Neu-Upload.
- [ ] **SPC-08 · P3** Animationen, Pixelgrafiken und andere Dateiformate auf realen Flashbedarf und BLE-Übertragungszeit prüfen.

## H · App-Oberfläche und mobile Bedienung

- [x] **UI-01 · P0** Erste dunkle, eigenständige Oberfläche mit LED-Farben auf iPhone erreichbar.
- [x] **UI-02 · P0** 7 Farbtasten ohne unerwünschte zweite Reihe darstellen. **v0.1.1 auf echter Hardware bestätigt; Regression bei neuen Versionen bleibt sinnvoll.**
- [x] **UI-03 · P0** `100 %` neben Helligkeitsregler ohne Zeilenumbruch. **v0.1.1 auf echter Hardware bestätigt; Regression bei neuen Versionen bleibt sinnvoll.**
- [x] **UI-04 · P0** Buttons/Status außerhalb der überlagernden mobilen Browserleiste positionieren; Safe-Area testen. **v0.1.1 auf echter Hardware bestätigt; Regression bei neuen Versionen bleibt sinnvoll.**
- [ ] **UI-05 · P1** Navigationsstruktur Startseite, Player, Bibliothek, Programme, Editor, Banane/Licht, System/Diagnose.
- [ ] **UI-06 · P1** Bewusst an nostalgische CoolLED1248-App erinnern, deren Einschränkungen aber nicht übernehmen; **nicht** das SmallTV-Grau/Gelb.
- [ ] **UI-07 · P2** Touchoptimierung für markierte Textbereiche, Fonts, Farben, Vorlagen und Seitenübersicht.
- [ ] **UI-08 · P3** Optionale iOS-App, Apple-Watch-/Widget-Steuerung nur nach Nutzenabwägung; Browser ist die Basis.

## I · Qualität, Dokumentation, GitHub und Lizenzpflege

- [x] **DOC-01 · P0** Erste Firmware v0.1.0 unter eigenem Versionsnamen gesichert.
- [x] **DOC-02 · P0** Projekt-Themenspeicher, Roadmap, Änderungs- und Entscheidungslog angelegt (22.10.2026).
- [x] **DOC-03 · P0** Git eingerichtet, initial privates Repository unter `du13500/RavestickBoard-for-CoolLED1248` auf GitHub gesichert (22.10.2026). Umbenennung in `RavestickBoard` beschlossen (12.11.2026, ADR-2026-11-12-A); die Umbenennung auf GitHub machst du selbst.
- [ ] **DOC-04 · P1** README/Installationsanleitung und Changelog **bei jeder künftigen Version fortlaufend** aktualisieren; v0.2.0-Dokumente werden im aktuellen Audit nachgezogen.
- [ ] **DOC-05 · P1** Einheitliche Fehlermeldungen, Verhalten nach Stromausfall, Boot- und Dauerbetriebstests.
- [ ] **DOC-06 · P2** Originalanzeigen separat referenzieren, Normal/Bold und Hersteller-Eigenheiten dokumentieren.
- [x] **DOC-07 · P2** Initiale Codeherkunfts-/Lizenzprüfung durchgeführt und dokumentiert (23.10.2026), mit ausdrücklichen Prüfgrenzen; für neue Abhängigkeiten fortlaufend wiederholen.
- [x] **DOC-08 · P3** Entscheidung für bei Bedarf öffentliche Sichtbarkeit bei vorbehaltenen Rechten nach Lizenz-/Herkunftssichtung; Repository ist seit 23.10.2026 Public; am 24.10.2026 über GitHub bestätigt.
- [ ] **DOC-09 · P3** Mehrgerätefähigkeit und Verteilung an andere CoolLEDX-Besitzer testen, bevor allgemeine Kompatibilität behauptet wird.

## Themen, für die noch Entscheidungen/Versuche fehlen

- **Zeitquelle:** Countdown/Stoppuhr brauchen nur lokale Zeitmessung, geplante Uhrzeit-/Tageszeit-Programme eventuell eine externe Uhr oder Synchronisation vom Smartphone.
- **Bleiben Programme auf der Tafel?** Der letzte Anzeigeinhalt bleibt bei Stromverlust erhalten; mehrstufige ESP32-Programme sind noch nicht als tafelintern unterstützt nachgewiesen.
- **Helligkeit/Farbe vs. Vorschau:** Browserfarben entsprechen den 7 LED-Farben nur näherungsweise, reale Farberscheinung ist gesondert zu prüfen.
- **Schrift-/Pixelabmessungen:** Das Gerät meldet 64×16, trotz Produktname „CoolLED1248“; reale Punktgeometrie in Vorschau nachbilden.
- **Speicherbudget:** Große Animationen und viele Vorlagen benötigen Limits, Kompression und Diagnosewerte.
- **Reset und Logging:** Debugging ohne unkontrolliertes Flash-Schreiben, wichtige letzte Fehler ggf. gezielt persistent.

## Pflegebeispiel

Nach nachgewiesener Umsetzung einer Funktion: den passenden Eintrag (etwa `PRE-01`) abhaken und im `CHANGELOG` die aktuelle Version und einen echten Gerätetest festhalten. Bei einer Fehlfunktion neue ID oder Untereintrag aufnehmen und nicht stillschweigend vergessen.

## Aktualisierungen für v0.1.2

- [ ] **DIA-10 · P0** Diagnosebericht mit einem Tipp kopieren, einschließlich Safari-Fallback; v0.1.2 intern browsergetestet, iPhone offen.
- [ ] **UI-12 · P0** Deutsche UI-Texte mit Ä/Ö/Ü/ä/ö/ü/ß, keine ASCII-Ersatzformen; Code seit v0.1.2 umgesetzt, Browser-Regression offen.
- [ ] **BLE-13 · P1** Konkurrierende Original-App-Verbindung: 10-s-Timeout und sinnvolle Meldung unter Last real prüfen.

## Aktueller Blockeditor (v0.2.0 Korrektur 1, am 23.10.2026 hardwaregetestet)
- [x] Separater Reiter „Blockanzeige“ (eigene Seiten statt Textabschneiden).
- [x] Seiten hinzufügen, duplizieren, löschen und verschieben vom Nutzer bestätigt; **Grenzfall genau 12 Seiten** separat prüfen.
- [x] Individueller Text, Farben pro Zeile und Anzeigezeit vom Nutzer bestätigt; **Ausrichtungsvarianten** noch gesondert prüfen.
- [x] **Zwei kleine Zeilen** auf echter 64×16-LED-Matrix geprüft; **große einzeilige Darstellung** in der systematischen 14-Punkte-Tabelle unbewertet.
- [x] Speichern im ESP32-NVS, keine automatische Wiedergabe beim Booten.
- [x] Erste BLE-Wiedergabe von Einzelseiten und experimentelle **Seitenrotation**; das ist **noch keine Programm-Playlist**.
- [ ] Vorschau mit Wiedergabe 1× / 2× / 4× (kein 8×) **implementiert**; Bedienablauf auf dem iPhone gesondert testen.
- [x] ESP32-Kompilierung nach Korrektur 1, Zwei-Zeilen-Übertragung und automatische Seitenrotation praktisch bestätigt (23.10.2026); bekannter Mangel: Prozentanzeige zwischen Uploads.
- [ ] Feste Engschrift g/p/q/y: x-Höhe angleichen, unterste Pixelzeile für Unterlängen.
- [ ] Die Großumlaute Ä/Ö/Ü mit vorhandenen Normal-/Bold-Originalreferenzen überarbeiten.
- [ ] Live-BLE-Helligkeit und -Geschwindigkeit wie Original-App mit Feinskalierung nahe 80.
- [ ] Individuelle Textfarben und Schriftarten **pro Buchstabe**, gemischte Fonts pro Seite.
- [ ] Frei positionierbare Blöcke, Grafiken, eigene Animationen und Seitenübergänge.
- [ ] Native Mehrseiten-Wiedergabe der Herstellerhardware untersuchen.


## 23.10.2026 · Praxistest v0.2.0, Bibliothek und Architektur (Ergänzung, nicht die historischen Einträge überschreibend)

**Bestätigter Nutzer-Test:** 13/14 ursprüngliche Testpunkte mit „ja“; einzeilige Schrift hat stattdessen einen Erweiterungswunsch. ESP32-Start, iPhone-Oberfläche, Seiten hinzufügen/duplizieren/verschieben, Farben pro Zeile, zweizeilige Mini, Seitenwechsel, individuelle Anzeigedauer, NVS-Persistenz und wiederholte BLE-Übertragungen funktionieren. **Wichtig:** Der bestehende automatische Seitenplayer verursacht **bei jedem Wechsel eine tafelseitige Prozentanzeige**, weil jede Seite neu übertragen wird. Lauftext-Entwürfe gehen nach Browserneuladen verloren; gespeicherte Blockseiten bleiben erhalten.

- [ ] **BLK-01 · P1** **Drei Ebenen getrennt führen: Seite → Programm → Playlist.** Seite ist unabhängig gestaltbar. Ein Programm umfasst eine oder mehrere Seiten, die *idealerweise mit einem Upload* auf der Tafel autonom ablaufen. Die Playlist umfasst mehrere Programme, zwischen denen der ESP32 neu übertragen darf.
- [ ] **BLK-02 · P1** Prozentanzeige **innerhalb eines Programms vermeiden**: prüfen, ob der herstellereigene längere Blocktext oder die gespeicherte Animation `0x04` mehrere Seiten in einem Transfer tragen kann. Prozentanzeige bei tatsächlichem Programmwechsel innerhalb einer Playlist akzeptabel.
- [ ] **BLK-03 · P1** Individuelle Seitenanzeigezeiten sollen als Editorfunktion bestehen bleiben; bei boardnativen Beschränkungen wirkliche Unterstützung, Näherung oder klaren Hinweis unterscheiden. Nichts stillschweigend gleichschalten.
- [ ] **BLK-04 · P1** Aktuell funktionierenden BLE-Seitenplayer als **Grundlage der zukünftigen Playlist-Wiedergabe** erhalten, nicht ersatzlos löschen.
- [ ] **BLK-05 · P1** Eine eigenständige Seite niemals ungefragt an Pixelkante abschneiden, automatisch vergrößern/verkleinern oder auf Folgeseite verschieben. Überlauf sichtbar markieren; Assistenzfunktion zum Aufteilen höchstens optional.
- [ ] **BLK-06 · P2** Programmweites Verhalten (Wiederholung, gemeinsames Tempo, manueller Seitenwechsel, Übertragung/Status) getrennt von einzelner Seitengestaltung modellieren.
- [ ] **FNT-10 · P1** Bestehende **zweizeilige Mini-Schrift beibehalten**: Großbuchstaben-Praxistest überzeugt (JOINT / ZIGARETTE in zwei Farben).
- [ ] **FNT-11 · P1** Mini-Ausgabe grundsätzlich **in Großbuchstaben** umsetzen; auch bei klein eingegebener Schrift. Deutsche Sonderzeichen erhalten (`ä→Ä`, `ö→Ö`, `ü→Ü`, `ß→ẞ` als **ein** Zeichen). Originaltext für den Editor nicht verändern.
- [ ] **FNT-12 · P1** Zusätzliche Darstellung **„Mini, eine Zeile“**, 7 Pixel Schrift, vertikal mittig wie große Einzelzeile.
- [ ] **FNT-13 · P1** `ß` / `ẞ` in Mini gezielt korrigieren: den im Nutzerbild vom 23.10.2026 **blau markierten Punkt der untersten Pixelreihe ausschalten**. Beide Codepoints getrennt vorhalten, Aussehen gleich oder nahezu gleich.
- [ ] **FNT-14 · P1** Engschrift-Kleinbuchstaben `g/p/q/y` an **gemeinsamer x-Höhe** ausrichten, Unterlängen nach unten in die bisher freigelassene letzte Pixelreihe führen. `Ä/Ö/Ü` mit Original-App-Fotos überprüfen. Auf die gesamte Grundlinie achten.
- [ ] **LIB-11 · P1** Unfertigen Lauftext-/Blockentwurf automatisch und sparsam sichern; nach Browserneuladen **Reiter, ausgewählten Entwurf, Seite und Bearbeitungszustand** wiederherstellen. Nicht bei jedem Tastendruck ins Flash schreiben.
- [ ] **LIB-12 · P1** Trennung **Entwurf / Bibliothek / aktives Programm**. Das Öffnen einer Seite im Browser darf keinen nicht gespeicherten aktuellen Tafelinhalts-Upload auslösen.
- [ ] **LIB-13 · P1** Bibliothek primär auf dem **ESP32 selbst** vorsehen, sodass mehrere Geräte (iPhone, Laptop) auf dieselben gespeicherten Programme zugreifen; **LittleFS** im eingebauten Flash evaluieren (aktuell 4 MB Flash, Partition `No OTA (2MB APP/2MB SPIFFS)`). Begrenzungen/Flashverschleiß messen.
- [ ] **LIB-14 · P1** Programme als versionierte strukturierte Dateien (z. B. JSON) speichern, mit eindeutigen IDs, Namen, Formatierungen, Reihenfolge; öffnen, bearbeiten, duplizieren, umbenennen, löschen, favorisieren.
- [ ] **LIB-15 · P1** Export/Import und Backup der gesamten Bibliothek; **ESP32 darf nicht einzige Kopie** sein.
- [ ] **LIB-16 · P3** microSD über SPI am ESP32-C3 optional möglich (GPIO/3,3 V/Modul-Kompatibilität prüfen); **vorerst nicht nötig** für einfache Text-/Seitenprogramme, später für große Animationsmengen prüfen.
- [ ] **BLE-14 · P1** Bestehende Anzeigeninhalte ohne Neu-Upload steuern: `0x08` Helligkeit, `0x07` Tempo, `0x06` Anzeigemodus; **live während Schiebereglerbewegung**, letzte Werte bevorzugen, veraltete Werte verwerfen.
- [ ] **BLE-15 · P1** Für Live-Regler BLE-Session kurz halten, nach Idle gezielt lösen, damit Original-App wieder verbinden kann. Verbindungskonflikte, Rückmeldung und Timeout messen.
- [ ] **BLE-16 · P1** Modi der Original-App (Block, links, rechts, Laser, Schneefall usw.) per Steuerbefehl getrennt vom Inhalt testen. Moduscodes einzeln verifizieren, nicht erraten. Geschwindigkeits-Skala mit Original-App-Wert ~80 experimentell abgleichen.
- [ ] **QA-01 · P0** **Jeder neuen Firmwareversion und jedem Korrekturpaket eine kompakte, direkt im Chat kopierbare Testtabelle** (`Nr.`, `Bereich`, `Testpunkt`, `Ergebnis`, `Bemerkungen`) beigeben. Letzte zwei Spalten **leer**, keine Testtabelle als zusätzliche Download-Datei. Funktionstests + Regression.

## Zukunft: Hardware-Animationen und Quellenkontrolle

- [ ] **ANM-01 · P1** Separaten CoolLEDX-Opcode `0x04` auf der eigenen Tafel erproben. *In 0.6.0.0 gebaut* als Animationstest in den Einstellungen; Hardwaretest offen. Nur real bestätigte Ergebnisse in die Firmware übernehmen.
- [ ] **ANM-02 · P1** Frame-Limit, Zeitsteuerung, Wiederholung, Dateiformat, ACK und reales Anzeigeverhalten messen. Nie aus BLE-Quittungen auf sichtbaren Erfolg schließen. *Werkzeug in 0.6.0.0 vorhanden.*
- [x] **ANM-03 · P1** *(in 0.6.1.0 gebaut, Compile und Hardwaretest offen)* GIF-Import, Farbkonvertierung auf sieben LED-Farben, browserseitige Vorberechnung und Animationsvorschau; geplant für 0.6.1.0 (siehe `ROADMAP.md`, Abschnitt „Animationen – Plan“).
- [ ] **ANM-04 · P2** Native Animation `0x04`, Effektmodus `0x06` und Controller-gesteuerte Programme voneinander trennen. Entschieden am 3.11.2026: Animationen sind ein eigener Bereich.
- [x] **ANM-05 · P1** *(in 0.6.1.0 gebaut, Hardwaretest offen)* Import: GIF (im Browser zerlegen, auf 64×16 zuschneiden/skalieren, auf sieben LED-Farben reduzieren), Bildstreifen, Text-Raster mit Buchstaben `.RGBCMYW` (Excel-Weg), Anpassungswerkzeuge (Frames wählen/entfernen, Tempo, Vorschau). Ablage als Dateien auf LittleFS, je höchstens 30 KB. Geplant 0.6.1.0.
- [ ] **ANM-06 · P1** Zeichen-Editor für Animationen: Stift (Zeigerereignisse für iPad mit Apple Pencil), Frames, Füllen, Linie, Rechteck, Pipette, Rückgängig, eigenes Zoomen/Verschieben, Bildstreifen. Muss auch vollständiges Erstellen tragen. Geplant 0.6.2.0. *Anforderungen gesammelt am 4.11.2026 (noch nicht begonnen):* Kern 0.6.2.0: Bildleiste (hinzufügen, kopieren, löschen; neues Frame = Kopie des vorigen), Stift, Radierer, Füllen, Leeren, Auswahl mit Verschieben und Drehen, Zoom, Rückgängig/Wiederherstellen, Finger- und Pencil-Eingabe über Zeigerereignisse, vorhandene Animation öffnen. Komfort 0.6.3.0 (ANM-07): Auswahl kopieren/einfügen, Spiegeln, Linie/Rechteck/Kreis, Pipette, Zwiebelschicht, Textwerkzeug mit eigenen Schriften und Symbolen. Lucide-Symbole, eigene Linie, übliche Farbreihenfolge. Speichern-Dialog fragt das Ziel (Animation; Block nicht möglich) und die Zeit je Frame; ein Einzelbild = zwei gleiche Frames (ungetestet). Als eigenes Modul nach dem Muster `RbAnim` (Review N11).
- [ ] **ANM-07 · P2** Komfort: Auswahl verschieben, Spiegeln, Zwiebelschicht, lokale Ablage im Browser. Geplant 0.6.3.0.
- [ ] **ANM-09 · P3** Flackertrick (aus Adams Mail): ein Bild mit mehr wahrgenommenen Farben durch sehr kurze Frames, bei ihm etwa 8 ms, damit die Frames ohne sichtbares Flimmern verschmelzen; er erzeugt sie bisher in Python. Im ESP wäre es mit vorberechneten Frames denkbar. Erst nach dem Hardwaretest (B3 enthält einen 8-ms-Lauf) und nur als Idee. *4.11.2026:* Der Hardwaretest von 0.6.1.2 zeigt GIFs mit mittelmäßiger Bildqualität (sieben Farben, 64 × 16); der Trick würde genau dort ansetzen, bleibt aber Idee.
- [ ] **ANM-10 · P2** Upload beschleunigen: Adam braucht für 79 Frames rund 55 s, vor allem wegen des Wartens auf die Bestätigung jedes Chunks. Messen (Test C1), dann die feste Pause pro Paket durch ein Warten auf die Antwort ersetzen. Nach Adam gibt es außerdem einen Visualisierungs-/Musik-Opcode, der schneller hochladen soll (nur Balken, vermutlich uninteressant).
- [ ] **ANM-11 · P3** Seitenprogramm als Animation (mehrere Seiten einmal hochladen, Standzeiten durch wiederholte Frames, z. B. 2 s und 3 s mit 1000 ms Frame und 2× bzw. 3× wiederholt): vermeidet die Prozentanzeige beim Wechsel. Berührt die Entscheidung „Animation als eigener Bereich“; erst nach dem Test und der Import-Stufe entscheiden. *4.11.2026:* Wiederholte Frames für Standzeiten sind auch der Weg für Einzelbilder im Zeichner (zwei gleiche Frames) und die Grundlage für ANM-20.
- [ ] **ANM-12 · P3** *Zukunftsmusik, nicht scrappen:* Die Testbilder aus dem Animationstest (Nummern, Vollbildfarbe mit Nummer, Balken) sind für Zähler und eine Uhrzeit-Anzeige denkbar (Nutzer, 3.11.2026: „könnte gegebenenfalls für die Counter nutzbar sein. Oder eine Uhrzeit-Funktion“). Deshalb bleiben `rb60NumberPixel` und die Ziffernreihen sowie der Animationstest erhalten. Voraussetzung wäre eine Zeitquelle (siehe unten „Zeitquelle“) und, weil die Tafel nur Frames abspielt, eine Folge vorberechneter Bilder.
- [x] **ANM-13 · P2** *(in 0.6.1.2 gebaut, Hardwaretest offen)* Animationen als Kurzwahl: Quelle „Animationen“ im Kurzwahl-Dialog, Kachel sendet die gespeicherte Animation, bei fehlender oder beschädigter Animation „Animation fehlt“ (sendet nichts); *0.6.1.3* leerte beim Löschen die zugehörigen Kurzwahlen, *seit 0.6.1.4* bleiben sie unberührt und freie Nummern berücksichtigen sie (ADR-2026-11-04-J). Offen bleibt, ob Animationen ins Backup sollen (derzeit nicht).
- [x] **ANM-15 · P2** *(in 0.6.1.2 gebaut, Hardwaretest offen)* Ausschnitt-Rahmen 4 : 1 auf dem Quellbild statt Schiebereglern (Wunsch 3.11.2026). Möglich später: Rahmen auch drehbar? Mehrere Rahmen je Bild (Kamerafahrt über ein großes Bild als Animation)? Bisher nicht gewünscht.
- [x] **ANM-18 · P1** *(in 0.6.1.2 gebaut, Hardwaretest offen)* Bestehende Animation bearbeiten: Zeit je Bild, Bildbereich, Schrittweite, Hin und Zurück, Name; Speichern überschreibt unter derselben Nummer, Kopie möglich. Nicht möglich ohne das Original: Ausschnitt, Farbumsetzung. Einzelne Bilder löschen/umsortieren und malen folgen mit dem Zeichen-Editor (ANM-06, 0.6.2.0).
- [x] **ANM-16 · P2** *(in 0.6.1.2 gebaut, Hardwaretest offen)* „Nur senden“: Animation ohne Speichern an die Tafel (temporäre Datei, danach gelöscht).
- [x] **ANM-17 · P3** *(in 0.6.1.2)* Symbol `image-play` für Animationen in Menü und Kurzwahl-Quellenwahl (Wunsch 3.11.2026); Duplizieren in der Animationsliste entfällt (Wunsch 3.11.2026), die Firmware-Route `/api/anim/duplicate` ist seit 0.6.1.3 entfernt.
- [ ] **ANM-19 · P3** *Vorschlag, nicht entschieden (4.11.2026):* „Bildblock“: ein im Zeichner gemaltes Einzelbild als Blockseite speichern (Block ist als Ziel der Animation nicht möglich, ein Bild als Seite wäre ein eigener Weg). Erst nach 0.6.2.0 überlegen.
- [ ] **ANM-20 · P2** *Vorschlag (4.11.2026):* „Zeit je Frame“ skaliert automatisch mit, wenn Schrittweite oder „Auf 79 verteilen“ Bilder auslässt, damit die Abspielgeschwindigkeit ungefähr gleich bleibt (Nutzer kann übersteuern).
- [ ] **ANM-21 · P3** *Vorschlag (4.11.2026):* Hinweise in der Importansicht, z. B. „GIF wiederholt sich nach 60 Bildern – nur einen Durchlauf nehmen?“, wenn sich der Bildinhalt nach n Bildern wiederholt.
- [ ] **ANM-22 · P2** *Beobachtung aus dem Hardwaretest 0.6.1.3 (4.11.2026):* `GET /api/anim/list` streamt bei 40 Animationen rund 24 KB; in einem Export sank das System-Minimum während dieser Anfrage von 7.400 auf 3.920 Byte. Der Abruf in Teilen (0.6.1.4) behebt das für `/api/anim/get`, nicht für die Liste. Messen (HTTP-Spur, „Worst Cases“); mögliche Maßnahmen: Liste in Seiten, Heap-Schutz wie beim Abruf, Vorschaubilder einzeln nachladen. *Stand 0.6.1.5:* Die Liste ist jetzt durch den Heap-Schutz (503 unter 20.000 Byte) abgesichert; eine Aufteilung in Seiten bleibt offen, falls der Test es nahelegt.
- [ ] **ANM-23 · P3** *Zurückgestellt (4.11.2026):* J3 „Als neue Animation speichern“ aus dem Testplan 0.6.1.3: Der Nutzer will erst nachsehen; in der Bearbeitungsansicht gibt es „Als Kopie speichern“. Kein Handlungsbedarf, bis er sich meldet.
- [ ] **ANM-24 · P2** *Idee aus dem Hardwaretest 0.6.1.3 (Zusatzzeile Z1, 4.11.2026):* Ambiente (Vollbild in einer Farbe) läuft als Lauftext; deshalb wirken die Tasten zum Erzwingen des Anzeigeverhaltens (und, wie du schreibst, Laser u. ä.) darauf. Prüfen, ob Ambiente künftig technisch als Animation übertragen werden kann, damit dieses Verhalten nicht erzwungen werden kann. *Zu klären, noch nicht geprüft:* (1) Das Dateiformat verlangt mindestens 2 Bilder (Kopf 2–79); „1 Frame“ hieße zwei gleiche Bilder; ob die Tafel auch ein einzelnes Bild als `0x04` annimmt, ist ungetestet. (2) Das Verhalten der Tafel nach dem Ausschalten (Animation bleibt, 0.6.0.2) wäre dann auch das der Ambiente. (3) Farben: Animationen kennen sieben LED-Farben; die heutigen Ambiente-Farben gegen diese Liste prüfen. (4) Tempo-Regler und Anzeige-Tasten wären dann wie bei Animationen gesperrt (Anzeige an/aus bleibt). (5) Helligkeit bei Animationen ist noch offen (ANM-14). Nichts gebaut.
- [ ] **ANM-14 · P2** Helligkeit bei Animationen: Wirkt `0x08` nach einer Animation? Ungeprüft (der Test 0.6.0.2 hat das nicht beantwortet); Tempo-Regler ist bei Animationen gesperrt (0.6.1.0).
- [ ] **ANM-08 · P2** Offene Fragen aus dem Hardwaretest (Stand 0.6.0.2 beantwortet: Persistenz nach Ausschalten = ja; Text ersetzt Animation sauber = ja; `0x06` danach = ohne Wirkung; 1–8 ms = flüssig): bleibt die Animation nach dem Ausschalten, Zusammenspiel mit `0x06` und mit einem späteren Text-Upload, Übertragungsdauer für 30 KB, Flashbedarf je Datei, Platz der LittleFS-Partition.
- [ ] **SYM-WIDE · P2** Frei gestaltbare Symbole mit 16 Pixel Höhe und variabler Breite (z. B. 40×16 Flugzeug) im Renderer und in der Vorschau ermöglichen; 16×16-Originalsymbole bleiben erhalten.
- [ ] **LIC-04 · P1** Bei tatsächlicher Übernahme fremder MIT- oder Apache-lizenzierter Bestandteile Lizenztexte und Urheberhinweise beibehalten; nur technische Protokollrecherche erfordert keine Codeübernahme.

## Hardwaretest 0.6.1.3 – Befunde und Vormerkungen (4.11.2026)

Ergebnis: 54 Schritte in Ordnung, 1 nicht in Ordnung, 5 nicht getestet, 18 offen. Behandelt in 0.6.1.4: Heap-Einbruch beim Abruf (B7, Wächter-Neustart `anim_get`), J4 (Nummernvergabe), Sperre der Anzeige-Tasten. Vorgemerkt:

- **SYS-14 · P2** *Vorschlag, nicht beschlossen:* „Werkseinstellungen / gezielt löschen“: Alle Animationen löschen, Bibliothek leeren, Kurzwahlen leeren, kompletter Werkszustand; jeweils mit Rückfrage und Hinweis auf ein vorheriges Backup. Anlass: Es gibt bisher keinen Weg zurück in den Ausgangszustand (Frage des Nutzers zu J4). Kein Bau ohne ausdrückliches Go.
- **SYS-15 · P1** BLE-Hänger: `ble_connect` und `ble_regNotify` führten im Test dreimal zum Wächter-Neustart (zusätzlich zu `anim_get`). Zusammenhang mit niedrigem Heap möglich (BLE-Verbindungsaufbau senkt das System-Minimum auf etwa 12.568 Byte), unbewiesen. Nach dem Test von 0.6.1.4 prüfen, ob die Hänger mit mehr freiem Heap seltener werden; sonst Zeitlimit-Umbau der BLE-Aufrufe erwägen.
- **WEB-A2 · P3** Der erste Aufruf der Startseite `/` dauerte bis zu 2,5 s (HTTP-Spur: 2.516 ms bei Heap 16.796 Byte). Gzip-Auslieferung von 90 KB über das Soft-AP; messen, ob Größe oder Heap die Ursache ist.
- Weitere Anmerkungen des Nutzers zu D3, E2 und G6 stehen im ausgefüllten Excel; soweit sie noch zutreffen, beim Hardwaretest 0.6.1.4 erneut prüfen.

## Hardwaretest 0.6.1.4 – Befunde und Vormerkungen (12.11.2026)

Ergebnis: 70 Schritte in Ordnung, 13 nicht getestet, 9 ohne Eintrag. Behandelt in 0.6.1.5: Heap beim Abruf (System-Minimum 400 Byte, Wächter-Neustart in `anim_get`), weiße Seite auf dem zweiten Gerät (D9), Modus nach Animation (H2, J14), fehlende Meldung bei Ablehnung (D10), Optik des gesperrten Tempo-Reglers (A4, D5), Weichzeichnung im Ausschnitt-Rahmen (F1). Dazu die Wünsche vom 12.11.2026 (WLAN-Name, Rückwärts, Raster leeren, Sortieren, Mehrfachauswahl, Laptop-Ansicht). Vorgemerkt:

- **SYS-16 · P2** *Entscheidung offen:* NimBLE statt Bluedroid prüfen. Bluedroid belegt beim Start rund 73 KB Heap (190 → 118 KB); NimBLE braucht deutlich weniger. Das wäre der größte Hebel gegen den knappen Heap, ist aber ein Umbau der BLE-Schicht (andere Bibliothek, alle BLE-Aufrufe, Vor-Scan, Tafelverwaltung) und braucht einen eigenen Hardwaretest. Erst entscheiden, wenn 0.6.1.5 gemessen ist.
- **SYS-17 · P3** Zugriff ohne WLAN-Wechsel am Laptop (Frage vom 12.11.2026): zweiter WLAN-Stick am Laptop, Station-Modus des ESP32 im Heimnetz (eigener Modus mit Zugangsdaten) oder Web Serial über USB (nur Chrome/Edge, eigene Seite). Nichts entschieden.
- **[umgesetzt in 0.6.1.8, Compile und Hardware offen] WEB-14 · P3** Bibliotheks-Vorschau am Laptop: Liste links, rechts Vorschau mit Name, Art, Farbe, Kurzwahl (Entwurf vom 12.11.2026 hat gefallen); eigener Schritt, weil neue Funktion statt Layout.
- **UI-15 · P3** *Optional:* Kontrast leicht anheben (Rahmen der Kacheln, kleine Grautexte). Am echten Bildschirm war die Lesbarkeit besser als im Menü-Screenshot vermutet; nur bei Bedarf.
- **ANM-25 · P2** Frames durch Verschieben erzeugen (Idee vom 9.11.2026, für den Zeichen-Editor): Bereich oder Streifen pro Frame um n Pixel verschieben (oben, unten, seitlich), mit Umlauf; mehrere Streifen mit eigener Geschwindigkeit (z. B. Slot-Walzen). Entstanden aus dem Zeichnen von „Slots“ in Excel.
- Weiter offen: SYS-14, SYS-15 (BLE-Hänger), WEB-A2, ANM-23 (J3).

## Stand 0.7.0 (21.11.2026) – was gebaut ist und was offen bleibt

- **Gebaut (Compile und Hardware offen):** WLAN-Puffer mit Umschalter (Ursache der Speichereinbrüche aus dem Test von 0.6.1.11), Senden während Programm (D2), Import ohne Doppelte (F3), Design-Tokens und Typografie (Punkt 7), Quelltext ohne Versionsmarken, Export-Auswahl (F1), Kurzbefehle iPhone/Android mit festen Routen, WPA2/WPA3 wählbar, Audit-Reste (Dialoge mit Escape und Fokus, echte Sperre, Ladehinweis Kurzwahl, verlassener Upload, sicheres Umbenennen, Upload von zwei Geräten, Symbole gegen Lucide), Kleinkram aus dem Test (Umlaute, Dateinamen, Standardpasswort im Klartext, Play/Stop, DVD 5 Pixel, Importfortschritt).
- **Offen:** Hardwaretest 0.7.0 (Speichervergleich begrenzt/Standard mit 1 und 2 Geräten); FRC-Orange (Test von Felix steht aus, danach Ambiente-Mischfarben); ältere englische Kommentare übersetzen; Standardpasswort pro Gerät; echte Bluetooth-Adresse aus dem aktuellen Stand der Git-Geschichte (Felix prüft GitHub); gemeinsamer Editorentwurf zweier Geräte (Review F-043) vor dem Zeichen-Editor.
- **Als Nächstes (Vorschlag, nicht bestätigt):** 0.8.0 Zeichen-Editor Frame für Frame (ANM-06), 0.9.0 Schriftimport BDF, danach Mehrsprachigkeit DE/EN.

## Stand 0.6.1.11 (17.11.2026) – was gebaut ist und was offen bleibt

- **Gebaut (Compile und Hardware offen):** Stabilität (gebündelte Antworten, Seitenband nur bei Bedarf, Heap-Schutz mit Blockprüfung, Startpuffer der Bibliothek nur beim Start, keine doppelten Listenabrufe), Korrekturen aus den Reviews (Adressart nach dem Vor-Scan, Programmstopp bei Bibliothekstext und Seitenversand, Markierung erst nach Erfolg, Abbruch bei abgelehnter Anmeldung, Textgrenze, Live-Wert, Standbild-Modus, GIF-Teilbild, Timer nur im Editor, tote Handler), Animationen im JSON-Backup (Format 3), WLAN-Passwort mit BOOT-Taste, Play-Taste (Idee 15.11.), Äffchen ohne Nasenlöcher, DVD-Logo im Repository plus zwei Varianten (Ecke unten rechts, ohne Ecke; `assets/animationen/`), „Seite duplizieren“ dahinter, Abbruchtext je Auftragsart, Blocktexte aus der Bibliothek mit Nummer (E7), Diagnosezeilen, Freigabe-Schalter `RB_RELEASE`, Werkzeuge finden den neuesten Firmware-Ordner.
- **Entschieden (Felix 16.11.):** SSID bleibt; BOOT-Taste als Reset; Animationen ins Backup; ein Gerät ist der Normalfall (Messkriterium in der Roadmap); Design: kein Zoom, keine 44-px-Flächen, Eingaberand `#66748a`, gleiche Funktion = gleiche Farbe (beide Grüntöne `#3ddc97`, Gelb vereinheitlichen), Tokenmigration mit Typografie im nächsten Build; Themes (Farben wählbar) als Idee danach.
- **Offen:** Hardwaretest 0.6.1.11; Vereinheitlichung der Oberfläche; gemeinsamer Editorentwurf zweier Geräte (Review F-043, vor dem Zeichen-Editor 0.6.2.0 zu entscheiden); ACK-Zuordnung je Paket erst messen (Review F-007); Bibliotheksliste bei 100+ Einträgen messen (bei 43 schon 1,4 bis 1,75 s); Upload-Besitz bei zwei Geräten (Review F-003/F-032); Umbenennen von Animationen schreibt den Kopf an Ort und Stelle (Review ChatGPT F-015); zweite Tafel (C7); SYS-15; Herkunft einer unbekannten WLAN-Station im Log von 0.6.1.10.

## Stand 0.6.1.9 (14.11.2026) – was gebaut ist und was offen bleibt

- **Gebaut (Compile und Hardware offen):** schlanke Animationsliste mit Vorschau-Route und Zwischenspeicher (Stabilität), Markierung nach abgebrochener Übertragung gelöscht, MAC-Endungen in der Diagnose, ANM-26 neu gefasst (Raster = Schnellmenü, Liste = Editor mit Import, Sperre beim Laden), UI-16 „auf der Tafel“ als Punkt mit Flugzeug, Texteditor-Sperren bei leerem Feld und aufgeräumte Hinweise, Symbole (Heißluftballon, Äffchen, Schwein, „Schneeflocke weiß“, Reiter „Alle Symbole“, weicher Verlauf der Reiterzeile), WEB-14 Stufenknopf, Ambiente am Computer einspaltig.
- **Verworfen:** „Umkehren“ (Textstil U+009E) – auf Wunsch von Felix im Hardwaretest von 0.6.1.8 komplett entfernt; U+009E bleibt nur als still ignorierte Marke.
- **Offen:** Ursache der zwei WLAN-Clients bei einem Gerät (Endungen in der Diagnose auswerten); ob die Markierung „auf der Tafel“ in der Bibliothek bei Blocktexten, die ein Programm spielt, erscheint (nicht reproduzierbar); Rückmeldung zur DVD-Logo-Animation (danach als `assets/animationen/dvd_logo.txt` aufnehmen); SYS-15 (Bluetooth-Hänger); ob `/api/library` (etwa 1,7 s) ähnlich geschlankt werden muss (erst nach dem Hardwaretest messen).

## Stand 0.6.1.8 (14.11.2026) – was gebaut ist und was offen bleibt

- **Gebaut (Compile und Hardware offen):** UI-16 „auf der Tafel“, UI-18 Import-Seite, UI-19 Symbol-Menü, ANM-26 Animations-Raster, WEB-14 Bibliotheks-Vorschau, SYM (85 eigene Symbole, Färbekanäle, Flaggen 16 × 12), „Umkehren“ (Textstil U+009E), aus dem Test von 0.6.1.7: A4, C1/Z3, C4 (nur Hinweis), Z4, Z5, Z1/Z2 (Vermutung), D4.
- **Offen von Felix (in der Test-Excel zu bewerten):** Regeln beim Farbwechsel mit Symbolen (Frage „Symbole mitfärben?“, Symbole verbrauchen ohne Mitfärben keinen Farbschritt), blauer Rand der gelben Warnung (Nr. 7), Kategorien (Nase → Liebe, UFO/Alien → Fahrzeuge & Weltall, Banane → Essen, Musiknote/Ecke/Pokal → Festival, Telefon → Hinweise), Sperre des Umkehren-Schalters bei Text mit Symbolen oder Zeichen-Gestaltung (Vorschlag von Claude, unbestätigt), Hinweis oder Helligkeitsbegrenzung bei voller weißer Fläche (Strom und Wärme).
- **Grenzen:** C4 (Handy hängt nach dem Wächter-Neustart an einer veralteten WLAN-Verbindung) ist im Code nicht lösbar, nur durch den Hinweis abgemildert. Z1/Z2 wurden nach dem Befundtext angegangen, die Screenshots lagen nicht vor. Z5: vermutete Ursache ist eine einzelne fehlgeschlagene Abfrage.
- **Später (aus der Rückmeldung vom 14.11.2026):** DVD-Logo-Animation als echte Endlosschleife (≤ 79 Bilder, Schrittweite und Logogröße so wählen, dass die Bahn exakt schließt), als Text zum Einfügen; mögliche Neufassung der Schrift-Zeichen (164 Zeichen Normal/Fett sind der App nachgebaut), Klärung der Herkunft einzelner Bestands-Symbole (13 Trauben, 14 Banane warten auf Ersatz).

## Hardwaretest 0.6.1.6 – Befunde und Vormerkungen (12.11.2026 abends)

Stapel während der Übertragung klar ausreichend (vor 4.744, danach mindestens 4.472 Byte). Behandelt in 0.6.1.7: Rahmen auf dem echten iPhone (C1–C5, Z1), Hinweis zu lange und bei Dock-Befehlen (B1, B12), Backup-Signal (Z2), System-Minimum beim HTTP-Export (992 Byte), Neustart-Meldung (Wunsch nach dem Absturz), Icons, Code-Rest Belegen/Freigeben. Nicht nachstellbar: lange Namen (E1–E3), Dauer der großen Animation (B8, nicht im Log).

- **SYS-15 · P1 (Ergänzung 12.11.2026)** Wächter-Neustart nach etwa 65 Minuten in `ble_regNotify` (Auftrag 10, Animation senden). Tafel, ESP32 und Handy lagen nebeneinander (35 cm), keine Original-App offen. Kurz vorher fand die Tafelsuche die Tafel zweimal nicht (42/44 andere Geräte gehört); auch im ersten Log einmal „im Vor-Scan nicht gesehen“, 16 s später wieder da. Vermutung: Die Tafel hing noch an einer Verbindung (z. B. einer nicht sauber getrennten des ESP32) und kündigte sich deshalb nicht an; die Anmeldung für Benachrichtigungen (`registerForNotify`, wartet ohne Zeitlimit) blieb dann hängen. Nur notiert; Ideen: Diagnose-Spur (Zeit seit der letzten Trennung, wenn der Vor-Scan die Tafel nicht sieht), Anmeldung ohne Warten hinter einem Schalter, NimBLE (SYS-16). Seit 0.6.1.7 meldet die Oberfläche den Hänger und den Neustart.
- **PRG-10 · P2** Blocktexte in Programmen verketten (Wunsch D3). Erkenntnis aus den 40 Seiten: Die Tafel nimmt rund 79 Seiten, jede Seite kostet im ESP32 fest gut 100 Byte RAM; beim Verketten deshalb Blocktext für Blocktext nachladen statt alles in den RAM.
- **[umgesetzt in 0.6.1.8, Compile und Hardware offen] UI-18 · P1 (0.6.1.8, abgestimmt)** Import-Seite: drei gleichberechtigte Wege nebeneinander, je Icon und Text: „GIF importieren“ `image-up`, „Einzelbilder aus einem Bild“ `layout-grid`, „Text-Raster“ `file-spreadsheet` (Zusatz „(aus Excel)“ entfällt, nicht mehr aufklappbar „hineingequetscht“). Im Text-Raster: „Textdatei laden“ `file-up` nur klickbar bei leerem Feld, „Text-Raster übernehmen“ (statt „Aus Text übernehmen“) `check` nur klickbar mit Inhalt. Rahmen kleiner/größer `minimize-2`/`maximize-2` nur Icon. „Auf 79 Bilder verteilen“ nur Text, über „Name“ mit Abstand. Vorher Entwurf rendern.
- **[umgesetzt in 0.6.1.8, Compile und Hardware offen] UI-19 · P1 (0.6.1.8, abgestimmt)** Symbol-Menü: Fenster von unten (etwa 60 % Höhe; Eingabefeld und Vorschau bleiben sichtbar, mehrere Symbole hintereinander), Kopf mit Kreuz fest, schließen per Kreuz, Tipp darüber, nach unten wischen, Esc; feste Reiterreihe der Kategorien, optional „Zuletzt benutzt“ (je Gerät). Hinweistext „Unsere 16×16-Pixelgrafiken …“ entfällt; Titel nur „Symbol einfügen“ ohne Emojis (Designsprache: Lucide, keine Deko-Emojis; beim Bau die übrige Oberfläche danach durchsehen). Vorher Entwurf rendern.
- **DOC-20 · P3** Zum Release: in der README einen Abschnitt „Stand im Alltag“ (Geräte, zwei Geräte gleichzeitig, letzter Langtest) und das Abzeichen „hardware test pending“ ersetzen.

## Hardwaretest 0.6.1.5 – Befunde und Vormerkungen (12.11.2026)

Ergebnis: 44 Schritte in Ordnung, 1 nicht in Ordnung (B5), 9 nicht getestet, 9 „siehe Log“; 1:44 h, kein Neustart. Behandelt in 0.6.1.6: B5/F9 (keine Webantwort während einer Übertragung), D1 (Meldung ohne Umlaute), Vorschau im Editor auf dem iPhone SE („aus“, Ursache Schrift), Rahmen, kleine Displays, lange Namen, Blocktext-Editor, Kurzwahl-Dialog, Import-Benennung, Mülleimer, Kopie mit Namen, Beispiel-Animationen. F4 (Ausschnitt-Rahmen) hat begeistert.

- **[umgesetzt in 0.6.1.8, Compile und Hardware offen] ANM-26 · P1 (0.6.1.7, abgestimmt)** Animations-Übersicht als Raster: zwei Spalten am Handy, am Laptop so viele, wie passen; je Kachel das *erste Bild fest* (auch beim Antippen keine Bewegung; Bewegung nur in Liste und Bearbeiten), Name mit weichem Ausblenden, „Frames · Dauer“, Knöpfe **Senden** und **Stift** (öffnet den Bearbeiten-Dialog dieser Animation); oben „Import“ und **„Liste“** (die jetzige Ansicht für Sortieren, Umbenennen, Löschen, Mehrfachauswahl). Während einer Übertragung gesperrt wie alles andere. Entwurf gerendert am 12.11.2026.
- **[umgesetzt in 0.6.1.8, Compile und Hardware offen] UI-16 · P1 (0.6.1.7, abgestimmt)** Markierung **„auf der Tafel“** (grüner Rand und Schild) für den zuletzt gesendeten Inhalt in Animationen, Bibliothek, Programmen, Ambiente und Kurzwahl (dort die Taste, deren Ziel gerade läuft). Der ESP32 merkt sich Art und Nummer in einer kleinen Datei (übersteht einen Neustart) und meldet sie im Status. Regeln: ungespeicherter Text aus dem Editor → nichts markiert; Eintrag nach dem Senden bearbeitet oder gelöscht → Markierung weg; Tempo, Modus, Helligkeit ändern nichts; Tafelwechsel löscht die Markierung; bei Programmen das Programm markieren (technisch beim Bau prüfen).
- **[umgesetzt in 0.6.1.8, Compile und Hardware offen] WEB-14 · P2 (0.6.1.7)** Vorschau in der Bibliothek (Laptop und Handy; bei Lauftext mit Tempo-Regler), Programme gegebenenfalls später.
- **ANM-27 · P3** Standbild durch einen Rahmen laufen lassen; **ANM-28 · P3** Slots-Editor mit drei Symbolen aus der Symboltabelle (Ideen vom 12.11.2026, für den Zeichen-Editor).
- **UI-17 · P3** Prozentanzeige der Übertragung im Bedienfeld (Variante a vom 12.11.2026, bewusst nicht gebaut: mehr Statusabfragen während der Übertragung). Nachrüstbar, wenn der Stapel reicht.
- Weiter offen: SYS-14, SYS-15 (BLE-Hänger), SYS-16 (NimBLE, Entscheidung), SYS-17, WEB-A2, ANM-23 (J3), ANM-25, UI-15.

## Code-Review 4.11.2026 – Stand der Befunde (fortgeschrieben bis v0.6.1.6-dev)

Bericht: Code-Review von 0.6.1.2 (V1, M1–M5, N1–N14). Stand nach dem Aufräum-Build 0.6.1.3:

| Befund | Inhalt | Stand |
|---|---|---|
| V1 | `RB_TEST_HANG` auf 1 | bleibt in Entwicklungsbuilds; **Release-Checkliste:** auf 0 setzen, `test_build` prüft den ausgelieferten Stand |
| M1 | Lesefehler, keine Prüfsumme | erledigt in 0.6.1.3 (CRC-32, Abbruch) |
| M2 | ID-Wiederverwendung und Kurzwahl | 0.6.1.3: Kurzwahlen beim Löschen leeren (ADR-2026-11-04-A); **seit 0.6.1.4:** kleinste freie Nummer unter Berücksichtigung der Kurzwahlen, Löschen lässt sie unberührt (ADR-2026-11-04-J) |
| M3 | Ersetzen kann Original verlieren | erledigt in 0.6.1.3 (`.bak`); echtes LittleFS-`rename` im Hardwaretest beobachten |
| M4 | statischer RAM ≈ 37 KB | gemessen in 0.6.1.3: globale Variablen 79.452 Byte (24 %); kein Umbau |
| M5 | Stack unbekannt | Stapelwert in der Diagnose; gemessen in 0.6.1.3: kleinster freier Stapel 4.856 Byte von 8 KB |
| N1, N5, N6, N10 | `up.tmp`, Längenprüfung, `duplicate`, Beschriftungen | erledigt in 0.6.1.3 |
| N2 | MTU-Vorprüfung | bewusst nicht (ADR-2026-11-04-C) |
| N3 | Helligkeit bei Animationen | im Hardwaretest beobachten (siehe ANM-14) |
| N4 | `/api/library` bei vielen Einträgen | offen, bei 100+ Einträgen messen |
| N7 | GIF-Decoder: Teilbild und LZW-Ende | offen |
| N8 | Cache-Stempel der Vorschau | offen (CRC in den Stempel aufnehmen) |
| N9 | `fetch` ohne Zeitlimit | offen (`AbortController`, 70 s) |
| N11 | Skript als ein Block | Zeichen-Editor wird ein eigenes Modul (0.6.2.0) |
| N12, N13 | Altlasten | erledigt: `tests/legacy/`, `docs/archive/` |
| N14 | WLAN-Passwort im Quelltext | bleibt SYS-13 |

## 23.10.2026 · GitHub, Dokumentationsdesign und fortlaufender Testprozess

- [x] **DOC-10 · P1** Dokumente werden zu jeder neuen Firmwarefassung zusammen mit README, Changelog und Roadmap aktualisiert. **Keine alten Statusbehauptungen zurückkopieren.**
- [x] **DOC-11 · P1** README-Gestaltung: Zentriertes eigenes Totem-Foto `docs/assets/totem.jpg` **ohne width/style-Vorgabe**, zentrierter 🍌-Titel, englische Badges `version`, `hardware`, `status: hardware testing`, `project: non-commercial`, `license: MIT`, `mission: hugs and love`. Fließtext deutsch. **Keinen ausgeschiedenen Abschnitt „Projektstruktur“ wieder einführen.**
- [ ] **DOC-12 · P1** Bei nächster README-Überarbeitung die **eigens entwickelte zweizeilige Minischrift** ausdrücklich benennen. Nicht eigens die vom Nutzer angepasste README bei einer reinen Dokumentenpflege überschreiben.
- [x] **DOC-13 · P1** **Zu jedem Firmware-Updatepaket eine kurze, Excel-kopierbare Testtabelle ausschließlich im Chat** (Nr., Bereich, Testpunkt, Ergebnis, Bemerkungen), mit leeren Feldern für Nutzerbefunde; kein separater Excel-Download und keine Pflichtdatei im Updatepaket. `docs/TESTPLAN.md` bleibt technische Testhistorie/Checkliste.
- [x] **LIC-06 · P1** Bewusste Freigabeentscheidung: Repo darf sichtbar gemacht werden, eigene Codebestandteile sind inzwischen **MIT-lizenziert**. Die GitHub-Sichtbarkeit ist keine neue Firmwarefunktion und kein offener „Release“-Meilenstein. Das Repository ist Public, die aktuelle Lizenz des eigenen Codes ist MIT.
- [x] **LIC-07 · P1** Festes AP-Passwort `Banane1248!` ist bewusst öffentlich dokumentierbar; individuell änderbares Passwort bleibt Zukunftsthema. Fest codierte BLE-MAC ist ein dokumentierter Gerätespezialfall. Totem-EXIF (iPhone-Modell/Festivalgeotag) wird akzeptiert.
- [ ] **SYS-13 · P2** WLAN-AP-Passwort optional über Weboberfläche ändern, mit sicherer Wiederherstellung bei Verlust und klarer Bedienanleitung.

**Hinweis zur IDs-Konsolidierung:** In einer alten Fassung war `FNT-06` zweimal vergeben. Die gemeinsame Glyphentabelle wird ausschließlich unter `FNT-08` geführt; `FNT-06` bezeichnet allein die Mini-Schrift. Bestehende Aufgaben werden nicht gelöscht.

## 24.10.2026 · v0.3.0 Entwicklungsstand (historischer Stand vor dem Gerätetest)

- [ ] **SYM-01 · P1** 24 Originalsymbole aus `CoolLED1248_Originalsymbole_v01.json` inline in Lauf- und Blocktext integrieren. **Code zum Zeitpunkt dieser Planung vorhanden; siehe nachfolgenden Praxistest.**
- [ ] **SYM-02 · P1** Symbolbreiten anhand beleuchteter Spalten berechnen; effektive Original-App-Zeichenabstände/Advance in späterem Vergleich nachmessen. **Vorläufig +1 px; nicht boardvalidiert.**
- [ ] **SYM-03 · P1** Das Hersteller-Herz in allen sieben LED-Farben einfärben; unabhängige Emoji-Farbvarianten. **Implementiert, Praxistest siehe nachfolgenden Abschnitt.**
- [ ] **SYM-04 · P1** Eigenes RavestickBoard-Bananen-Symbol in vertikal gespiegelter Emoji-Anmutung entwickeln; unabhängig von Hersteller-Banane kennzeichnen. **Erster Entwurf integriert, Nutzerabnahme offen.**
- [ ] **SYM-05 · P1** Originalsymbol- und Eigensymbol-Bibliotheken sichtbar getrennt verwalten, Quellenhinweis in `QUELLEN_UND_LIZENZEN.md`. **Implementiert, visuelle Abnahme offen.**
- [ ] **FNT-15 · P1** 82 Normal- und 82 Bold-Originalglyphen aus `CoolLED1248_Originalglyphen_v02.json` laden; tatsächlichen Vorschub und reale Darstellung testen. **Code zum Zeitpunkt dieser Planung vorhanden; siehe nachfolgenden Praxistest.**
- [ ] **FNT-16 · P1** „Mini, eine Zeile“ horizontal und vertikal zentrieren; Großbuchstabenautomatik inklusive Ä/Ö/Ü/ẞ. **Code zum Zeitpunkt dieser Planung vorhanden; siehe nachfolgenden Praxistest.**
- [ ] **BLE-14/15/16 (Referenz)** Helligkeit, Tempo und Modus ohne Content-Upload mit kurzzeitiger Wiederverwendung der BLE-Verbindung senden. **Code vor dem Praxistest vorhanden; Ergebnis siehe nachfolgenden Abschnitt.**
- [ ] **LIB-11 (Referenz)** Lauftextentwurf/aktiven Reiter im Browser wiederherstellen. **Implementiert; Praxistest siehe nachfolgenden Abschnitt.**

Die bestehenden v0.2.0-NVS-Seiten werden im v0.3.0-Entwurf nicht automatisch gelöscht oder migriert. **Keine Auto-Ausführung nach dem Booten.**


## 24.10.2026 · Praxistest v0.3.0-dev (nachgetragen, kein neuer Firmwarestand)

**Quelle:** Nutzer-Testtabelle mit zwölf nummerierten Prüfungen sowie den Merkern Z1 bis Z3, Screenshots der Original-App und der RavestickBoard-Vorschau. Diese Nachtragung dokumentiert Beobachtungen und Anforderungen. Sie ist **keine Implementierung** von v0.4.0. Die zuvor als „ohne Gerätetest“ beschriebenen v0.3.0-Funktionen wurden am 24.10.2026 praktisch überprüft.

**Bestätigt im durchgeführten Test:**

- Firmware v0.3.0 kompiliert, startet auf ESP32-C3; gespeicherte v0.2.0-Blockseiten bleiben erhalten.
- Rekonstruierte Originalfonts **Normal und Bold** passen in der geprüften Darstellung zur Hersteller-App; „Mini, eine Zeile“ ist horizontal und vertikal zentriert, „Mini, zwei Zeilen“ funktioniert weiterhin.
- Originalsymbole lassen sich mitten im Text platzieren; das Herz kann in **allen sieben LED-Farben** angezeigt werden.
- Helligkeit, Geschwindigkeit und Modus lassen sich per BLE ohne neuen Bild-Upload beeinflussen; der Helligkeitsschieber reagiert unmittelbar.
- Wiederholte Übertragungen und Diagnose funktionierten im kurzen Praxistest.
- Erste Ravestick-Banane ist technisch darstellbar, gestalterisch aber **nicht** akzeptiert: Form wirkt wie eine Bananenschale statt wie die Totem-Banane.

**Offen oder auffällig:** Symbolbreiten/Abstände wurden noch nicht systematisch mit der Hersteller-App vermessen (`SYM-02`); der Lauftextentwurf sprang nach Neuladen wieder auf „Grüße!“ (`LIB-11`, `EDT-22`); der feste Textlängencheck lehnt lange Lauftexte und Symbolfolgen bereits auf HTTP-Ebene ab (`EDT-11`, `QA-02`). Die stabilen Kurztests ersetzen noch keinen mehrstündigen Dauertest (`SYS-10`).

### Korrekturen vor dem nächsten größeren Funktionsausbau

- [ ] **QA-02 · P0 · Längentest und BLE-Grenzen.** **40 Zeichen sind eine Begrenzung unserer Firmware, kein nachgewiesenes Hardwarelimit.** Referenz-Screenshots zeigen mehrere Hundert Zeichenpositionen in der Original-App. Fehlermeldung `Ungültige Textlänge oder leer` kommt bei unseren gescheiterten Versuchen schon aus der HTTP-Validierung, bevor BLE sendet. Im nächsten Firmwarekandidaten logische Zeichen/Emoji-Sequenzen, UTF-8-Bytes, Glyphenbreite, gesamte Pixelspalten und Payload getrennt begrenzen bzw. messen. Versuchsreihe mit 50/100/200/300 Buchstaben, schmalen `i`, breiten `W`, verschiedenen Symbolfolgen; BLE-ACK **und** bis zum Ende sichtbare Anzeige prüfen. Kein willkürliches neues Hardware-Maximum behaupten. Aussagekräftige Fehler statt einer irreführenden pauschalen Zeichengrenze.
- [ ] **QA-03 · P1 · Regressionsmatrix v0.3.0.** Beim nächsten Firmwarepaket gezielt Version/Start, NVS-Bestandsschutz, Fonts, Mini-Ausrichtung, Symbol-Farben, Inline-Symbole, Live-BLE, Entwürfe, Mehrfachübertragung, Langzeittest und längere Texte nachprüfen; `Ergebnis`/`Bemerkungen` zunächst leer lassen. Historische Nutzerresultate nicht als Freigabe für zukünftige Änderungen übernehmen.
- [ ] **EDT-20 · P1 · Symboleingabe am Textfeld.** Statt tief unten platziertem Symbolbereich ein direkt am jeweiligen Eingabefeld angeordnetes Symbol-Picker-Icon; beim Öffnen Cursor-/Auswahlposition merken und Symbol dort einfügen, nicht starr ans Zeilenende. Originalsymbole und Ravestick-Eigensymbole unterscheidbar lassen.
- [ ] **EDT-21 · P1 · Schriftauswahl verständlich benennen und sortieren.** Exakte Reihenfolge: **`Original - Normal`**, **`Original - Bold`**, **`Mini - Zweizeilig`**, **`Mini - Einzeilig`**. Keine technischen Erklärungen zu Zentrierung oder Pixelhöhe in der Auswahlliste. Die bisherige Engschrift als eigenständige Schrift im Entwicklungsbestand nicht versehentlich löschen; ihre zukünftige Präsentation separat abstimmen.
- [ ] **EDT-22 · P1 · Lauftext ohne Demo-Vorbelegung.** In einem neuen, bewusst leeren Lauftextentwurf kein `Grüße!` einsetzen. Begonnene **ungespeicherte** Entwürfe hingegen automatisch wiederherstellen, auch nach Browser-Reload. „Neuer Entwurf“ von „letzten Entwurf fortsetzen“ unterscheiden; keine stillschweigende Löschung. Bestehende v0.2.0-NVS-Blockseiten unverändert lassen.
- [ ] **UI-13 · P1 · Feststehende LED-Vorschau.** 64×16-Vorschau beim Scrollen im Editor sichtbar halten (sticky); auf kleinen iPhones bei Bedarf zu platzsparender oberer Ansicht verkleinern und beim Zurückscrollen wieder groß darstellen. Keine störende Überdeckung von Eingaben, Tastatur oder iOS-Browserleisten. Während der Formatierung Ergebnis live sichtbar machen.
- [ ] **UI-14 · P1 · Live-BLE-Bedienung vereinfachen.** „Helligkeit übertragen“ entfernen, sofern Schieber bereits zuverlässig direkt sendet. Für den Modus statt Dropdown **zwei nebeneinanderliegende Icon-Schaltflächen** für Lauftext und Standbild untersuchen; Tippen sendet jeweiligen Modusbefehl ohne Bildneuübertragung. Die **Editorwahl** Lauftext/Blockanzeige bleibt davon getrennt. Geschwindigkeit und Helligkeit als kompakte Fernbedienung der laufenden Anzeige bündeln, ohne unbeabsichtigten Content-Upload.
- [ ] **LIB-17 · P2 · Neues Blatt vs. Bibliothek.** Bis zur Einführung der Bibliothek bestehende gespeicherte Blockseiten im Editor belassen. Danach neuen Blockeditor **leer beginnen lassen**, vorhandene Programme aus Bibliothek explizit öffnen, bearbeiten und speichern. Alte NVS-Seiten bei Migration übernehmen, nicht überschreiben. Entwurf, Bibliothek und gerade aktiver Tafelinhaltsstand bleiben getrennt (`LIB-11` bis `LIB-15`, `BLK-01`).

## 24.10.2026 · Erweiterter Formatierungseditor, vereinbartes Bedienkonzept

**Grundsatz: einfache Bedienung beibehalten.** Die globale Farbpalette färbt wie bisher den ganzen Lauftext bzw. bei zweizeiligen Blockseiten jeweils die entsprechende Zeile; die globale Schriftwahl je Text/Seite bleibt vorhanden. Die Individualisierung ist eine **freiwillige zusätzliche Ebene**, keine Pflichtbedienung.

- [ ] **EDT-15 · P1 · Rückgängig / Wiederholen.** Gut zugängliche Buttons **↶ / ↷** für normalen Editor **möglichst früh** entwickeln, nicht erst mit dem erweiterten Formatierungseditor. Text einfügen/löschen, mehrere gleichzeitig gelöschte Zeichen als eine Aktion, Symbol-Einfügung, Seitenreihenfolge und gelöschte Seiten sinnvoll als Aktionen bündeln. Später auch Farbauswahl, Fontwechsel, mehrfache Zeichenformate und Zurücksetzen. Rückgängig löst **keinen automatischen BLE-Upload** aus. Optional Undo-Historie über Reload erst nach Kosten-/Speicherbewertung, Entwurfssicherung ist davon unabhängig (`LIB-11`).
- [ ] **EDT-16 · P2 · Globale Änderung bei Einzelabweichungen.** Wenn bereits individuelle Farben existieren und die **globale Farbe** gewechselt wird, kompakt fragen: **„Einzelfarben beibehalten?“** mit **„Beibehalten“** / **„Alle angleichen“**. Entsprechendes nur für Schriftänderungen: **„Einzelschriften beibehalten?“**. **Nur die betroffene Eigenschaft** ändern, niemals Farben beim Schriftwechsel oder Schriften beim Farbwechsel stillschweigend zurücksetzen. Keine Nachfrage, wenn keine Einzelabweichung besteht. Sicherheitsorientierter Standard „Beibehalten“, Rückgängig möglich.
- [ ] **EDT-17 · P2 · 🎨 an der Farbreihe.** Unmittelbar neben den sieben bestehenden Farbtasten eine achte, farblose **🎨-Schaltfläche** zum Öffnen des gemeinsamen erweiterten Formatierungseditors einplanen. Auf schmalen Smartphones die einzeilige, gut tappbare Farbpalette prüfen. Standard-Farben und globale Schriftwahl bleiben trotz Individualisierung nutzbar.
- [ ] **EDT-18 · P2 · Auswahlarten im erweiterten Editor.** Zwei Ansichten derselben zugrunde liegenden Zeichen-/Formateigenschaften: **(1) „Text markieren“** für zusammenhängende Wörter/Abschnitte, **(2) „Einzeln“** als Kachelansicht nach Vorbild der Original-App für **jedes sichtbare Zeichen, Leerzeichen und Symbol**. Beliebig viele Kacheln antippen und wieder abwählen, danach einmalig Farbe oder Schrift anwenden. **Alles auswählen**, **Auswahl aufheben**, **Auswahl umkehren**; Leerzeichen beispielsweise mit `·` als Platzhalter nur im Editor anzeigen. Zwischen den Modi ohne Formatverlust wechseln, Auswahl auf iPhone/Safari wirklich testen.
- [ ] **EDT-19 · P2 · Vererbung und gezielter Reset.** Datenmodell mit **globaler Standardfarbe/-schrift** sowie optionaler **individueller Abweichung pro Zeichen/Abschnitt**. Ohne Abweichung folgt ein Zeichen einer späteren globalen Änderung; mit Abweichung behält es diese bei „Beibehalten“. **„Standard übernehmen“** entfernt gezielt nur die ausgewählte Einzelabweichung; „Weiß“ ist hingegen eine echte Farbe und **nicht** automatisch „zur Standardfarbe zurückkehren“. Farben/Fonts unabhängig zurücksetzbar. Inline-Symbole und mehrteilige Unicode-Emoji-Sequenzen atomar behandeln. Persistenz und Vorschau müssen Formatierung verlustfrei übernehmen.
- [ ] **FNT-17 · P2 · Gemischte Schriften in einer Textzeile.** Unter derselben globalen Schriftart gezielte Schriftwechsel einzelner Buchstaben/Wörter ermöglichen, insbesondere **Original Normal**, **Original Bold**, **Engschrift** und als Option **Mini - Einzeilig**. Die Standardauswahl bleibt erhalten. Fontwechsel im erweiterten 🎨-Editor auf aktuelle Markierung/Kachelauswahl anwenden. Variable Glyphenbreite, Grundlinie, horizontale/vertikale Position, Vorschub und Bildschirmvorschau gegenüber der realen Tafel prüfen. Nicht mit einem komplett freien zweizeiligen Layout gleichsetzen.
- [ ] **FNT-18 · P3 · Freie hybride Layouts nur merken.** **Einzeilige und zweizeilige Mini-Texte, große Schriftbereiche und 16×16-Symbole** innerhalb **einer** Komposition nach Nutzerskizze mischen (z. B. groß links, zwei kleine Zeilen daneben, Symbol rechts). Noch **keine Layout-Architektur** festlegen und keinesfalls unmittelbar umsetzen. Zunächst auf die angekündigte Nutzerzeichnung warten; dann Positionen, Überlagerungen und Bedienkonzept gemeinsam definieren.

### Symbole im Formatierungseditor

- [ ] **SYM-06 · P1 · Unveränderliche Originalfarben respektieren.** Rekonstruierte mehrfarbige Originalsymbole behalten standardmäßig exakt ihre eigene Pixelgestalt samt Farben. Globale Farbänderung, Schriftwechsel und Zurücksetzen wirken auf diese Symbole nicht. In einer gemischten Markierung werden formatierbare Buchstaben bearbeitet und unveränderliche Symbole **stillschweigend übersprungen**. Herz mit sieben ausdrücklich unterstützten Varianten bleibt ein Sonderfall.
- [ ] **SYM-07 · P2 · Symbolkacheln dürfen markiert werden, ohne Effekt.** Auch festfarbige Symbole bleiben in der Einzelzeichenansicht antippbar, einzeln auswähl- und abwählbar; Farb- oder Schriftänderungsversuch verändert sie nicht. **Kein Warnhinweis, kein Toast, kein Pop-up** für diese erwartete Inaktivität. Das gilt ausdrücklich auch bei ausschließlich markierten unveränderlichen Symbolen. Referenz: herkömmliche Emojis lassen sich auch nicht beliebig wie Schrift umfärben.
- [ ] **SYM-08 · P3 · Selektive alternative Symbolfarben.** Später einzelne Originalsymbole auf sinnvolle neue Farbvarianten prüfen, z. B. **Warndreieck mit Ausrufezeichen**. Keine pauschale Umfärbung sämtlicher Originalmotive. Jede mögliche Variante separat entscheiden, identische Originalversion beibehalten. **Jetzt nicht entwickeln**.

## 24.10.2026 · Symbolarchiv ergänzen und Pixelabstände nacharbeiten

**Quelle:** neue Screenshots aus der Original-App mit **Lippen/Kussmund**, **Blume/Rose** und **Biene**, außerdem ein Vergleich `U U [Blume] U`, eine Totem-/Festivalaufnahme als Bananenreferenz und ein Foto einer **gelben Gummi-Quietscheente mit rotem Schnabel**. Diese drei neu entdeckten Hersteller-Motive fehlen in der bestehenden Sammlung von **24 rekonstruierten Originalsymbolen**. Bestehende Werte nicht stillschweigend als endgültiges, vollständiges Herstellerarchiv bezeichnen.

- [ ] **SYM-09 · P1 · Kussmund/Lippenmotiv originalgetreu aufnehmen.** Das Motiv ist auf dem neuen Original-App-Screenshot sichtbar (rote Lippen mit hellen Akzenten), im bisherigen 24er-Symbolarchiv noch nicht vorhanden. Original-16×16-Pixelmuster aus dem Screenshot rekonstruieren, als **Originalsymbol** einordnen und mit der Original-App vergleichen. Nicht durch frei gezeichnetes Unicode-Emoji ersetzen.
- [ ] **SYM-10 · P1 · Blume/Rose ergänzen.** Mehrfarbiges Blütenmotiv mit grünem Stiel und Blättern aus der neuen Original-App-Referenz pixelgetreu rekonstruieren. Ursprüngliche Symbolfarben bewahren.
- [ ] **SYM-11 · P1 · Biene ergänzen.** Gelb-blau-weißes Original-Pixelmotiv aus Screenshot rekonstruieren; gestalterisch der vorhandenen Hersteller-Symbolreihe zuordnen, Originalfarben bewahren.
- [ ] **SYM-12 · P2 · Stern vertikal zentrieren.** Bei der bisherigen Originalstern-Darstellung beginnt das Motiv oben an der Matrixkante, darunter bleiben mehrere Pixelreihen frei. **Nur die vertikale Platzierung/Offset korrigieren**, nicht das Pixelmotiv selbst verändern; gegen Vorschau und reales Board kontrollieren.
- [ ] **SYM-13 · P2 · Blume: symmetrischer Abstand.** Beim Test `U U [Blume] U` ist links der Zwischenraum akzeptabel, rechts der Nachlauf deutlich zu groß. **Effektive Zeichenbreite/Advance bzw. Randabstand** so justieren, dass links/rechts vergleichbar sind; die Blume selbst nicht umzeichnen. Andere Symbole mit unterschiedlichen Leuchtbreiten später separat vermessen (`SYM-02`).
- [ ] **SYM-14 · P1 · Ravestick-Banane neu entwerfen.** Erste eigene Banane technisch funktionsfähig, aber laut Praxistest nicht als Frucht erkennbar, wirkt eher wie **Mario-Kart-Bananenschale**. 16×16-Silhouette anhand **Totem-Banane** gestalten, charakteristische Krümmung/Ausrichtung und bereits gewünschte vertikale Spiegelung berücksichtigen. Nicht einfach das Standard-Emoji spiegeln. Erst Browser-, dann reale LED-Beurteilung; Eigensymbol, nicht Hersteller-Rekonstruktion.
- [ ] **SYM-15 · P2 · Quietscheente als Eigensymbol.** Auf Basis des Nutzerfotos ein kleines **gelbes Gummientchen** mit rot/orangem Schnabel und schwarzem Auge als eigenes 16×16-Pixelmotiv zeichnen, im gestalterischen Stil des bisherigen Hahn-/Hühnchenmotivs der Original-App. Klar als Quietscheente erkennbar, aber als **RavestickBoard-Eigensymbol** kennzeichnen; kein angebliches Herstelleroriginal.
- [ ] **SYM-16 · P2 · Gesamte Symbolbibliothek nachtesten.** Für Originale und neue Eigensymbole **linker/rechter Abstand**, individuelle sichtbare Breite, Darstellung direkt neben Buchstaben, Cursor-Einfügung und mögliche 16px-Kollision bei Mini zweizeilig prüfen. Abstandsmessungen an Original-App-Screenshots sind ein gesonderter, **nicht dringender** Abgleich; nur belegte Korrekturen übernehmen.

## 24.10.2026 · Neue Mini- und Zweizeilen-Wünsche (jüngste Ergänzung)

- [ ] **FNT-19 · P1 · Mini-Leerzeichen verschmälern.** In **Mini - Einzeilig** und **Mini - Zweizeilig** ist der sichtbare horizontale Abstand für ein normales Leerzeichen derzeit **zu groß**. Tatsächlichen Space-Advance prüfen, verringern und ein einheitliches gut lesbares Schriftbild an Beispielen mit mehreren Wörtern und Symbolen testen. Schriftglyphen nicht unnötig verändern; Browser-Vorschau und übertragenes Pixelbild müssen übereinstimmen.
- [ ] **EDT-24 · P1 · Horizontale Ausrichtung pro Mini-Zeile.** In der **zweizeiligen Blockanzeige** die horizontale Ausrichtung für **obere und untere Zeile separat** auf **Links / Zentriert / Rechts** setzen, genauso unabhängig wie die bereits getrennten Zeilenfarben. Beispiel: obere Zeile links, untere rechts; beide auch unabhängig zentrierbar. **Aktuell gilt eine gemeinsame Ausrichtung pro Seite**. Datenmodell und NVS-Altseiten auf rückwärtskompatible Standardwerte prüfen. Nicht mit der späteren frei platzierbaren Mischung aus großen/kleinen Blöcken (`FNT-18`) verwechseln.

## 24.10.2026 · Dokumentations- und Repo-Pflege (noch nicht ausführen)

- [ ] **DOC-14 · P1 · Dokumentation am realen v0.3.0-Teststand ausrichten.** README und Themenspeicher dokumentieren das **tatsächliche Nutzerergebnis** vom 24.10.2026, nicht mehr pauschal „v0.3.0 ungetestet“. Neue Ideen eindeutig als offen markieren. **Diese Dokumentationspflege ist kein Firmware-Release v0.4.0.** Bei der nächsten echten Firmwareänderung erst Changelog um bestätigte neue Tests ergänzen.
- [ ] **DOC-15 · P2 · Versionsgebundene Dateien aufräumen.** Prüfen, ob `TEST_HINWEIS.txt` und `UPDATE_ANLEITUNG.txt` (aus v0.1.1), `RELEASE_NOTES.txt` (alte Versionsnotizen) und `ENTWICKLUNGSSTAND_v0.3.0.md` im Stammverzeichnis noch sinnvoll sind; nach Inhalts-/Linkprüfung archivieren oder entfernen. `docs/preview_v0.3.0-dev.png` und `docs/ravestick_banana_v0.3.0-dev.png` bei Bedarf als historische Entwürfe archivieren, insbesondere nicht blind löschen, wenn Dokumente darauf verlinken. **Keine automatische Löschung; die bisherigen Firmwareordner, `LICENSE`, Quellen- und Prüfunterlagen sowie das Totem-Foto behalten.** Entscheidung/Commit erfolgt ausschließlich im lokalen Repo durch den Nutzer.
- [ ] **DOC-16 · P1 · Lieferform künftiger Versionen.** Standardlieferung: **fertiges ZIP** mit bereits ausgearbeiteten Firmware-/Dokudateien in korrekter Repositorystruktur, direkt über bestehendes lokales Repo entpackbar. **Kein vorgeschalteter Python- oder Batch-Generator erforderlich.** Keine GitHub-Commits/Pushes durch die Assistenz; der Nutzer prüft, flasht und veröffentlicht selbst über GitHub Desktop. Bei reinen Dokumentationsupdates nur geänderte Dateien bereitstellen.

**Versionierungsentscheidung:** Nach dem v0.3.0-Test wurden zahlreiche Ideen für einen späteren v0.4.0-Schritt besprochen. **Heute kein neuer Firmware-Build.** Die Version v0.3.0 bleibt der aktuelle hardwaregetestete Entwicklungsstand mit dokumentierten Einschränkungen; künftige v0.4.0-Funktionen gelten erst nach Erstellung und realem Test als umgesetzt.


## Testbefunde 25.10.2026 und v0.3.2

- **v0.3.1 real getestet:** Arduino kompiliert; NVS-Seiten erhalten; 40, 60, 80 Zeichen sowie umfangreiche Symbolketten übertragen; Mini-Leerzeichen verbessert; Live-BLE, Vorschau und Blockseiten funktionieren.
- **Offen/Fehler v0.3.1:** iOS-Symbolpalette zu schmal und unbedienbar; Dialog schließt nach jedem Symbol und Tastatur springt auf; Lauftext-Schriftwahl fehlt; Demo-Feldwerte „Grüße“ und „UMARMUNG“ unerwünscht; Vorschau langfristig verkleinern; Undo/Redo erst für künftige individuelle Formatierung wirklich wertvoll; automatischer Blockseiten-Player stoppt nach BLE-Verbindungsfehler.
- **v0.3.2 Kandidat:** mobile Palette mit Mehrfacheinfügung, fünf einheitliche Fontnamen, Mini Zweizeilig auch im Lauftext, keine neuen Demotexte, experimentelle 600-Zeichen-Grenze mit rotem/fettem Zähler bei Überschreitung. Technisch kritisch: BLE-Header weiterhin nur 80 Format-Slots; längere Übertragung ohne bestätigte Protokollunterstützung.
- **Repository-Pflege:** ältere Dokumente vor Löschen auf historische Informationen prüfen; `RELEASE_NOTES.txt`, `TEST_HINWEIS.txt`, `UPDATE_ANLEITUNG.txt`, `ENTWICKLUNGSSTAND_v0.3.0.md` und `docs/VEROEFFENTLICHUNGS_AUDIT_2026-10-23.md` sind Archivkandidaten, nicht automatisch löschen.


## Test- und Designnachtrag 29.10.2026 (v0.4.2.4.1-dev)

- **Hardwarebestätigt in v0.4.2.4:** Boot/Datenbestand; kurzes Text-Block-Text-Laufband; korrekte Farben/Reihenfolge/16-Pixel-Abstände. Tests zu >30 KiB, BLE-Retry und Langzeit-RAM bleiben offen.
- **UI-Korrektur:** Tafelsteuerung normal am Seitenende; nicht fixiert, nicht über dem Inhalt. Alle bisherigen Funktionen bleiben erhalten.
- **Kurzwahl:** Icon-Aktionen `trash`, `undo-dot`, `star-check`; Bearbeitungszustand `pencil`/`pencil-off` ohne Modus-Toasts.
- **Review F-06:** `.bak` beim bewussten Löschen eines Programms mitentfernen; übrige F-/S-Befunde nicht als erledigt markieren.

## Stand 0.7.1 (23.11.2026) – was gebaut ist und was offen bleibt

- **Gebaut (Compile und Hardware offen):** Programme fest mit Tempo 80, Kurzwahl ohne Erfolgsmeldungen, Palettenknopf bündig bei zwei Zeilen (Variante A), Play-Sperre bei Übertragung, Hinweis und ID aus der Oberfläche, Programm-Maske ohne Dock, Escape im Kurzwahl-Fenster, 15 Mischfarben-Testdateien.
- **Offen:** Hardwaretest 0.7.1; Mischfarben (Orange bestätigt, die übrigen Dateien stehen im Testplan); ob die Puffer-Begrenzung wirkt (Idee: aktive Treiberkonfiguration nach dem Start auslesen und in der Diagnose zeigen); Beschriftung „Text · Zeile 2“ (I3); Kurzbefehle (H1 bis H6); Arduino-ESP32 4.0.x später prüfen (Core 4.0.0 vom 23.11.2026; bleibt vorerst bei 3.3.12); ältere englische Kommentare übersetzen.
- **Als Nächstes (Vorschlag, nicht bestätigt):** 0.8.0 Zeichen-Editor Frame für Frame (ANM-06), 0.9.0 Schriftimport BDF, danach Mehrsprachigkeit DE/EN.

## Stand 0.8.4 (02.12.2026) – was gebaut ist und was offen bleibt

- **0.8.4 gegenüber 0.8.3:** Handy-Bedienung (Schwenk ohne Seitenscrollen, Symbolfenster mit Höhenwahl, Editor-Zoom bis 40 %), Zeichensatz ($ ç Ç Ş ş Ğ ğ İ ı, Apostroph, kleines k), Ambiente mit Basisfarben/Mischfarben, Pille „nicht unterstützt“ bei UX-Tafeln, **Textwerkzeug im Editor**, Host-/Origin-Prüfung in der Firmware. 0.8.3 ist getestet (77 von 87 Schritten in Ordnung, keine Fehler) und Rückfallversion.
- **Offen:** Compile und Hardwaretest 0.8.4 (besonders Schwenk-Geste und Tastatur im Textfenster am iPhone); RB-006, RB-008, RB-012, RB-018 bis RB-020 (Audit-Wortlaut nötig); Messung der 40er-Grenze (H3).
- **Als Nächstes (Felix, 02.12.2026):** Uhr-Animation (0.8.5), dann BDF-Import (0.9.0), dann DE/EN, Feinschliff, 1.0.0.

## Stand 0.8.3 (27.11.2026) – was gebaut ist und was offen bleibt

- **0.8.3 gegenüber 0.8.2:** 1:1-Knopf und Rahmengröße, Bahn bewegen, Rückgängig/Wiederherstellen in der Import-Maske, Duplizieren/Neu und Linie/Rechteck/Kreis im Editor, sieben Mischfarben unter Ambiente.
- **Offen:** Firmware-Runde (F-009/F-010, Audit-Punkte) und Textwerkzeug (0.8.4); Messung der 40er-Grenze im Hardwaretest; später BDF-Import, DE/EN, Uhr-Animation.

## Stand 0.8.2 (27.11.2026) – was gebaut ist und was offen bleibt

- **0.8.2 gegenüber 0.8.1:** Bildart Foto/Pixelgrafik mit Mehrheitsfarbe (Automatik bei höchstens 16 Farben, Rahmen 1:1 mit erkanntem Vergrößerungsfaktor), Zahlenfelder neben den Reglern, einklappbare Anker und Vorlagen, Rückfragen beim Quellwechsel, Audit-Korrekturen, `docs/AUDIT_HINWEISE.md`. Nur Web. Compile und Hardware offen. Weiter wie unten: Hardwaretest, dann Firmware-Runde (F-009/F-010 und Audit-Reste), Textwerkzeug, BDF-Import.

## Stand 0.8.1 (26.11.2026) – was gebaut ist und was offen bleibt

- **0.8.1 gegenüber 0.8.0:** Schwenk mit Start- und Ende-Rahmen statt Zahlenfeldern (Zoom über unterschiedlich große Rahmen, Anker, Vorlagen), Kachelmodus statt Sprite-Sheet, vier Importkacheln, Editor mit großen Flächen auf Laptop/iPad und Kompaktleiste mit „Mehr“ auf schmalem Handy, Pfeile wählen / „Verschieben“, Rückfrage beim Verwerfen, Review-Korrekturen. Aus dem Review nach 0.8.1 verschoben: F-009/F-010 (zwei Geräte, Firmware), CI, Modularisierung der `index.html`.


- **Test von 0.7.2 (26.11.2026):** kompiliert (1.600.665 Byte, 76 %), 28 Minuten ohne Fehler und Neustart; Stoppuhr 63,2 s für 40 Blocktext-Seiten gegen berechnete 63,6 s (Formel bleibt). Rückmeldungen: Tempo-Hinweis, Laptop-Breite, Backup-Knopffarbe – alle in 0.8.0.
- **Gebaut (Compile und Hardware offen):** Schwenk über große Bilder (Importquelle), Frame-Editor (Stift, Radierer, Füllen, Pipette, Auswahl, Spiegeln, Zwiebelschicht, Zoom, Rückgängig; Neu zeichnen und Einzelbilder gespeicherter Animationen; Handy nur quer, ausreichend große Zeichenfläche), Kleinpaket. Firmware nur mit neuer Versionsnummer.
- **Vorbild Adam (`coolled-sign-controller`, MIT):** Szene verschieben/umlaufen, Spiegeln, Schwenk über eine große Leinwand bis 79 Frames. Übernommen ist die Idee, nicht der Code. Zeitliche Farbmischung (FRC) bleibt eine eigene Sammlung (`Sammlung_Farbmischung_FRC`).
- **Offen:** Hardwaretest 0.8.0 (Handy quer als Homebildschirm-App, iPad mit Pencil, Laptop; Zwei-Finger-Zoom darf nie die Seite zoomen); Messung von Heap und Dateisystem mit Editor-Animationen, danach **ANM-29** (Grenze von 40 Animationen) und die Chipfrage; Textwerkzeug im Editor (Tafelschriften, später importierte Schriften und Symbole als schwebende Pixel auf einem Bild); Linie/Rechteck/Kreis; nicht getestet aus 0.7.1: D5, F4, L2, L3, L5; Screenshots für die Kurzbefehle-Anleitung (iPhone).
- **Ideen (nicht geplant):** Uhrzeit-Animation für Festivals (`Sammlung_Uhr_Animation` im Projekt); Mischfarben als „nur senden“ im Ambiente; WLAN-Treiberkonfiguration in der Diagnose lesen.
- **Als Nächstes:** nach dem Hardwaretest 0.8.1 (Textwerkzeug, Formen), dann 0.9.0 Schriftimport BDF, danach Mehrsprachigkeit DE/EN (siehe „Weg bis 1.0.0“ in der Roadmap).

## Stand 0.7.2 (26.11.2026) – was gebaut ist und was offen bleibt

- [ ] **ANM-29 · Grenze von 40 gespeicherten Animationen prüfen (Frage Felix 26.11.):** Die 40 (`RB61_MAX_ANIMS`) ist eine vorsichtige Softwaregrenze (Listenfelder, Heap bei der Liste, Reserve im Dateisystem), keine Grenze der Tafel (die kennt 79 Bilder je Animation). Mischfarben im Ambiente sollen als „nur senden“ umgesetzt werden und belegen keinen Platz. Anheben erst nach Messung von freiem Speicher und Heap der Liste, passend zu 0.8.0 (Editor).
- **Test von 0.7.1 (26.11.2026):** kompiliert, 73 Minuten Betrieb ohne Fehler und ungeplanten Neustart (67 Aufträge, 3031 Bluetooth-Pakete ohne Schreibfehler), System-Minimum 19.560 Byte seit etwa 195 s unverändert. Der Funktionsumfang arbeitet zufriedenstellend; 0.7.1 ist die getestete Rückfallversion. Die Beschriftung „Text · Zeile 2“ (I3) ist in Ordnung.
- **Gebaut (Compile und Hardware offen):** Überschrift der Ambiente-Seite wie die anderen Seiten, gelbe Arbeitsanzeige mit Laufbalken an den Backup-Knöpfen, Kalibrierhinweis aus der Programm-Maske entfernt, Mischfarben auf sieben Dateien gekürzt. Firmware nur mit neuer Versionsnummer.
- **Mischfarben (Felix, 26.11.):** behalten Limette, Himmelblau, Hellblau, Pastellrot (sehr helles Rosa), Pastellgrün (wie das Mint der Oberfläche), Orange rotlastig (und das 0.7.0 bestätigte Orange); verworfen Mint, Violett, Rosa, Pastellgelb, Graumischungen, gelblastiges Orange. Flimmern ab 8 ms je Bild.
- **Offen:** Hardwaretest 0.7.2; Anzeigedauer langer Blocktexte nachmessen (Formel `Seiten · 795 ms · (100 − Tempo) / 10`, im Test erschienen nach Seite 40 noch zwei Seiten); nicht getestet aus 0.7.1: D5, F4, L2, L3, L5; Screenshots für die Kurzbefehle-Anleitung (iPhone; Android nicht möglich); Tag `archiv-bis-0.6.1.11`; ob die Puffer-Begrenzung wirkt (Idee: Treiberkonfiguration auslesen und in der Diagnose zeigen); ältere englische Kommentare übersetzen.
- **Ideen (nicht geplant):** Uhrzeit als Animation für Festivals: eine Frame-Dauer von 60 s, bis zu 72 Frames, Editor wie der Blocktext-Editor mit Platzhaltern für Stunde und Minute, Start so getaktet, dass die Übertragung zur vollen Minute fertig ist (Wartezeit in der Pille anzeigen); Mischfarben als Ambiente-Farben.
- **Als Nächstes:** nach dem Hardwaretest 0.8.0 Zeichen-Editor Frame für Frame (ANM-06), 0.9.0 Schriftimport BDF, danach Mehrsprachigkeit DE/EN (siehe „Weg bis 1.0.0“ in der Roadmap).
