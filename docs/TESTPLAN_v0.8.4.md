# RavestickBoard · Hardwaretest v0.8.4-dev (Handy-Bedienung, Zeichensatz, Textwerkzeug, Host-/Origin-Prüfung)

**Stand: 02.12.2026 · vor dem Flashen geschrieben.** Ersetzt den Testplan von 0.8.3 (liegt in `archive/`). 0.8.4 enthält alles aus 0.8.3. Neu: Bedienung auf dem Handy (Schwenk-Maske, Symbolfenster, Editor-Zoom), Zeichensatz (kleines k, € $ ç Ç Ş ş Ğ ğ İ ı, Apostroph), Ambiente mit Basisfarben/Mischfarben, Pille „nicht unterstützt“ bei UX-Tafeln, **Textwerkzeug im Zeichen-Editor** und in der Firmware die **Host-/Origin-Prüfung**.

**Zum Stand:** 0.8.3 ist auf der Hardware getestet (77 von 87 Schritten in Ordnung, keine Fehler) und ist die **Rückfallversion**. 0.8.4 ist am Rechner geprüft (alle Tests mit Endung `0804`), **nicht kompiliert, nicht auf der Hardware, nicht auf dem iPhone.**

**Wichtig zum Editor:** Er funktioniert auf dem Handy nur im Querformat und nur bei ausreichend großem Zeichenfeld. Im schmalen Querformat (bis 880 px) stehen Ansicht verschieben und Zoom unter „Mehr“.

## Vorbereitung

1. Mit 0.8.3 ein JSON-Backup ziehen; 0.8.3 als Rückfallversion aufbewahren.
2. Arduino IDE wie bisher (Arduino-ESP32 3.3.12, NimBLE-Arduino 2.5.2, ESP32C3 Dev Module, USB CDC On Boot Enabled, Partition „No OTA (2MB APP/2MB SPIFFS)“). `firmware/RavestickBoard_v0_8_4/RavestickBoard_v0_8_4.ino` öffnen, **alle acht Dateien des Ordners müssen daneben liegen**.
3. Geräte bereithalten: iPhone (App vom Homebildschirm und Safari-Tab), iPad mit Pencil, Laptop.
4. Für Gruppe C: eine Tafel, ein iPhone mit deutscher und türkischer Tastatur (oder Text kopieren).

## A. Aufspielen und Start

| Nr. | Was du tust | Was du siehst (Erwartung) |
|---|---|---|
| A1 | Sketch kompilieren. Die beiden Zahlen am Ende (Programmspeicher, globale Variablen) in „Messwerte“ eintragen. | Kompiliert ohne Fehler. Zum Vergleich 0.8.3: Programmspeicher 1.624.683 Byte (77 %), globale Variablen 79.488 Byte. |
| A2 | Flashen, mit dem WLAN RavestickBoard verbinden, Oberfläche öffnen (`http://192.168.4.1`). | Startseite wie gewohnt; Bibliothek, Programme, Animationen und Kurzwahlen sind noch da; Version 0.8.4-dev. |
| A3 | Diagnose-Datei öffnen, nach der Zeile „abgewiesen (403)“ suchen. | Die Zeile steht da, der Wert ist 0. |

## B. Bedienung auf dem Handy

| Nr. | Was du tust | Was du siehst (Erwartung) |
|---|---|---|
| B1 | iPhone: Import → Schwenk, Bild laden; mit **einem Finger einen Rahmen verschieben**, auch schräg und über den Bildrand hinaus. | Der Rahmen folgt dem Finger, die **Seite scrollt nicht mit** und wackelt nicht. Wenn doch: bitte mit Bildschirmaufnahme und Hinweis, wo genau (Rahmen, Bildrand, Leiste). |
| B2 | iPhone: dasselbe mit zwei Fingern (Größe ändern). | Der Rahmen wird größer/kleiner, die Seite zoomt nicht. |
| B3 | Editor (Handy quer) → Zoom verkleinern (unter „Mehr“) bis zur Grenze. | Das Zeichenfeld wird bis **40 %** kleiner; der Knopf „Kleiner“ sperrt an der Grenze; die Anzeige steht unter 100 %. |
| B4 | Handy hochkant: Editor öffnen. | Hinweis „Bitte das Handy ins Querformat drehen“; der Schalter **Verschieben** ist ausgeblendet. |
| B5 | Lauftext → Symbol einfügen (Handy hochkant). Eine Kategorie (zum Beispiel Tiere) öffnen. | Das Fenster ist **niedrig** (etwa die halbe Bildschirmhöhe), die Kacheln sind gut erreichbar, „Schließen“ bleibt sichtbar. |
| B6 | „Alle Symbole“ antippen, dann etwas in die Suche tippen. | Das Fenster wird **hoch** (etwa 90 %), mehr Kacheln sichtbar. Zurück in eine Kategorie: wieder niedrig. |
| B7 | Den **Griff** oben im Symbolfenster ziehen; Fenster schließen und neu öffnen; danach Seite neu laden und noch einmal öffnen. | Die Höhe folgt dem Finger (nicht unter 40 %, nicht über 92 %), die gewählte Höhe wird beim Öffnen **wiederverwendet**, auch nach dem Neuladen. Doppeltipp auf den Griff = wieder automatisch. |

## C. Schrift und Zeichen (auf der Tafel)

| Nr. | Was du tust | Was du siehst (Erwartung) |
|---|---|---|
| C1 | Lauftext „Original · Normal“: „kkkk Kuchen Kakao“ senden. | Das kleine **k** endet auf der Grundlinie wie im Fettdruck, kein Überstand nach unten. |
| C2 | In allen vier Schriften (Original Normal, Original Fett, Engschrift, Mini) senden: „Unser Angebot: 0€ und 5$!“ | € und $ erscheinen in jeder Schrift (kein „?“, keine Lücke). |
| C3 | In allen vier Schriften: „PARAÇEK Çay çok“. | Ç und ç mit Häkchen unter der Grundlinie, kein „?“. Mini zeigt es großgeschrieben. |
| C4 | In allen vier Schriften: „Şişli Ağaç İstanbul ıslak“. | Ş ş Ğ ğ İ ı sind erkennbar und unterscheidbar (İ mit Punkt, ı ohne Punkt; Ğ/ğ mit Bogen oben). Bitte notieren, welche Zeichen schlecht lesbar sind. |
| C5 | iPhone-Tastatur: „Rock’n’Roll“ (typografischer Apostroph) und „it's“, „´“ und „‘“ einzeln tippen und senden. | Alle Apostrophe erscheinen als **dasselbe** einfache Zeichen, in jeder Schrift. |

## D. Ambiente

| Nr. | Was du tust | Was du siehst (Erwartung) |
|---|---|---|
| D1 | Ambiente öffnen. | Umschalter **Basisfarben | Mischfarben**; Basisfarben aktiv, sieben Kacheln; die Seite ist nicht mehr zu lang. |
| D2 | Auf **Mischfarben** wechseln. | Sieben Mischfarben; darunter der Hinweis „Kann auf der Tafel flackern“. |
| D3 | Eine Mischfarbe senden. | Wie 0.8.3 (J7); Flackern bitte beschreiben (sichtbar/unsichtbar, auf Foto/Video). |
| D4 | Ambiente verlassen und wieder öffnen. | Es steht immer wieder **Basisfarben** da. |

## E. Tafelanzeige und Tempo

| Nr. | Was du tust | Was du siehst (Erwartung) |
|---|---|---|
| E1 | Einstellungen → Tafelverwaltung, eine Tafel mit „CoolLEDUX“ im Namen suchen (falls vorhanden). | Neben dem Namen steht die Pille **nicht unterstützt**; die Tafel lässt sich trotzdem verwenden (nicht gesperrt). Eine „CoolLEDX“-Tafel hat die Pille **nicht**. |
| E2 | Programme: ein Programm anlegen/öffnen, die Zeile unter der Überschrift ansehen. | Dort steht „N Programme“ und der Hinweis auf das fest synchronisierte Tempo; Tempo-Leiste zeigt „fest 80“ (nur eine Schreibweise). |

## F. Textwerkzeug im Zeichen-Editor

| Nr. | Was du tust | Was du siehst (Erwartung) |
|---|---|---|
| F1 | Editor öffnen, Werkzeug **Text** (T) wählen, ins Bild tippen. | Ein Fenster mit Textfeld, **Schriften** (dieselben vier wie beim Lauftext), Farbpalette und „Symbol“. „Einsetzen“ ist erst mit Text frei. |
| F2 | „Hallo“ eingeben, Original · Fett, Rot, einsetzen. | Der Text erscheint als schwebender Block (gestrichelter Rahmen), oben rechts ✗ ✎ ✓. Das Bild darunter ist noch unverändert. |
| F3 | Block ziehen (Finger oder Maus), dann Farbe in der Palette wechseln. | Der Block folgt dem Finger; die Farbe ändert sich am schwebenden Block. |
| F4 | ✎ (Ändern): Text und Schrift ändern, einsetzen. | Der Block bleibt an seiner Stelle, Text/Schrift sind neu. |
| F5 | ✓ antippen. | Der Text ist festgesetzt; **Rückgängig** nimmt ihn mit einem Schritt zurück. |
| F6 | Neuen Text einsetzen und **✗** antippen. | Der Block verschwindet ohne Spur, Rückgängig-Verlauf unverändert. |
| F7 | Text in allen vier Schriften probieren, auch „Äpfel € $ ç“ und Mini. | Alle Schriften zeigen Text; die Zeichen entsprechen dem Lauftext auf der Tafel (Vergleich mit C2/C3). |
| F8 | Langen Text eingeben (breiter als das Bild), einsetzen, nach rechts schieben, ✓. | Der Teil im Bild bleibt, der Rest wird beim Festsetzen abgeschnitten, nichts bricht. |
| F9 | „Symbol“ im Textfenster: ein Symbol wählen, Symbolfenster schließen, einsetzen. | Das Symbolfenster liegt **über** dem Editor; das Symbol erscheint als Block (mit seinen eigenen Farben) und lässt sich wie Text verschieben. |
| F10 | Text auf der Tafel senden (Animation speichern und abspielen). | Die Tafel zeigt den Text wie im Editor. |
| F11 | iPhone quer: Werkzeugleiste ansehen. | Alle Knöpfe erreichbar, nichts überlappt; beim Tippen ins Textfeld erscheint die Tastatur, das Fenster bleibt bedienbar (bitte beschreiben, falls die Tastatur das Fenster verdeckt). |

## G. Firmware: Host-/Origin-Prüfung

| Nr. | Was du tust | Was du siehst (Erwartung) |
|---|---|---|
| G1 | Alle Seiten der Oberfläche durchgehen (Lauftext, Blocktext, Bibliothek, Programme, Animationen, Ambiente, Einstellungen) und je eine Aktion senden. | Alles wie in 0.8.3; keine Meldung „Anfrage abgelehnt“. |
| G2 | Kurzbefehle (iPhone), falls eingerichtet: Kurzwahl 1 auslösen. | Funktioniert wie bisher (Kurzbefehle senden keinen Origin-Kopf). |
| G3 | Am Laptop im selben WLAN: `curl -i -H "Host: evil.example" http://192.168.4.1/api/status` (oder im Browser über einen Hostnamen, falls vorhanden). | Antwort **403** mit der Meldung „Anfrage abgelehnt …“. |
| G4 | `curl -i -X POST -H "Origin: http://evil.example" -d "text=Hi" http://192.168.4.1/api/text` | **403**; auf der Tafel ändert sich nichts. |
| G5 | Danach die Diagnose-Datei öffnen. | „abgewiesen (403)“ steht auf 2 (oder entsprechend der Zahl der Versuche). |

## H. Gesamtlauf und Messung

| Nr. | Was du tust | Was du siehst (Erwartung) |
|---|---|---|
| H1 | Lauftext, Blocktext, Animation, Ambiente-Farbe nacheinander senden. | Alles erscheint wie in 0.8.3. |
| H2 | Ein Programm starten und beenden; danach Kurzwahl antippen. | Programm läuft und endet; Kurzwahl wie gewohnt. |
| H3 | **Messung (offen aus 0.8.3, J9):** so viele Animationen speichern, wie das Limit zulässt (bis 40), dabei Heap und freien Dateisystemplatz in der Diagnose festhalten. | Werte in „Messwerte“ eintragen; sie entscheiden, ob die 40er-Grenze angehoben wird. |
| H4 | Am Ende die Diagnose-Datei, die RAM-Datei und `http://192.168.4.1/api/http.txt` speichern; die beiden Heap-Werte unter „Messwerte“ eintragen. | Keine ungeplanten Neustarts, keine Fehler; der kleinste freie Heap in der Größenordnung von 0.7.2/0.8.3. |
| H5 | Noch offen: iPhone-Screenshots der Kurzbefehle-Konfiguration (Tafeltext, Kurzwahl, Animation). | Kommen in die Anleitung `docs/KURZBEFEHLE.md`. |

Ergebnisse, Messwerte und Bemerkungen gehören in die Excel-Datei; die Diagnose-Datei, die RAM-Datei und `http://192.168.4.1/api/http.txt` bitte wie bisher mitschicken. Bei Fehlern im Editor oder am Handy bitte Gerät, Ausrichtung (hoch/quer), App oder Safari-Tab und, wenn möglich, eine Bildschirmaufnahme dazuschreiben.
