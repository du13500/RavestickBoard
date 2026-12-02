/*
  RavestickBoard – Webcontroller für CoolLEDX-LED-Tafeln (ESP32-C3)

  Hardware:    ESP32-C3 Super Mini
  Board:       "ESP32C3 Dev Module", Arduino-ESP32 3.3.12, USB CDC On Boot: Enabled
  Bibliothek:  NimBLE-Arduino 2.5.2 (siehe RavestickBoard_Ble.h)

  WLAN:        "RavestickBoard", eigenes Passwort in den Einstellungen; ohne eigenes Passwort gilt das
               öffentliche Standardpasswort WIFI_PASSWORD (weiter unten). BOOT-Taste im Betrieb 5 s halten
               setzt auf das Standardpasswort zurück.
  Oberfläche:  http://192.168.4.1 (web/index.html, eingebettet über tools/sync_web.py)
  LED-Tafel:   CoolLEDX, GATT FFF0/FFF1; die Adresse wird in den Einstellungen gewählt und im ESP32 gespeichert.

  Herkunft und Lizenzen der Protokollquellen: docs/QUELLEN_UND_LIZENZEN.md.
  Änderungen je Version: CHANGELOG.md. Entscheidungen: docs/ENTSCHEIDUNGEN.md.

  Beim Start wird nichts an die Tafel gesendet. Diagnosedaten liegen nur im RAM.
*/

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "RavestickBoard_Ble.h"   // NimBLE-Arduino (statt Bluedroid), siehe Kopf dieser Datei
#include <cstring>
#include <strings.h>
#include <memory>   // std::unique_ptr in libraryBegin
#include <new>      // std::nothrow
#include <esp_system.h>
#include <esp_random.h>   // esp_random() fuer die Startkennung (IDF 5: nicht mehr in esp_system.h)
#include <esp_timer.h>
#include <esp_wifi.h>
#include <esp_ota_ops.h>
#include <Preferences.h>
#include <LittleFS.h>
#include "RavestickBoard_WebUI.h"
#include "RavestickBoard_Assets.h"

// Benannte Typen stehen VOR ihren Funktionen, damit die von der Arduino-IDE erzeugten Prototypen
// keinen unbekannten Typ sehen.
enum Job : uint8_t { NONE, TEXT, BRIGHTNESS, PAGE, SPEED, MODE, POWER, AMBIENCE, BAND, ANIM };
static constexpr uint8_t PAGE_LIMIT = 40;   // 40 statt 25
// Mixed text/symbol lines are constrained by their actual rendered pixel width.
static constexpr uint16_t PAGE_MIN_SECONDS = 5;

struct PageRecord {
  char line1[48];
  char line2[48];
  uint8_t layout;    // 0=Eng 14px, 1=Mini two rows, 2=Mini center, 3=Normal, 4=Bold
  uint8_t align;     // 0=left, 1=center, 2=right
  uint8_t color1;    // 3-bit RGB (1..7)
  uint8_t color2;
  uint16_t seconds;  // on-screen duration AFTER transfer completes
};

// Defined before Arduino-generated function prototypes (auto-prototype safe).
struct TextMeasure { uint32_t chars; uint32_t pixels; };
// Laufzustand beim Lesen eines Textes mit Stilmarken (Farbe/Schrift pro Zeichen).
struct TextStyle { uint8_t baseColor; uint8_t color; uint8_t baseLayout; uint8_t layout; bool tint; };
// eine LED-Tafel (Adresse "aa:bb:cc:dd:ee:ff" kleingeschrieben, Name nur ASCII).
struct SignRef { char addr[18]; char name[24]; };

bool runJob(Job job, uint8_t color, uint8_t brightness,
            const String &message, uint8_t mode, uint8_t speed,
            uint8_t pageIndex);
String jsonQuote(const String &s);
extern bool libraryReady;

static constexpr char FW_VERSION[] = "0.8.4-dev";
static constexpr char APP_NAME[] = "RavestickBoard";
static constexpr char WIFI_SSID[] = "RavestickBoard";
static constexpr char WIFI_PASSWORD[] = "Banane1248!"; // öffentliches Standardpasswort; ein eigenes wird in den Einstellungen gesetzt
// tatsaechlich benutztes Passwort (aus NVS "rbwifi"/"pw" oder Standard). Steht nie in Status, Diagnose oder Exporten.
static char wifiPassword[64] = "";
static bool wifiCustom = false;                 // true = eigenes Passwort aktiv
static uint32_t wifiPasswordChanges = 0, wifiPasswordResets = 0;
// WLAN-Empfangspuffer und Sicherheit (NVS "rbwifi", Schluessel "buf" und "sec"). Arduino-ESP32 erlaubt dem WLAN-Treiber
// 4 statische und 32 dynamische Empfangspuffer; jeder dynamische belegt so viel Heap wie das empfangene Paket (bis etwa
// 1,6 KB). Tritt ein Geraet bei oder schickt es viel auf einmal, kann der Treiber so kurzzeitig 40 KB und mehr belegen.
// "begrenzt" startet den Treiber vor Arduino mit 8 dynamischen Empfangspuffern; Arduinos eigene Initialisierung ist dann
// wirkungslos (esp_wifi_init kehrt bei bereits gestartetem Treiber sofort mit ESP_OK zurueck). Wirkt erst nach Neustart.
static constexpr int RB_WIFI_RX_STATIC = 4;
static constexpr int RB_WIFI_RX_DYNAMIC_LIMITED = 8;
static constexpr int RB_WIFI_RX_DYNAMIC_ARDUINO = 32;
static uint8_t wifiBufMode = 1;          // gespeichert: 1 = begrenzt, 0 = Arduino-Standard
static uint8_t wifiBufActive = 0;        // seit dem Start wirksam: 1 = begrenzt, 0 = Arduino-Standard
static int wifiBufInitErr = 0;           // Fehlercode der eigenen Initialisierung (0 = in Ordnung)
static uint8_t wifiSecMode = 0;          // gespeichert: 0 = WPA2, 1 = WPA2/WPA3 gemischt
static uint8_t wifiSecActive = 0;        // tatsaechlich aktiv (WPA3-Start kann auf WPA2 zurueckfallen)
static String wifiBufText();             // Kurztext fuer Diagnose und Exportkopf (Definition beim WLAN-Passwort)
// Keine Tafeladresse im Code. "Meine Tafel" liegt im NVS (Namespace "rbsign") und wird in den
// Einstellungen per Suche eingerichtet. Eine fremde Tafel gilt nur bis zum Neustart (nur im RAM).
static SignRef signMine = {};          // gespeicherte eigene Tafel; addr[0]==0: keine eingerichtet
static SignRef signActive = {};        // Tafel, an die gerade gesendet wird
static uint8_t signKind = 0;           // 0 keine Tafel, 1 Meine Tafel, 2 Fremde Tafel
static uint32_t signSwitches = 0;      // Wechsel seit Boot (Diagnose)

uint8_t pendingLayout = 0;
static constexpr uint16_t SIGN_WIDTH = 64;
static constexpr uint16_t SIGN_HEIGHT = 16;
// Provisional data budget, NOT a confirmed CoolLEDX hardware maximum.
// Last observed: 29,837 B displayed; ~31,853 B transmitted but NOT displayed.
// BLE legacy header has only 80 known format slots. Preserve that behavior.
static constexpr uint32_t MAX_IMAGE_BYTES = 30UL * 1024UL;
static constexpr uint32_t IMAGE_HEADER_BYTES = 107;
static constexpr uint32_t BYTES_PER_COLUMN = (SIGN_HEIGHT / 8) * 3;
static constexpr uint32_t MAX_COLUMNS = (MAX_IMAGE_BYTES - IMAGE_HEADER_BYTES) / BYTES_PER_COLUMN;
static constexpr uint32_t RGB_CAPACITY = MAX_COLUMNS * BYTES_PER_COLUMN;
static constexpr uint32_t PAYLOAD_CAPACITY = IMAGE_HEADER_BYTES + RGB_CAPACITY;
static constexpr size_t DATA_CHUNK = 128;

// The CoolLEDX payload is 107 header bytes followed by three
// full-width 2-byte/column bitplanes. For long texts, generate small raster
// tiles on demand instead of holding a 30-KiB image during BLE transfer.
// Short transfers and all block pages deliberately retain the proven renderer.
static constexpr size_t STREAM_THRESHOLD_BYTES = 8192;
static constexpr uint16_t STREAM_TILE_COLUMNS = 64;
static uint8_t streamHeader[IMAGE_HEADER_BYTES] = {};
static uint8_t streamTile[STREAM_TILE_COLUMNS * BYTES_PER_COLUMN] = {};
static bool streamPayload = false, streamDrawingTile = false;
static bool rb42StreamBand = false;
static bool rb43StreamBand = false;
void rb43CopyMixedSlice(size_t offset, size_t length, uint8_t *dest);
void rb42CopyBandSlice(size_t offset, size_t length, uint8_t *dest);
static uint16_t streamImageWidth = 0, streamTileStart = 0, streamTileCols = 0;
static uint16_t streamCachedTile = 0xFFFF;
static const String *streamFirstLine = nullptr, *streamSecondLine = nullptr;
static uint8_t streamLayout = 0, streamFirstColor = 7, streamSecondColor = 7;
static uint32_t streamFirstPixels = 0, streamSecondPixels = 0;
static uint32_t streamTileRenders = 0;

// ---- Gespeicherte Animation (Opcode 0x04): eingebaute Testmuster ---------------------------
// Nutzlast: 24 Byte reserviert (0), 1 Byte Frameanzahl, 2 Byte Zeit je Frame in ms (BE), danach die
// Ebene R aller Frames, dann G, dann B. Je Frame und Ebene 64 Spalten x 2 Byte (MSB = oberste Zeile).
// Rahmen, Escape, 128-Byte-Chunks und XOR sind identisch zum Lauftext, nur der Opcode ist 0x04.
// Die Tafel speichert und wiederholt die Animation selbst. Datenlimit nach Messung von Adam Schulz
// (OpenSign): 30 KiB inklusive Kopf, bei 64x16 also 79 Frames; 80 Frames lehnt die Tafel ab.
// Die Testmuster werden Byte fuer Byte beim Senden berechnet, es gibt keinen Bildpuffer.
static constexpr uint8_t  RB_ANIM_OPCODE = 0x04;
static constexpr uint16_t ANIM_HEADER_BYTES = 27;
static constexpr uint16_t ANIM_FRAME_PLANE_BYTES = SIGN_WIDTH * (SIGN_HEIGHT / 8);   // 128 je Ebene
static constexpr uint16_t ANIM_FRAME_BYTES = ANIM_FRAME_PLANE_BYTES * 3;             // 384 je Frame
static constexpr uint8_t  ANIM_MAX_FRAMES = 79;        // 27 + 79*384 = 30363 B <= 30720 B
static constexpr uint8_t  ANIM_TEST_OVER_LIMIT = 80;   // nur Grenztest: 30747 B, Fehler 0x04 erwartet
enum AnimPattern : uint8_t { ANIM_NONE = 0, ANIM_COLORS = 1, ANIM_BAR = 2, ANIM_LIMIT = 3, ANIM_FILE = 4 };   // 4 = gespeicherte Animation aus LittleFS
static constexpr uint16_t RB61_META_BYTES = 448;       // Kopf der Animationsdatei, danach folgt die Nutzlast (RavestickBoard_Anim.h)
static bool rb60AnimActive = false;
static uint8_t rb60AnimPattern = ANIM_NONE, rb60AnimFrames = 0;
static uint16_t rb60AnimMs = 0;
static uint8_t rb60PendingAnimPattern = ANIM_NONE, rb60PendingAnimFrames = 0;
static uint16_t rb60PendingAnimMs = 0;
static File rb61AnimFile;                // geoeffnete Animationsdatei waehrend des Sendeauftrags
static bool rb61ReadFailed = false;      // ein Lesezugriff auf die Animationsdatei ist beim Senden gescheitert -> Auftrag abbrechen
static uint16_t rb61PendingAnimId = 0;   // 0 = eingebautes Testmuster, sonst ID der Datei /rb-anim/a<ID>.rba
static char rb61AnimName[42] = "";
void rb61DropTemp();                     // loescht die voruebergehende Animation ("nur senden"); steht in RavestickBoard_Anim.h
static uint8_t rb61LastKind = 0;         // zuletzt erfolgreich gesendet seit dem Start: 0 unbekannt, 1 Text/Bild, 2 Animation
// ---- „auf der Tafel“ -----------------------------------------------------------------------------
// Was die Tafel gerade zeigt, soweit es ein gespeicherter Eintrag ist. Gleiche Zahlen wie die Typen der Kurzwahl:
// 1 Bibliothekseintrag (Text/Block), 2 Programm, 3 Ambiente (Farbe 1-7), 4 Animation; 0 = nichts Gespeichertes
// (Editor-Text, Seite aus dem Editor, Test). Wird erst nach einem erfolgreichen Auftrag gesetzt, in einer kleinen NVS-Notiz
// gemerkt (ueberlebt den Neustart) und im Status gemeldet. Aendern/Loeschen des Eintrags und ein Tafelwechsel loeschen sie.
static uint8_t rbOnKind = 0, rbPendKind = 0;
static bool rbTxDataStarted = false;   // die Datenpakete des laufenden Auftrags haben begonnen (ab da ist der Inhalt der Tafel unsicher)
static uint32_t rbOnId = 0, rbPendId = 0;
static void rbOnLoad();     // Definition hinter RamStage/rbPhase (Arduino setzt die Prototypen vor die erste Funktion)
static void rbOnSet(uint8_t kind, uint32_t id);
static void rbOnClear();    // Definitionen aller rbOn*-Funktionen stehen hinter RamStage/rbPhase
static void rbOnClearIf(uint8_t kind, uint32_t id);
bool rb42BandAllocated();          // Seitenband (Definition in RavestickBoard_v042.h), fuer die Diagnose
uint32_t rb42BandFails();
static void rbOnPending(uint8_t kind, uint32_t id);
static uint8_t rb60LastAck = 0xFF;       // Status der letzten gelesenen Antwort, 0xFF = keine/unlesbar
static uint16_t rb60LastAckIndex = 0;
static bool rb60AckStrict = false;       // nur Animationstest: Status != 0 macht sendPacket() falsch
// (Die Funktionen rb60NumberPixel ... rb60AckText stehen weiter unten, hinter RamStage/rbPhase; siehe Hinweis dort.)



// bounded RAM timing trace, no heap allocations or NVS writes.
// A recorded minimum is an observed checkpoint, not a full heap profiler.
enum RamStage : uint8_t {
  RT_BOOT, RT_WEB_BEGIN, RT_WEB_END, RT_STATUS_LOW,
  RT_JOB_BEGIN, RT_RENDER_BEGIN, RT_BUFFER_ALLOC, RT_RENDER_END,
  RT_BLE_BEGIN, RT_BLE_LINK, RT_BLE_READY,
  RT_TX_BEGIN, RT_TX_PROGRESS, RT_TX_END,
  RT_RELEASE_BEGIN, RT_RELEASE_END, RT_JOB_END
};
struct RamSample {
  uint32_t atMs;
  uint32_t freeBytes;
  uint32_t minBytes;
  uint32_t maxBlock;
  uint16_t jobSeq;    // wraps after 65535 jobs, acceptable for one session
  uint16_t amount;    // payload bytes (or packet count for TX_PROGRESS)
  uint8_t stage;
  uint8_t wifiClients;
  uint8_t jobType;
};
static constexpr uint8_t RAM_TRACE_CAP = 64;
RamSample ramTrace[RAM_TRACE_CAP] = {};
uint8_t ramTraceNext = 0, ramTraceCount = 0;
RamSample ramLowestFree = {}, ramLowestMin = {}, ramLowestBlock = {};
bool ramHasSample = false;
uint32_t ramJobSeq = 0, ramActiveJob = 0;

// ---- Hang-Waechter und Absturzspur --------------------------------------------
// Die BLE-Bibliothek wartet in writeValue(), getService() und subscribe() ohne
// Zeitlimit auf den Stack. Bricht die Tafel dabei ab, friert loop() ein: keine Webseite,
// kein Serial, kein Reset. Darum: Lebenszeichen (rbBeat) aus loop() und den BLE-Schritten;
// der 20-ms-Timer (eigener Task) loest bei RB_HANG_RESTART_MS ohne Lebenszeichen einen
// Neustart aus. Die letzte Phase steht vorher im RTC-Speicher (ueberlebt Reset, nicht Strom aus).
#ifndef RB_HANG_RESTART_MS
#define RB_HANG_RESTART_MS 25000UL   // 0 = Waechter aus
#endif
struct RbCrumb { uint32_t magic, atMs, freeBytes, minBytes, job, flags, hangMs; char phase[28]; };
RTC_NOINIT_ATTR RbCrumb rbCrumb;
static constexpr uint32_t RB_CRUMB_MAGIC = 0x52424334UL;
static volatile uint32_t rbBeat = 0;

// ---- Geraete vor dem Waechter-Neustart abmelden, Test-Ausloeser -------------------
// abort() startet hart neu, ohne dass die WLAN-Geraete etwas merken: das Handy zeigt weiter
// "verbunden", der neue AP kennt es aber nicht. Darum sendet der Waechter vor abort() ein
// Abmelden an alle Geraete (esp_wifi_deauth_sta(0)); sie melden sich danach von selbst neu an.
// RB_TEST_HANG: Entwicklungs-Ausloeser /api/test/hang (loop() bleibt absichtlich stehen),
// damit der Neustart-Ablauf ohne zufaelligen BLE-Haenger pruefbar ist. Fuer Release auf 0.
#ifndef RB_DEAUTH_BEFORE_RESTART
#define RB_DEAUTH_BEFORE_RESTART 1
#endif
// Freigabe-Schalter. RB_RELEASE 1 schaltet den Test-Ausloeser und die 20-ms-Heap-Messung
// fuer http.txt ab. Der Haenger-Waechter haengt im selben Timer, laeuft aber IMMER weiter (er ist kein Entwicklerwerkzeug).
#ifndef RB_RELEASE
#define RB_RELEASE 0
#endif
#ifndef RB_TEST_HANG
#define RB_TEST_HANG (RB_RELEASE ? 0 : 1)
#endif
#ifndef RB_DEV_SAMPLER
#define RB_DEV_SAMPLER (RB_RELEASE ? 0 : 1)
#endif
static volatile bool rbDeauthOnHang = (RB_DEAUTH_BEFORE_RESTART != 0);
static volatile uint32_t rbTestHangAt = 0;
static char rbPrevText[200] = "";
static char rbPrevShort[88] = "";
// Neustart-Meldung in der Oberflaeche. Jeder Start bekommt eine Zufallskennung (rbBootId); der Status meldet sie
// zusammen mit der Art des letzten Neustarts ("hang" = Waechter nach Haenger, "crash" = Absturz, "" = normal) und der
// Phase, in der es hing. So zeigt jedes Geraet nach einem Waechter-Neustart genau einmal, was passiert ist.
static uint32_t rbBootId = 0;
static char rbRestartKind[8] = "";
static char rbRestartPhase[28] = "";

// „auf der Tafel“ – Funktionen (Variablen und Hinweis oben)
static void rbOnLoad() {
  Preferences p;
  if (!p.begin("rbon", true)) return;
  rbOnKind = p.getUChar("k", 0); rbOnId = p.getUInt("i", 0);
  p.end();
  if (rbOnKind > 4) { rbOnKind = 0; rbOnId = 0; }
}
static void rbOnSet(uint8_t kind, uint32_t id) {
  if (kind == rbOnKind && id == rbOnId) return;
  rbOnKind = kind; rbOnId = id;
  Preferences p;
  if (!p.begin("rbon", false)) return;
  p.putUChar("k", kind); p.putUInt("i", id);
  p.end();
}
static void rbOnClear() { rbOnSet(0, 0); }
static void rbOnClearIf(uint8_t kind, uint32_t id) { if (rbOnKind == kind && rbOnId == id) rbOnClear(); }
static void rbOnPending(uint8_t kind, uint32_t id) { rbPendKind = kind; rbPendId = id; }
static void rbPhase(const char *phase) {
  const uint32_t now = millis();
  rbBeat = now;
  rbCrumb.atMs = now;
  rbCrumb.freeBytes = ESP.getFreeHeap();
  rbCrumb.minBytes = ESP.getMinFreeHeap();
  rbCrumb.job = ramActiveJob;
  strncpy(rbCrumb.phase, phase, sizeof(rbCrumb.phase) - 1);
  rbCrumb.phase[sizeof(rbCrumb.phase) - 1] = 0;
  rbCrumb.magic = RB_CRUMB_MAGIC;
}

static void rbCrumbBoot() {
  const bool valid = esp_reset_reason() != ESP_RST_POWERON && rbCrumb.magic == RB_CRUMB_MAGIC;
  if (valid) {
    char ph[sizeof(rbCrumb.phase)];
    uint8_t n = 0;
    for (; n < sizeof(ph) - 1 && rbCrumb.phase[n]; ++n) {
      const char c = rbCrumb.phase[n];
      ph[n] = (c >= 32 && c < 127) ? c : '?';
    }
    ph[n] = 0;
    const bool hang = (rbCrumb.flags & 1) != 0;
    const bool deauth = (rbCrumb.flags & 2) != 0;
    snprintf(rbPrevText, sizeof(rbPrevText),
             "Phase '%s' bei %lu ms, Auftrag %lu, frei %lu B, System-Min %lu B%s%s",
             ph, (unsigned long)rbCrumb.atMs, (unsigned long)rbCrumb.job,
             (unsigned long)rbCrumb.freeBytes, (unsigned long)rbCrumb.minBytes,
             hang ? ", vom Hang-Wächter neu gestartet" : "",
             hang ? (deauth ? ", Geräte vorher abgemeldet" : ", Geräte NICHT abgemeldet") : "");
    snprintf(rbPrevShort, sizeof(rbPrevShort), "Vorlauf: '%s' @%lu ms Job %lu%s",
             ph, (unsigned long)rbCrumb.atMs, (unsigned long)rbCrumb.job, hang ? " HANG" : "");
    strncpy(rbRestartPhase, ph, sizeof(rbRestartPhase) - 1);
    strncpy(rbRestartKind, hang ? "hang" : "", sizeof(rbRestartKind) - 1);
  }
  if (!rbRestartKind[0]) {
    const esp_reset_reason_t r = esp_reset_reason();
    if (r == ESP_RST_PANIC || r == ESP_RST_INT_WDT || r == ESP_RST_TASK_WDT || r == ESP_RST_WDT)
      strncpy(rbRestartKind, "crash", sizeof(rbRestartKind) - 1);
  }
  rbBootId = esp_random() | 1UL;   // nie 0
  rbCrumb.magic = 0;
  rbCrumb.flags = 0;
  rbCrumb.hangMs = 0;
}
uint8_t ramActiveJobType = 0;
RamSample ramJobLowestFree = {}, ramJobLowestBlock = {};
RamSample ramLastJobLowestFree = {}, ramLastJobLowestBlock = {};
uint32_t ramJobBeginMin = 0, ramLastJobBeginMin = 0, ramLastJobEndMin = 0;
uint16_t ramLastJobId = 0;
bool ramJobHasSample = false, ramLastJobHasSample = false;

const char *ramStageLabel(RamStage s) {
  switch (s) {
    case RT_BOOT: return "BOOT";
    case RT_WEB_BEGIN: return "WEB_BEGIN";
    case RT_WEB_END: return "WEB_END";
    case RT_STATUS_LOW: return "STATUS_LOW";
    case RT_JOB_BEGIN: return "JOB_BEGIN";
    case RT_RENDER_BEGIN: return "RENDER_BEGIN";
    case RT_BUFFER_ALLOC: return "BUFFER_ALLOC";
    case RT_RENDER_END: return "RENDER_END";
    case RT_BLE_BEGIN: return "BLE_BEGIN";
    case RT_BLE_LINK: return "BLE_LINK";
    case RT_BLE_READY: return "BLE_READY";
    case RT_TX_BEGIN: return "TX_BEGIN";
    case RT_TX_PROGRESS: return "TX_PROGRESS";
    case RT_TX_END: return "TX_END";
    case RT_RELEASE_BEGIN: return "RELEASE_BEGIN";
    case RT_RELEASE_END: return "RELEASE_END";
    case RT_JOB_END: return "JOB_END";
    default: return "UNKNOWN";
  }
}
const char *ramJobLabel(uint8_t job) {
  switch (job) {
    case TEXT: return "TEXT";
    case PAGE: return "PAGE";
    case BAND: return "BAND";
    case AMBIENCE: return "AMBIENCE";
    case BRIGHTNESS: return "BRIGHTNESS";
    case SPEED: return "SPEED";
    case MODE: return "MODE";
    case POWER: return "POWER";
    case ANIM: return "ANIM";
    default: return "NONE";
  }
}
// force=true stores the phase in the ring; false is used every BLE packet.
// A falling observed free-heap or system low-water mark is always preserved.
void ramTraceMark(RamStage stage, uint16_t amount = 0, bool force = true) {
  rbPhase(ramStageLabel(stage));
  RamSample s{};
  s.atMs = millis();
  s.jobSeq = (uint16_t)ramActiveJob;
  s.freeBytes = ESP.getFreeHeap();
  s.minBytes = ESP.getMinFreeHeap();
  s.maxBlock = ESP.getMaxAllocHeap();
  s.amount = amount;
  s.stage = (uint8_t)stage;
  s.wifiClients = WiFi.softAPgetStationNum();
  s.jobType = ramActiveJobType;
  const bool newMin = !ramHasSample || s.freeBytes < ramLowestFree.freeBytes ||
      s.minBytes < ramLowestMin.minBytes || s.maxBlock < ramLowestBlock.maxBlock;
  if (!ramHasSample || s.freeBytes < ramLowestFree.freeBytes) ramLowestFree = s;
  if (!ramHasSample || s.minBytes < ramLowestMin.minBytes) ramLowestMin = s;
  if (!ramHasSample || s.maxBlock < ramLowestBlock.maxBlock) ramLowestBlock = s;
  ramHasSample = true;
  // A separate per-job checkpoint minimum survives overwriting the 64-sample ring.
  // System-Min remains historical; comparison with JOB_BEGIN is explicit.
  if (stage == RT_JOB_BEGIN) {
    ramJobHasSample = true;
    ramJobLowestFree = ramJobLowestBlock = s;
    ramJobBeginMin = s.minBytes;
  } else if (ramActiveJob && ramJobHasSample) {
    if (s.freeBytes < ramJobLowestFree.freeBytes) ramJobLowestFree = s;
    if (s.maxBlock < ramJobLowestBlock.maxBlock) ramJobLowestBlock = s;
    if (stage == RT_JOB_END) {
      ramLastJobHasSample = true;
      ramLastJobId = s.jobSeq;
      ramLastJobLowestFree = ramJobLowestFree;
      ramLastJobLowestBlock = ramJobLowestBlock;
      ramLastJobBeginMin = ramJobBeginMin;
      ramLastJobEndMin = s.minBytes;
    }
  }
  if (force || newMin) {
    ramTrace[ramTraceNext] = s;
    ramTraceNext = (ramTraceNext + 1) % RAM_TRACE_CAP;
    if (ramTraceCount < RAM_TRACE_CAP) ++ramTraceCount;
  }
  if (force || (newMin && stage != RT_TX_PROGRESS)) {
    Serial.printf("[RAMTRACE] %lu ms | Job %lu (%s) | %s | frei=%lu min=%lu block=%lu WLAN=%u daten=%u\n",
      (unsigned long)s.atMs, (unsigned long)s.jobSeq, ramJobLabel(ramActiveJobType),
      ramStageLabel(stage), (unsigned long)s.freeBytes, (unsigned long)s.minBytes,
      (unsigned long)s.maxBlock, s.wifiClients, s.amount);
  }
}

// ---- Funktionen der Animation ----------------------------------------------------
// Diese Funktionen stehen bewusst HIER, hinter den Typdefinitionen (RamStage, RbCrumb) und hinter rbPhase():
// Die Arduino-IDE setzt die automatisch erzeugten Funktionsprototypen vor die ERSTE Funktionsdefinition der
// Datei. Stuenden hier Funktionen vor `enum RamStage`, kaeme der Prototyp von ramStageLabel(RamStage) vor dem
// Typ und der Sketch liesse sich nicht uebersetzen. Vor der ersten Funktion
// duerfen nur Konstanten, Variablen und Typen stehen.
// Farbe (Bits R=4, G=2, B=1; 0 = aus) eines Pixels. Die Muster sind bewusst einfach, damit man auf der
// Tafel Reihenfolge (Spalten/Zeilen), Farbebenen, Tempo und Frame-Grenze sofort erkennt:
//  Farben: Frame f fuellt das ganze Feld mit Farbe f+1 (7 Frames); die Nummer steht in Schwarz (aus).
//  Balken: weisser Balken, 4 Spalten breit, wandert von links nach rechts; oben links ein roter, unten
//          rechts ein blauer Eckpixel (Ausrichtung); die Nummer steht in Gruen.
//  Grenze: dasselbe mit Balkenfarbe, die alle 8 Frames durch sechs Farben (ohne Weiss) wechselt; die
//          Nummer steht in Weiss.
// Jedes Frame zeigt seine Nummer f+1 zweistellig in der Mitte (Ziffern 3x5, doppelt gross,
// 14 x 10 Pixel). Die Nummer liegt ueber dem Balken, die Eckpixel liegen ausserhalb.
static const uint8_t RB60_DIGITS[10][5] = {
  {7,5,5,5,7}, {2,6,2,2,7}, {7,1,7,4,7}, {7,1,7,1,7}, {5,5,7,1,1},
  {7,4,7,1,7}, {7,4,7,5,7}, {7,1,1,2,2}, {7,5,7,5,7}, {7,5,7,1,7}
};
static constexpr uint8_t RB60_NUM_COL0 = 25, RB60_NUM_ROW0 = 3;   // linke obere Ecke der Nummer (14 x 10)

static bool rb60NumberPixel(uint8_t number, uint8_t col, uint8_t row) {
  if (col < RB60_NUM_COL0 || col >= RB60_NUM_COL0 + 14 || row < RB60_NUM_ROW0 || row >= RB60_NUM_ROW0 + 10) return false;
  const uint8_t gx = (uint8_t)(col - RB60_NUM_COL0), gy = (uint8_t)((row - RB60_NUM_ROW0) / 2);
  if (gx >= 6 && gx < 8) return false;                       // Luecke zwischen den Ziffern
  const bool second = gx >= 8;
  const uint8_t digit = second ? (uint8_t)(number % 10) : (uint8_t)((number / 10) % 10);
  const uint8_t lx = (uint8_t)((second ? gx - 8 : gx) / 2);  // 0..2
  return ((RB60_DIGITS[digit][gy] >> (2 - lx)) & 1) != 0;
}

static uint8_t rb60AnimColor(uint8_t pattern, uint8_t frames, uint8_t f, uint8_t col, uint8_t row) {
  if (rb60NumberPixel((uint8_t)(f + 1), col, row))
    return pattern == ANIM_COLORS ? 0 : pattern == ANIM_BAR ? 2 : 7;
  if (pattern == ANIM_COLORS) return f < 7 ? (uint8_t)(f + 1) : 0;
  if (!frames) return 0;
  const uint16_t x0 = (uint16_t(f) * SIGN_WIDTH) / frames;
  if (col >= x0 && col < x0 + 4) return pattern == ANIM_LIMIT ? (uint8_t)((f / 8) % 6 + 1) : 7;
  if (col == 0 && row == 0) return 4;
  if (col == SIGN_WIDTH - 1 && row == SIGN_HEIGHT - 1) return 1;
  return 0;
}

static uint8_t rb60AnimByte(uint8_t pattern, uint8_t frames, uint8_t plane, uint8_t f, uint8_t col, uint8_t rowByte) {
  const uint8_t bit = plane == 0 ? 4 : plane == 1 ? 2 : 1;
  uint8_t out = 0;
  for (uint8_t b = 0; b < 8; ++b)
    out = (uint8_t)((out << 1) | ((rb60AnimColor(pattern, frames, f, col, (uint8_t)(rowByte * 8 + b)) & bit) ? 1 : 0));
  return out;
}

// Liefert die Nutzlastbytes [offset, offset+length) in Sendereihenfolge.
static void rb60CopyAnimSlice(size_t offset, size_t length, uint8_t *dest) {
  if (rb60AnimPattern == ANIM_FILE) {   // Nutzlast liegt unveraendert in der Datei, hinter dem 448-Byte-Kopf
    memset(dest, 0, length);
    // Ein gescheiterter Lesezugriff darf nie als Nullen zur Tafel gehen: Merker setzen, runJob bricht ab (Befund M1).
    if (!(rb61AnimFile && rb61AnimFile.seek(RB61_META_BYTES + offset) && rb61AnimFile.read(dest, length) == (int)length)) rb61ReadFailed = true;
    return;
  }
  const size_t planeBytes = size_t(rb60AnimFrames) * ANIM_FRAME_PLANE_BYTES;
  for (size_t i = 0; i < length; ++i) {
    const size_t pos = offset + i;
    if (pos < 24) { dest[i] = 0; continue; }
    if (pos == 24) { dest[i] = rb60AnimFrames; continue; }
    if (pos == 25) { dest[i] = rb60AnimMs >> 8; continue; }
    if (pos == 26) { dest[i] = rb60AnimMs & 0xFF; continue; }
    const size_t image = pos - ANIM_HEADER_BYTES;
    if (!planeBytes || image >= planeBytes * 3) { dest[i] = 0; continue; }
    const uint8_t plane = (uint8_t)(image / planeBytes);
    const size_t within = image % planeBytes;
    const uint8_t f = (uint8_t)(within / ANIM_FRAME_PLANE_BYTES);
    const size_t inFrame = within % ANIM_FRAME_PLANE_BYTES;
    dest[i] = rb60AnimByte(rb60AnimPattern, rb60AnimFrames, plane, f, (uint8_t)(inFrame / 2), (uint8_t)(inFrame % 2));
  }
}

// Gueltige Parameter vorausgesetzt (queueAnimTest prueft sie); Rueckgabe = Nutzlaenge in Byte.
static size_t rb60PrepareAnim(uint8_t pattern, uint8_t frames, uint16_t ms) {
  if (pattern < ANIM_COLORS || pattern > ANIM_LIMIT || frames < 2 || frames > ANIM_TEST_OVER_LIMIT || !ms) return 0;
  if (frames > ANIM_MAX_FRAMES && pattern != ANIM_LIMIT) return 0;
  rb60AnimActive = true;
  rb60AnimPattern = pattern; rb60AnimFrames = frames; rb60AnimMs = ms;
  return size_t(ANIM_HEADER_BYTES) + size_t(frames) * ANIM_FRAME_BYTES;
}

static const char *rb60AnimName(uint8_t pattern) {
  return pattern == ANIM_COLORS ? "Farben" : pattern == ANIM_BAR ? "Balken" : pattern == ANIM_LIMIT ? "Grenztest" : "?";
}

// Antwort der Tafel: 01 | Laenge(2) | Befehl 00 Paketnr(2) Status | 03, mit Escape (02 x -> x-4).
// Rueckgabe 0 = gelesen, -1 = Rahmen oder Laenge unplausibel. Status 0 = ok, 6 = Pruefsummenfehler.
// Gegen 2979 echte Antworten der eigenen Tafel (alle Befehl 0x02, Status 0) und die Beschreibung im
// OpenSign-Protokollbuch geprueft.
static int rb60ParseAck(const uint8_t *d, size_t n, uint8_t &cmd, uint16_t &idxOut, uint8_t &status) {
  if (n < 6 || d[0] != 0x01 || d[n - 1] != 0x03) return -1;
  uint8_t dec[16];
  size_t m = 0;
  for (size_t i = 1; i + 1 < n; ++i) {
    uint8_t b = d[i];
    if (b == 0x02) {
      if (i + 2 >= n || d[i + 1] < 5 || d[i + 1] > 7) return -1;
      b = (uint8_t)(d[++i] - 4);
    }
    if (m >= sizeof(dec)) return -1;
    dec[m++] = b;
  }
  if (m < 7 || size_t((uint16_t(dec[0]) << 8) | dec[1]) != m - 2) return -1;
  cmd = dec[2];
  idxOut = (uint16_t(dec[4]) << 8) | dec[5];
  status = dec[m - 1];
  return 0;
}

static const char *rb60AckText(uint8_t status) {
  switch (status) {
    case 0x00: return "in Ordnung";
    case 0x01: return "Übertragung fehlgeschlagen";
    case 0x02: return "Gerätefehler";
    case 0x03: return "Datenfehler";
    case 0x04: return "Datenlänge zu groß";
    case 0x05: return "Datenkennung falsch";
    case 0x06: return "Prüfsummenfehler";
    default: return "unbekannter Code";
  }
}
// ---- Ende Animation

WebServer web(80);

// HTTP profiler retained from A/B; compile-time controlled instrumentation.
// Records URL paths only (no query strings, POST bodies, credentials or device MACs).
// A periodic esp_timer callback samples heap during synchronous HTTP sends, even
// when web.handleClient() is blocked. The timer has no own FreeRTOS task/stack.
// A 20 ms sample can still miss shorter peaks; the system min is historical.
static constexpr uint8_t HTTP_TRACE_CAP = 32;
struct HttpTraceRecord {
  uint32_t beginMs, durationMs;
  uint32_t freeBefore, freeAfter, sampledLowFree;
  uint32_t blockBefore, blockAfter, sampledLowBlock;
  uint32_t systemMinBefore, systemMinAfter;
  uint16_t status;
  uint8_t clients;
  char method;
  char path[52];
};
static HttpTraceRecord httpTrace[HTTP_TRACE_CAP] = {};
static uint8_t httpTraceNext = 0, httpTraceCount = 0;
static HttpTraceRecord httpInFlight = {};
static bool httpActive = false;
static portMUX_TYPE httpTraceMux = portMUX_INITIALIZER_UNLOCKED;
static esp_timer_handle_t httpTimer = nullptr;
static uint32_t httpIdleLowFree = UINT32_MAX, httpIdleLowBlock = UINT32_MAX;
static uint32_t httpIdleLowAtMs = 0;
static uint8_t httpIdleLowClients = 0;
static volatile uint8_t httpClientsCached = 0;
static uint32_t httpSamples = 0;
// Aggregates survive the fixed-size ring rolling over while 20 reloads are tested.
// Buckets: HTML /, unknown 404, /api/*, icon, other.
struct HttpBucket {
  uint32_t count, responses200, responses304, responses404;
  uint32_t lowestSampledFree, lowestSampledBlock, longestMs, systemMinDrops;
};
static HttpBucket httpBuckets[5] = {};
// Snapshot worst cases outside the 32-request ring; no dynamic allocations.
static HttpTraceRecord httpSlowest = {}, httpLowestHeap = {}, httpLargestMinDrop = {};
static uint32_t httpLowestUnattributedSystemMin = UINT32_MAX;
static uint32_t httpLowestUnattributedAtMs = 0;
static uint8_t httpLowestUnattributedClients = 0;
static uint32_t httpLastSeenSystemMin = UINT32_MAX;
// Zu jedem Abfall ausserhalb einer Anfrage merken, welche Anfrage zuletzt endete, wie lange das her war
// und wie hoch das Minimum davor stand. Pfad nur als Name, keine Query.
static uint32_t httpLastEndMs = 0;
static char httpLastEndPath[28] = "";
static char httpUnattribPath[28] = "";
static uint32_t httpUnattribSinceEndMs = 0, httpUnattribPrevMin = 0;

static const char * const httpBucketNames[5] = {"/", "404", "/api/*", "icon", "other"};

static void httpSampleTimer(void *) {
#if RB_HANG_RESTART_MS
  {
    const uint32_t beat = rbBeat;
    const uint32_t gap = millis() - beat;
    if (beat && gap > RB_HANG_RESTART_MS) {
      // loop() lebt nicht mehr: Spur setzen und hart neu starten (abort umgeht Shutdown-Handler,
      // die bei haengendem BLE-Stack selbst blockieren koennten).
      rbCrumb.flags |= 1;
      rbCrumb.hangMs = gap;
      rbCrumb.magic = RB_CRUMB_MAGIC;
#if RB_DEAUTH_BEFORE_RESTART
      if (rbDeauthOnHang) {
        rbCrumb.flags |= 2;
        esp_wifi_deauth_sta(0);                 // aid 0 = alle verbundenen Geraete abmelden
        vTaskDelay(pdMS_TO_TICKS(250));         // Zeit, damit die Abmeldung gesendet wird
      }
#endif
      abort();
    }
  }
#endif
#if RB_DEV_SAMPLER   // ab hier nur Entwickler-Messung; der Waechter oben bleibt in jedem Build
  const uint32_t freeBytes = ESP.getFreeHeap();
  const uint32_t block = ESP.getMaxAllocHeap();
  const uint32_t sysMin = ESP.getMinFreeHeap();
  portENTER_CRITICAL(&httpTraceMux);
  if (!httpActive && sysMin < httpLastSeenSystemMin) {
    httpLowestUnattributedSystemMin = sysMin;
    httpLowestUnattributedAtMs = millis();
    httpLowestUnattributedClients = httpClientsCached;
    httpUnattribSinceEndMs = httpLowestUnattributedAtMs - httpLastEndMs;
    httpUnattribPrevMin = (httpLastSeenSystemMin == UINT32_MAX) ? 0 : httpLastSeenSystemMin;
    memcpy(httpUnattribPath, httpLastEndPath, sizeof(httpUnattribPath));
  }
  if (sysMin < httpLastSeenSystemMin) httpLastSeenSystemMin = sysMin;
  if (httpActive) {
    if (freeBytes < httpInFlight.sampledLowFree) httpInFlight.sampledLowFree = freeBytes;
    if (block < httpInFlight.sampledLowBlock) httpInFlight.sampledLowBlock = block;
  } else {
    if (freeBytes < httpIdleLowFree) {
      httpIdleLowFree = freeBytes;
      httpIdleLowAtMs = millis();
      httpIdleLowClients = httpClientsCached;
    }
    if (block < httpIdleLowBlock) httpIdleLowBlock = block;
  }
  ++httpSamples;
  portEXIT_CRITICAL(&httpTraceMux);
#endif
}

static void httpBegin() {
  {  // die Absturzspur nennt jetzt die Route ("web:/api/library/get"), nicht mehr nur "web_handler"
    char ph[28];
    snprintf(ph, sizeof(ph), "web:%s", web.uri().c_str());
    rbPhase(ph);
  }
  HttpTraceRecord r{};
  r.beginMs = millis();
  r.freeBefore = ESP.getFreeHeap();
  r.blockBefore = ESP.getMaxAllocHeap();
  r.sampledLowFree = r.freeBefore;
  r.sampledLowBlock = r.blockBefore;
  r.systemMinBefore = ESP.getMinFreeHeap();
  r.clients = WiFi.softAPgetStationNum();
  r.method = web.method() == HTTP_GET ? 'G' : web.method() == HTTP_POST ? 'P' : '?';
  r.status = 200;
  const String uri = web.uri();
  // Only ASCII path characters, no query params. A non-path character is redacted.
  uint8_t p = 0;
  for (size_t i=0; i<uri.length() && p<sizeof(r.path)-1; ++i) {
    const char c = uri[i];
    if (c=='?') break;
    if ((c>='a' && c<='z') || (c>='A' && c<='Z') ||
        (c>='0' && c<='9') || c=='/' || c=='_' || c=='-' || c=='.') r.path[p++] = c;
    else { r.path[p++] = '_'; }
  }
  if (!p) { r.path[0] = '/'; r.path[1] = '\0'; }
  portENTER_CRITICAL(&httpTraceMux);
  httpInFlight = r;
  httpActive = true;
  portEXIT_CRITICAL(&httpTraceMux);
}

static void httpSetStatus(uint16_t code) {
  portENTER_CRITICAL(&httpTraceMux);
  if (httpActive) httpInFlight.status = code;
  portEXIT_CRITICAL(&httpTraceMux);
}

static void httpEnd() {
  rbPhase("idle");
  const uint32_t freeBytes = ESP.getFreeHeap();
  const uint32_t block = ESP.getMaxAllocHeap();
  const uint32_t systemMin = ESP.getMinFreeHeap();
  const uint32_t finishedMs = millis();
  HttpTraceRecord done;
  portENTER_CRITICAL(&httpTraceMux);
  if (freeBytes < httpInFlight.sampledLowFree) httpInFlight.sampledLowFree = freeBytes;
  if (block < httpInFlight.sampledLowBlock) httpInFlight.sampledLowBlock = block;
  httpInFlight.freeAfter = freeBytes;
  httpInFlight.blockAfter = block;
  httpInFlight.systemMinAfter = systemMin;
  if (systemMin < httpLastSeenSystemMin) httpLastSeenSystemMin = systemMin;
  httpInFlight.durationMs = finishedMs - httpInFlight.beginMs;
  done = httpInFlight;
  httpLastEndMs = finishedMs;
  strncpy(httpLastEndPath, done.path, sizeof(httpLastEndPath) - 1);
  httpLastEndPath[sizeof(httpLastEndPath) - 1] = '\0';
  httpActive = false;
  httpTrace[httpTraceNext] = done;
  httpTraceNext = (httpTraceNext+1) % HTTP_TRACE_CAP;
  if (httpTraceCount < HTTP_TRACE_CAP) ++httpTraceCount;
  uint8_t bucket = 4;
  if (done.status == 404) bucket = 1;
  else if (strcmp(done.path, "/") == 0) bucket = 0;
  else if (strncmp(done.path, "/api/", 5) == 0) bucket = 2;
  else if (strstr(done.path, "icon") != nullptr) bucket = 3;
  HttpBucket &agg = httpBuckets[bucket];
  if (agg.count == 0 || done.sampledLowFree < agg.lowestSampledFree) agg.lowestSampledFree = done.sampledLowFree;
  if (agg.count == 0 || done.sampledLowBlock < agg.lowestSampledBlock) agg.lowestSampledBlock = done.sampledLowBlock;
  if (done.durationMs > agg.longestMs) agg.longestMs = done.durationMs;
  if (done.status == 200) ++agg.responses200;
  if (done.status == 304) ++agg.responses304;
  if (done.status == 404) ++agg.responses404;
  if (done.systemMinAfter < done.systemMinBefore) {
    ++agg.systemMinDrops;
    if (!httpLargestMinDrop.beginMs ||
        done.systemMinAfter < httpLargestMinDrop.systemMinAfter) httpLargestMinDrop = done;
  }
  if (!httpSlowest.beginMs || done.durationMs > httpSlowest.durationMs) httpSlowest = done;
  if (!httpLowestHeap.beginMs || done.sampledLowFree < httpLowestHeap.sampledLowFree) httpLowestHeap = done;
  ++agg.count;
  portEXIT_CRITICAL(&httpTraceMux);
  Serial.printf("[HTTPTRACE] %c %s %u %lu ms WLAN=%u heap=%lu/%lu/%lu block=%lu/%lu/%lu sysMin=%lu->%lu\n",
      done.method, done.path, done.status, (unsigned long)done.durationMs, done.clients,
      (unsigned long)done.freeBefore, (unsigned long)done.sampledLowFree,
      (unsigned long)done.freeAfter, (unsigned long)done.blockBefore,
      (unsigned long)done.sampledLowBlock, (unsigned long)done.blockAfter,
      (unsigned long)done.systemMinBefore, (unsigned long)done.systemMinAfter);
}

// ---- Antworten waehrend einer BLE-Uebertragung -------------------
// Liefe web.handleClient() nur in loop(), blockierte ein Auftrag (bis etwa 52 s bei 79 Bildern) jede Anfrage:
// das zweite Geraet saehe eine weisse Seite, und was es antippt, wuerde nach der Uebertragung nachgeholt. Deshalb ruft der
// Auftrag zwischen den BLE-Paketen hoechstens alle RB_TX_WEB_EVERY_MS einmal web.handleClient() auf. Waehrend
// rbTxActive gilt eine Sperre fuer ALLE Routen: /api/status liefert einen kleinen Status (busy), "/" eine kleine
// Warteseite, alles andere sofort 409 mit "busy":true (die Weboberflaeche wiederholt lesende Anfragen danach, schreibende
// nicht). Kein Handler der normalen Routen laeuft innerhalb des Auftrags. Risiko: Die Antwort liegt auf dem Stapel des
// laufenden Auftrags; deshalb nur Antworten mit kleinen Puffern, und die Diagnose misst den Stapel davor und danach.
// RB_WEB_DURING_BLE 0 schaltet das ab (Anfragen warten dann bis zum Ende des Auftrags).
#ifndef RB_WEB_DURING_BLE
#define RB_WEB_DURING_BLE 1
#endif
static constexpr uint32_t RB_TX_WEB_EVERY_MS = 250UL;
static volatile bool rbTxActive = false;       // true, solange loop() eine echte Datenuebertragung ausfuehrt (runJob)
// Nur echte Datenuebertragungen gelten als "Uebertragung" (Sperre, Hinweis, Antworten im Auftrag). Kurze
// Steuerbefehle (Helligkeit, Tempo, Anzeigemodus, Ein/Aus, je etwa 1,3 s) laufen ohne Sperre: Anfragen warten
// so lange, und auf keinem Geraet erscheint "Uebertragung laeuft".
static bool rbTxLongJob(Job j) { return j == TEXT || j == PAGE || j == AMBIENCE || j == BAND || j == ANIM; }
static uint32_t rbTxWebLastMs = 0;
static uint32_t rbTxWebCalls = 0;              // handleClient-Aufrufe innerhalb von Auftraegen
static uint32_t rbTxWebStatus = 0;             // davon beantwortet: kleiner Status
static uint32_t rbTxWebWait = 0;               //                    Warteseite
static uint32_t rbTxWebBusy = 0;               //                    409 "Uebertragung laeuft"
static uint32_t rbTxWebMaxMs = 0;              // laengster einzelner Aufruf (ms)
static uint32_t rbTxStackBefore = 0;           // kleinster freier Stapel direkt VOR dem ersten Aufruf seit dem Start
static uint32_t rbTxStackAfter = 0;            // kleinster freier Stapel nach dem letzten Aufruf (seit dem Start, kumulativ)
static const char RB_TX_WAIT_PAGE[] =
  "<!doctype html><html lang=\"de\"><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
  "<meta http-equiv=\"refresh\" content=\"3\"><title>RavestickBoard</title></head>"
  "<body style=\"font-family:system-ui,sans-serif;background:#11141c;color:#ecf1fa;padding:24px\"><h1 style=\"font-size:20px\">RavestickBoard</h1>"
  "<p>&Uuml;bertragung l&auml;uft &hellip; Die Seite l&auml;dt von selbst, sobald die Tafel fertig ist.</p></body></html>";
// Inhalt senden, waehrend ein Programm laeuft: Das Programm laedt alle paar Sekunden den naechsten Schritt hoch, ein
// Sendeauftrag kaeme deshalb fast immer in eine laufende Uebertragung (409). Stattdessen wird vorgemerkt, das Programm nach
// dem laufenden Schritt zu beenden; die Antwort traegt "retry":true, und die Weboberflaeche sendet nach, sobald die Tafel frei ist.
bool v042IsPlaying();
extern bool autoProgram;
extern String currentState, currentMessage;
extern Job nextJob;
static volatile bool rbProgStopReq = false;
static uint32_t rbProgStopRequests = 0;
static bool rbContentPath(const char *p) {
  static const char *const paths[] = {"/api/text", "/api/ambience", "/api/library/send", "/api/block/send", "/api/block/show",
    "/api/program/show", "/api/shortcuts/run", "/api/collections/run", "/api/anim/send", "/api/anim/test"};
  for (const char *x : paths) if (strcmp(p, x) == 0) return true;
  return false;
}
static bool rbProgramRunning() { return v042IsPlaying() || autoProgram; }
// true: Anfrage war ein Inhalt waehrend eines Programms; die Antwort (409 mit retry) ist gesendet.
static bool rbProgStopReply(const char *path) {
  if (!rbProgramRunning()) return false;
  const bool stop = strcmp(path, "/api/collections/stop") == 0;
  if (!stop && !rbContentPath(path)) return false;
  if (!rbProgStopReq) { rbProgStopReq = true; ++rbProgStopRequests; }
  web.sendHeader("Cache-Control", "no-store");
  if (stop) {
    httpSetStatus(200);
    web.send(200, "application/json; charset=utf-8", "{\"ok\":true,\"message\":\"Das Programm endet nach dem laufenden Schritt.\"}");
  } else {
    httpSetStatus(409);
    web.sendHeader("Retry-After", "2");
    web.send(409, "application/json; charset=utf-8",
             "{\"ok\":false,\"busy\":true,\"retry\":true,\"message\":\"Das Programm wird beendet. Dein Inhalt folgt gleich.\"}");
  }
  return true;
}
// Aus loop(), wenn kein Auftrag laeuft: vorgemerkten Programmstopp ausfuehren; ein schon eingereihter Programmschritt entfaellt.
void v042StopProgram();
static void rbProgStopApply() {
  if (!rbProgStopReq || currentState == "sending") return;
  rbProgStopReq = false;
  if (v042IsPlaying() && nextJob != NONE) { nextJob = NONE; currentState = "idle"; currentMessage = "Programm beendet."; }
  autoProgram = false;
  v042StopProgram();
}
static void rbTxReply(const char *path) {
  if (rbProgStopReply(path)) return;
  web.sendHeader("Cache-Control", "no-store");
  if (strcmp(path, "/api/status") == 0) {
    ++rbTxWebStatus;
    httpSetStatus(200);
    char st[140];
    snprintf(st, sizeof(st), "{\"state\":\"sending\",\"busy\":true,\"program\":%s,\"boot\":%lu,\"message\":\"Übertragung läuft …\"}",
             rbProgramRunning() ? "true" : "false", (unsigned long)rbBootId);
    web.send(200, "application/json; charset=utf-8", st);
  } else if (strcmp(path, "/") == 0) {
    ++rbTxWebWait;
    httpSetStatus(503);
    web.sendHeader("Retry-After", "3");
    web.send(503, "text/html; charset=utf-8", RB_TX_WAIT_PAGE);
  } else {
    ++rbTxWebBusy;
    httpSetStatus(409);
    web.sendHeader("Retry-After", "2");
    web.send(409, "application/json; charset=utf-8",
             "{\"ok\":false,\"busy\":true,\"message\":\"Übertragung läuft.\"}");
  }
}
// Aus den Warte-Stellen des Auftrags (sendPacket, Pausen beim Verbinden) aufgerufen. phase = Spur fuer den Waechter.
static void rbServeWebDuringTx(const char *phase) {
#if RB_WEB_DURING_BLE
  if (!rbTxActive) return;
  const uint32_t now = millis();
  if (rbTxWebLastMs && now - rbTxWebLastMs < RB_TX_WEB_EVERY_MS) return;
  rbTxWebLastMs = now;
  if (!rbTxStackBefore) rbTxStackBefore = (uint32_t)uxTaskGetStackHighWaterMark(nullptr);
  ++rbTxWebCalls;
  web.handleClient();
  const uint32_t took = millis() - now;
  if (took > rbTxWebMaxMs) rbTxWebMaxMs = took;
  rbTxStackAfter = (uint32_t)uxTaskGetStackHighWaterMark(nullptr);
  rbPhase(phase);   // httpEnd() setzt "idle"; die Spur soll weiter den Auftrag zeigen
#else
  (void)phase;
#endif
}
// Pause innerhalb eines Auftrags, in der kurz Webanfragen beantwortet werden.
static void rbTxDelay(uint32_t ms, const char *phase) {
  const uint32_t start = millis();
  for (;;) {
    rbServeWebDuringTx(phase);
    const uint32_t gone = millis() - start;
    if (gone >= ms) break;
    delay((ms - gone) > 10 ? 10 : (ms - gone));
  }
}

// Host-/Origin-Pruefung: Die Oberflaeche wird nur ueber die IP-Adresse des Zugangspunkts aufgerufen (kein DNS, kein mDNS).
// Ein Hostname im Host-Kopf deutet auf DNS-Rebinding, ein fremder Origin-Kopf auf eine Webseite im Browser des Handys, die
// Anfragen an die Tafel schickt. Ohne Origin-Kopf (Kurzbefehle, curl) wird nur der Host geprueft.
static uint32_t httpOriginRejected = 0;                 // so oft wurde seit dem Start mit 403 abgewiesen (Diagnose)
static bool rbHostIsIp(const String &h) {
  if (!h.length()) return true;
  const int colon = h.indexOf(':');
  const String ip = colon < 0 ? h : h.substring(0, colon);
  if (colon >= 0) {
    const String port = h.substring(colon + 1);
    if (!port.length() || port.length() > 5) return false;
    for (size_t i = 0; i < port.length(); ++i) if (port[i] < '0' || port[i] > '9') return false;
  }
  int groups = 1, digits = 0;
  for (size_t i = 0; i < ip.length(); ++i) {
    const char c = ip[i];
    if (c == '.') { if (!digits) return false; digits = 0; ++groups; }
    else if (c >= '0' && c <= '9') { if (++digits > 3) return false; }
    else return false;
  }
  return groups == 4 && digits > 0;
}
static bool rbOriginOk(const String &host, const String &origin) {
  if (!rbHostIsIp(host)) return false;
  if (!origin.length()) return true;
  return host.length() > 0 && origin.equals(String("http://") + host);
}
void respond(bool ok, const String &message, int status);
static bool httpOriginCheck() {
  if (rbOriginOk(web.hostHeader(), web.header("Origin"))) return true;
  ++httpOriginRejected;
  respond(false, "Anfrage abgelehnt: Die Oberfläche muss über die Adresse des Zugangspunkts aufgerufen werden.", 403);
  return false;
}

static void httpRoute(const char *path, HTTPMethod method, void (*handler)()) {
  web.on(path, method, [handler, path]() {
    httpBegin();
    if (rbTxActive) rbTxReply(path); else if (httpOriginCheck()) handler();
    httpEnd();
  });
}

// Heap-Schutz fuer lesende Anfragen, die Listen oder Eintraege liefern. Messungen zeigten, dass
// solche Antworten den freien Heap kurzzeitig um 5 bis 16 KB senken; direkt nach einem BLE-Auftrag, wenn die aufgestauten
// Anfragen von zwei Geraeten nacheinander kommen, blieben nur wenige hundert Byte. Liegt der freie Heap beim Start unter
// RB_HTTP_MIN_HEAP, antwortet die Route deshalb mit 503 und einer kurzen Meldung; die Weboberflaeche wartet und fragt
// erneut. Status, Diagnose und die Textexporte sind bewusst NICHT geschuetzt (sie muessen gerade dann erreichbar bleiben).
// Verlangt werden 22.000 Byte frei und ein zusammenhaengender Block von 8.000 Byte: Waehrend einer geschuetzten Antwort
// sank der freie Heap in Messungen noch um bis zu 10 KB unter den Startwert.
static constexpr uint32_t RB_HTTP_MIN_HEAP = 22000UL;
static constexpr uint32_t RB_HTTP_MIN_BLOCK = 8000UL;
static constexpr uint32_t RB_PAGE_MIN_HEAP = 22000UL;   // darunter liefert "/" eine kleine Warteseite statt der Oberflaeche
static uint32_t httpHeapDeferred = 0;                   // so oft wurde seit dem Start mit 503 vertagt (Diagnose)
static void httpRouteGuarded(const char *path, void (*handler)()) {
  web.on(path, HTTP_GET, [handler, path]() {
    httpBegin();
    if (rbTxActive) rbTxReply(path);
    else if (!httpOriginCheck()) {}
    else if (ESP.getFreeHeap() < RB_HTTP_MIN_HEAP || ESP.getMaxAllocHeap() < RB_HTTP_MIN_BLOCK) {
      ++httpHeapDeferred;
      web.sendHeader("Retry-After", "1");
      respond(false, "Speicher knapp, bitte gleich noch einmal versuchen.", 503);
    } else handler();
    httpEnd();
  });
}

#if RB_TEST_HANG
// Entwicklungs-Ausloeser: /api/test/hang?deauth=0|1. Antwortet zuerst, blockiert loop() ca. 2 s
// spaeter (wie der echte BLE-Haenger: keine Webseite, kein Lebenszeichen). Der Waechter startet
// dann nach RB_HANG_RESTART_MS neu.
static void onTestHang() {
  const bool de = !web.hasArg("deauth") || web.arg("deauth") != "0";
  rbDeauthOnHang = de && (RB_DEAUTH_BEFORE_RESTART != 0);
  String msg = "TEST: loop() bleibt in ca. 2 s absichtlich stehen. Abmelden vor Neustart: ";
  msg += rbDeauthOnHang ? "ja" : "nein";
  msg += ". Neustart durch den Wächter nach ca. ";
  msg += String((unsigned long)(RB_HANG_RESTART_MS / 1000UL));
  msg += " s.\n";
  web.send(200, "text/plain; charset=utf-8", msg);
  uint32_t at = millis() + 2000UL;
  if (!at) at = 1;
  rbTestHangAt = at;
}
#endif

// ---- Exporte sparsam senden ----------------
// Jede Zeile als eigenes HTTP-Stueck (String + Chunk) waeren dutzende kleine TCP-Pakete hintereinander.
// Deshalb sammelt RbExportOut die Zeilen in einem 512-Byte-Puffer auf dem Stapel und schickt erst, wenn er voll ist. Vor jedem
// Stueck wartet rbExportWaitHeap() kurz (hoechstens 250 ms), falls der freie Heap unter RB_EXPORT_MIN_HEAP liegt, damit
// WLAN noch gesendete Stuecke freigeben kann. Gilt auch fuer den Diagnosebericht (RbDiagnosticStream).
static constexpr uint32_t RB_EXPORT_MIN_HEAP = 14000UL;
static uint32_t rbExportWaits = 0;             // wie oft ein Export auf Heap gewartet hat (Diagnose)
static void rbExportWaitHeap() {
  const uint32_t start = millis();
  bool waited = false;
  while (ESP.getFreeHeap() < RB_EXPORT_MIN_HEAP && millis() - start < 250UL) { waited = true; delay(5); }
  if (waited) ++rbExportWaits;
}
struct RbExportOut {
  char buf[512];
  size_t n = 0;
  void flush() { if (n) { rbExportWaitHeap(); web.sendContent(buf, n); n = 0; } }
  void add(const char *t) {
    if (!t) return;
    size_t len = strlen(t);
    while (len) {
      if (n == sizeof(buf)) flush();
      const size_t take = (len < sizeof(buf) - n) ? len : sizeof(buf) - n;
      memcpy(buf + n, t, take); n += take; t += take; len -= take;
    }
  }
  void add(const String &t) { add(t.c_str()); }
  RbExportOut& operator+=(const char *t) { add(t); return *this; }
  RbExportOut& operator+=(const String &t) { add(t); return *this; }
};

static void onHttpTraceDownload() {
  // Also profiled itself; snapshot existing entries before streaming.
  web.sendHeader("Cache-Control", "no-store");
  web.sendHeader("Content-Disposition", String("attachment; filename=RavestickBoard_HTTP_v") + FW_VERSION + ".txt");
  web.setContentLength(CONTENT_LENGTH_UNKNOWN);
  web.send(200, "text/plain; charset=utf-8", "");
  RbExportOut out;   // gesammelt in 512-Byte-Stuecken statt Zeile fuer Zeile
  char line[240];
  out += String("HTTP/RAMTRACE ") + FW_VERSION + " | 20ms-Sampler | Zeit ms seit Boot\n";
  out += String("WLAN-Puffer: ") + wifiBufText() + " | WLAN-Sicherheit: " + (wifiSecActive ? "WPA2/WPA3" : "WPA2") + "\n";
  out += "Status 200/304/404/Fehler; Queryparameter und Request-Bodies werden nie protokolliert.\n";
  out += "Beobachtete Minima sind Stichproben, System-Minimum ist seit Boot kumulativ.\n";
  uint32_t idleFree, idleBlock, idleAt, sampleCount;
  uint8_t idleClients, count, next;
  portENTER_CRITICAL(&httpTraceMux);
  idleFree = httpIdleLowFree; idleBlock = httpIdleLowBlock;
  idleAt = httpIdleLowAtMs; idleClients = httpIdleLowClients;
  sampleCount = httpSamples; count = httpTraceCount; next = httpTraceNext;
  portEXIT_CRITICAL(&httpTraceMux);
  snprintf(line, sizeof(line), "WLAN jetzt=%u | Samples=%lu | Idle-Low-Heap=%lu bei ms %lu (WLAN %u) | Idle-Low-Block=%lu | System-Min=%lu\n",
      WiFi.softAPgetStationNum(), (unsigned long)sampleCount,
      (unsigned long)(idleFree==UINT32_MAX?0:idleFree), (unsigned long)idleAt,
      idleClients, (unsigned long)(idleBlock==UINT32_MAX?0:idleBlock),
      (unsigned long)ESP.getMinFreeHeap());
  out += line;
  out += "Bucket | gesamt | 200 | 304 | 404 | Heap-Min-Sample | Block-Min-Sample | MaxDauer ms | System-Min-Drops\n";
  for (uint8_t i=0; i<5; ++i) {
    HttpBucket agg;
    portENTER_CRITICAL(&httpTraceMux);
    agg = httpBuckets[i];
    portEXIT_CRITICAL(&httpTraceMux);
    snprintf(line, sizeof(line), "%s | %lu | %lu | %lu | %lu | %lu | %lu | %lu | %lu\n",
      httpBucketNames[i], (unsigned long)agg.count, (unsigned long)agg.responses200,
      (unsigned long)agg.responses304, (unsigned long)agg.responses404,
      (unsigned long)agg.lowestSampledFree, (unsigned long)agg.lowestSampledBlock,
      (unsigned long)agg.longestMs, (unsigned long)agg.systemMinDrops);
    out += line;
  }
  out += "\nWorst Cases (auch nach Ring-Überlauf erhalten):\n";
  out += "Kategorie | Pfad | Dauer ms | Heap niedrig (Sample) | SystemMin vorher/nachher | WLAN\n";
  HttpTraceRecord worst[3];
  uint32_t idleSysMin, idleSysAt;
  uint8_t idleSysClients;
  portENTER_CRITICAL(&httpTraceMux);
  worst[0] = httpSlowest; worst[1] = httpLowestHeap; worst[2] = httpLargestMinDrop;
  idleSysMin = httpLowestUnattributedSystemMin;
  idleSysAt = httpLowestUnattributedAtMs;
  idleSysClients = httpLowestUnattributedClients;
  char idlePath[sizeof(httpUnattribPath)];
  memcpy(idlePath, httpUnattribPath, sizeof(idlePath));
  const uint32_t idleSince = httpUnattribSinceEndMs, idlePrev = httpUnattribPrevMin;
  portEXIT_CRITICAL(&httpTraceMux);
  const char* worstLabels[3] = {"Längste Anfrage", "Kleinster Heap in Anfrage", "System-Min-Abfall in Anfrage"};
  for (uint8_t i=0; i<3; ++i) {
    const HttpTraceRecord &s = worst[i];
    if (!s.beginMs) continue;
    snprintf(line, sizeof(line), "%s | %s | %lu | %lu | %lu/%lu | %u\n",
        worstLabels[i], s.path, (unsigned long)s.durationMs,
        (unsigned long)s.sampledLowFree, (unsigned long)s.systemMinBefore,
        (unsigned long)s.systemMinAfter, s.clients);
    out += line;
  }
  if (idleSysMin != UINT32_MAX) {
    snprintf(line, sizeof(line), "System-Min-Abfall bei inaktivem HTTP-Handler beobachtet: %lu B bei ms %lu (WLAN %u); genauer Zeitpunkt unbekannt\n",
        (unsigned long)idleSysMin, (unsigned long)idleSysAt, idleSysClients);
    out += line;
    snprintf(line, sizeof(line), "  davor Minimum %lu B; zuletzt beendete Anfrage: %s, %lu ms vorher\n",
        (unsigned long)idlePrev, idlePath[0] ? idlePath : "-", (unsigned long)idleSince);
    out += line;
  }
  out += "Hinweis: Historisches System-Minimum kann auch ausserhalb aufgezeichneter HTTP-Anfragen sinken.\n";
  out += "\nLetzte 32 Einzelanfragen (Ringpuffer):\n";
  out += "Start ms | Methode | Pfad | Status | Dauer ms | WLAN | Heap vor/min/nach | Block vor/min/nach | SystemMin vor/nach\n";
  const uint8_t start = (next + HTTP_TRACE_CAP - count) % HTTP_TRACE_CAP;
  for (uint8_t i=0; i<count; ++i) {
    HttpTraceRecord s;
    portENTER_CRITICAL(&httpTraceMux);
    s = httpTrace[(start+i) % HTTP_TRACE_CAP];
    portEXIT_CRITICAL(&httpTraceMux);
    snprintf(line, sizeof(line), "%lu | %c | %s | %u | %lu | %u | %lu/%lu/%lu | %lu/%lu/%lu | %lu/%lu\n",
        (unsigned long)s.beginMs, s.method, s.path, s.status, (unsigned long)s.durationMs,
        s.clients, (unsigned long)s.freeBefore, (unsigned long)s.sampledLowFree,
        (unsigned long)s.freeAfter, (unsigned long)s.blockBefore,
        (unsigned long)s.sampledLowBlock, (unsigned long)s.blockAfter,
        (unsigned long)s.systemMinBefore, (unsigned long)s.systemMinAfter);
    out += line;
  }
  out.flush();
  web.sendContent("");
}

static void httpStartSampler() {
  httpLastSeenSystemMin = ESP.getMinFreeHeap();
  esp_timer_create_args_t timerArgs{};
  timerArgs.callback = &httpSampleTimer;
  timerArgs.dispatch_method = ESP_TIMER_TASK;
  timerArgs.name = "rb_http_ram";
  esp_err_t rc = esp_timer_create(&timerArgs, &httpTimer);
  if (rc == ESP_OK) rc = esp_timer_start_periodic(httpTimer, 20000); // 20 ms
  if (rc != ESP_OK) Serial.printf("[HTTPTRACE] Sampler nicht gestartet: %d\n", (int)rc);
}

NimBLEClient *bleClient = nullptr;

// ---- Messung der Start-Aufteilung, WLAN-Ereignisse, Versuchsschalter ----
// RB_AP_MAX_CLIENTS: Standard 2 (Festlegung: hoechstens zwei Geraete, mehr sind nicht vorgesehen).
//                    Grund: Ein dritter WLAN-Client drueckte das System-Minimum des Heaps auf 3288 B.
//                    Die LED-Tafel zaehlt nicht mit, sie haengt per BLE und nicht im WLAN.
// RB_LAZY_BLE_INIT : Standard 0 (BLE beim Start, wie bisher). 1 = Versuch: BLE erst beim
//                    ersten Auftrag starten. Nur zum Messen; das WLAN ist dann schon aktiv.
#ifndef RB_AP_MAX_CLIENTS
#define RB_AP_MAX_CLIENTS 2
#endif
#ifndef RB_LAZY_BLE_INIT
#define RB_LAZY_BLE_INIT 0
#endif
// Vor-Scan. Vor jedem NEUEN Verbindungsaufbau lauscht der ESP kurz nach der Tafel
// (passiv, bricht beim Treffer sofort ab). Wird sie nicht gesehen, gibt es keinen Verbindungs-
// versuch: bleClient->connect() kehrte bei ausgeschalteter Tafel nicht rechtzeitig zurueck
// (Hang-Waechter nach 25 s). 0 = Vor-Scan aus.
#ifndef RB_PRESCAN
#define RB_PRESCAN 1
#endif
#ifndef RB_PRESCAN_S
#define RB_PRESCAN_S 3          // Hoechstdauer in ganzen Sekunden (BLE-Bibliothek rechnet in Sekunden)
#endif

struct BootRamMark { const char *label; uint32_t atMs, freeBytes, maxBlock, minBytes; };
static constexpr uint8_t BOOT_RAM_CAP = 12;
static BootRamMark bootRam[BOOT_RAM_CAP];
static uint8_t bootRamCount = 0;
static uint32_t sketchSizeCached = 0;   // einmal beim Start; ESP.getSketchSize() prueft das Flash-Image
static uint32_t sketchSizeMs = 0;
static bool bleStackReady = false;
// Ergebnis des letzten Verbindungsaufbaus fuer die Anzeige: 0 unbekannt, 1 Tafel erreicht, 2 nicht erreicht.
static uint8_t bleLast = 0;
static int scanLastRssi = 0;
static uint32_t scanLastMs = 0;

static void bootRamMark(const char *label) {
  const uint32_t f = ESP.getFreeHeap(), b = ESP.getMaxAllocHeap(), m = ESP.getMinFreeHeap();
  Serial.printf("[RAM] %s: frei=%lu B, größter Block=%lu B, System-Min=%lu B (%lu ms)\n",
                label, (unsigned long)f, (unsigned long)b, (unsigned long)m, (unsigned long)millis());
  if (bootRamCount < BOOT_RAM_CAP) {
    BootRamMark &r = bootRam[bootRamCount++];
    r.label = label; r.atMs = millis(); r.freeBytes = f; r.maxBlock = b; r.minBytes = m;
  }
}

static bool bleEnsureInit() {
  if (bleStackReady) return true;
#if RB_LAZY_BLE_INIT
  bootRamMark("Vor BLE-Init (spät)");
#endif
  NimBLEDevice::init("");
  NimBLEDevice::setMTU(247);
  bleClient = NimBLEDevice::createClient();
  bleStackReady = (bleClient != nullptr);
  bootRamMark("Nach BLE-Init");
  return bleStackReady;
}

// WLAN-Ereignisse kommen aus dem Event-Task: dort nur Messwerte in einen kleinen Ring
// schreiben; die Ausgabe ins Diagnose-Log passiert in loop().
struct WifiEvtMark { uint32_t atMs, freeBytes, maxBlock, minBytes; uint8_t kind; };
static constexpr uint8_t WIFI_EVT_CAP = 24;
static WifiEvtMark wifiEvt[WIFI_EVT_CAP];
static volatile uint32_t wifiEvtTotal = 0;
static uint32_t wifiEvtLogged = 0;
static portMUX_TYPE wifiEvtMux = portMUX_INITIALIZER_UNLOCKED;

static const char *wifiEvtLabel(uint8_t kind) {
  switch (kind) {
    case 1: return "AP gestartet";
    case 2: return "AP gestoppt";
    case 3: return "Station verbunden";
    case 4: return "Station getrennt";
    case 5: return "IP vergeben";
    default: return "?";
  }
}

// Die letzten drei Bytes der MAC-Adresse und das Signal jeder verbundenen
// Station, damit sich in der Diagnose erkennen laesst, ob zwei Geraete oder ein Geraet doppelt verbunden ist. Nie die ganze Adresse.
static String rbStationEnds() {
  wifi_sta_list_t list;
  memset(&list, 0, sizeof(list));
  if (esp_wifi_ap_get_sta_list(&list) != ESP_OK) return String("?");
  String out;
  for (int i = 0; i < list.num && i < ESP_WIFI_MAX_CONN_NUM; ++i) {
    char b[28];
    snprintf(b, sizeof(b), "%02x:%02x:%02x (%d dBm)", list.sta[i].mac[3], list.sta[i].mac[4], list.sta[i].mac[5], (int)list.sta[i].rssi);
    if (i) out += ", ";
    out += b;
  }
  return out.length() ? out : String("-");
}

static void wifiEventMark(arduino_event_id_t event) {
  uint8_t kind = 0;
  switch (event) {
    case ARDUINO_EVENT_WIFI_AP_START: kind = 1; break;
    case ARDUINO_EVENT_WIFI_AP_STOP: kind = 2; break;
    case ARDUINO_EVENT_WIFI_AP_STACONNECTED: kind = 3; break;
    case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED: kind = 4; break;
    case ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED: kind = 5; break;
    default: return;
  }
  WifiEvtMark m;
  m.atMs = millis(); m.freeBytes = ESP.getFreeHeap(); m.maxBlock = ESP.getMaxAllocHeap();
  m.minBytes = ESP.getMinFreeHeap(); m.kind = kind;
  portENTER_CRITICAL(&wifiEvtMux);
  wifiEvt[wifiEvtTotal % WIFI_EVT_CAP] = m;
  wifiEvtTotal = wifiEvtTotal + 1;
  portEXIT_CRITICAL(&wifiEvtMux);
}
volatile uint32_t notifyCount = 0;

// Correction 2: Never reserve ~122 KiB of image data at boot.
// Use ONE temporary, exactly sized allocation per text/page transfer.
// The pixel bitmap is written directly into the payload after its 107-byte header.
uint8_t *textPayload = nullptr;
uint8_t *pixelData = nullptr;

bool allocateRenderBuffer(uint32_t rgbBytes) {
  free(textPayload);
  textPayload = nullptr;
  pixelData = nullptr;
  if (rgbBytes == 0 || rgbBytes > RGB_CAPACITY || IMAGE_HEADER_BYTES + rgbBytes > MAX_IMAGE_BYTES) return false;
  const size_t needed = 107UL + rgbBytes;
  ramTraceMark(RT_RENDER_BEGIN, (uint16_t)needed);
  textPayload = static_cast<uint8_t *>(malloc(needed));
  if (!textPayload) {
    Serial.printf("[RAM] Bildpuffer %u B fehlgeschlagen; frei=%u B, größter Block=%u B\n",
                  (unsigned)needed, (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
    return false;
  }
  pixelData = textPayload + 107;
  memset(textPayload, 0, needed);
  ramTraceMark(RT_BUFFER_ALLOC, (uint16_t)needed);
  Serial.printf("[RAM] Bildpuffer %u B reserviert; frei=%u B\n",
                (unsigned)needed, (unsigned)ESP.getFreeHeap());
  return true;
}

struct RenderBufferCleanup {
  ~RenderBufferCleanup() {
    if (textPayload) ramTraceMark(RT_RELEASE_BEGIN);
    free(textPayload);
    textPayload = nullptr;
    pixelData = nullptr;
    streamPayload = false;
    rb42StreamBand = false;
    rb43StreamBand = false;
    rb60AnimActive = false;
    if (rb61AnimFile) rb61AnimFile.close();
    rb61DropTemp();
    streamDrawingTile = false;
    streamFirstLine = streamSecondLine = nullptr;
    streamCachedTile = 0xFFFF;
    ramTraceMark(RT_RELEASE_END);
  }
};

// Lauftext is decoded as a stream. No 600-character buffer or hard
// character limit is required; only the rendered data budget is enforced.

// The block editor lives only in RAM; library entries persist in LittleFS.
// NVS Preferences deliberately unused for the volatile block editor.
PageRecord boardPages[PAGE_LIMIT] = {};
uint8_t pageCount = 1;
uint8_t currentPage = 0;
bool autoProgram = false;
uint8_t autoNextPage = 0;
uint32_t autoNextAtMs = 0;
uint32_t pageShows = 0;
uint32_t autoCycles = 0;
uint32_t pageSaveCount = 0;
uint8_t pendingPage = 0;


// 5x7 font; y is doubled to occupy 14 of the 16 LED rows.
struct Glyph { uint32_t code; uint8_t rows[7]; };
static const Glyph FONT[] = {
  {' ', {0,0,0,0,0,0,0}},
  {'A', {14,17,17,31,17,17,17}},
  {'B', {30,17,17,30,17,17,30}},
  {'C', {15,16,16,16,16,16,15}},
  {'D', {30,17,17,17,17,17,30}},
  {'E', {31,16,16,30,16,16,31}},
  {'F', {31,16,16,30,16,16,16}},
  {'G', {15,16,16,23,17,17,15}},
  {'H', {17,17,17,31,17,17,17}},
  {'I', {31,4,4,4,4,4,31}},
  {'J', {7,2,2,2,18,18,12}},
  {'K', {17,18,20,24,20,18,17}},
  {'L', {16,16,16,16,16,16,31}},
  {'M', {17,27,21,21,17,17,17}},
  {'N', {17,25,21,19,17,17,17}},
  {'O', {14,17,17,17,17,17,14}},
  {'P', {30,17,17,30,16,16,16}},
  {'Q', {14,17,17,17,21,18,13}},
  {'R', {30,17,17,30,20,18,17}},
  {'S', {15,16,16,14,1,1,30}},
  {'T', {31,4,4,4,4,4,4}},
  {'U', {17,17,17,17,17,17,14}},
  {'V', {17,17,17,17,17,10,4}},
  {'W', {17,17,17,21,21,21,10}},
  {'X', {17,17,10,4,10,17,17}},
  {'Y', {17,17,10,4,4,4,4}},
  {'Z', {31,1,2,4,8,16,31}},
  {'0', {14,17,19,21,25,17,14}},
  {'1', {4,12,4,4,4,4,14}},
  {'2', {14,17,1,2,4,8,31}},
  {'3', {30,1,1,14,1,1,30}},
  {'4', {2,6,10,18,31,2,2}},
  {'5', {31,16,16,30,1,1,30}},
  {'6', {14,16,16,30,17,17,14}},
  {'7', {31,1,2,4,8,8,8}},
  {'8', {14,17,17,14,17,17,14}},
  {'9', {14,17,17,15,1,1,14}},
  {'!', {4,4,4,4,4,0,4}},
  {'?', {14,17,1,2,4,0,4}},
  {'.', {0,0,0,0,0,12,12}},
  {',', {0,0,0,0,4,4,8}},
  {':', {0,4,4,0,4,4,0}},
  {'-', {0,0,0,31,0,0,0}},
  {'+', {0,4,4,31,4,4,0}},
  {'/', {1,1,2,4,8,16,16}},
  {'\'', {4,4,8,0,0,0,0}},
  {'(', {2,4,8,8,8,4,2}},
  {')', {8,4,2,2,2,4,8}},
  {'%', {17,18,2,4,8,9,17}},
  {'&', {12,18,20,8,21,18,13}},
  {'#', {10,10,31,10,31,10,10}},
  {'=', {0,31,0,31,0,0,0}},
  {';', {0,4,4,0,4,4,8}},
  {'_', {0,0,0,0,0,0,31}},
  {'*', {0,21,14,31,14,21,0}},
  // Echte Kleinbuchstaben in Engschrift. 5x7 Pixel, vertikal verdoppelt.
  {'a', {0,0,14,1,15,17,15}},
  {'b', {16,16,30,17,17,17,30}},
  {'c', {0,0,15,16,16,16,15}},
  {'d', {1,1,15,17,17,17,15}},
  {'e', {0,0,14,17,31,16,14}},
  {'f', {6,8,8,30,8,8,8}},
  {'g', {0,14,17,17,15,1,14}},
  {'h', {16,16,30,17,17,17,17}},
  {'i', {4,0,12,4,4,4,14}},
  {'j', {2,0,6,2,2,18,12}},
  {'k', {16,16,18,20,24,20,18}},
  {'l', {12,4,4,4,4,4,14}},
  {'m', {0,0,26,21,21,21,21}},
  {'n', {0,0,30,17,17,17,17}},
  {'o', {0,0,14,17,17,17,14}},
  {'p', {0,30,17,17,30,16,16}},
  {'q', {0,15,17,17,15,1,1}},
  {'r', {0,0,23,24,16,16,16}},
  {'s', {0,0,15,16,14,1,30}},
  {'t', {8,8,30,8,8,8,6}},
  {'u', {0,0,17,17,17,19,13}},
  {'v', {0,0,17,17,17,10,4}},
  {'w', {0,0,17,17,21,21,10}},
  {'x', {0,0,17,10,4,10,17}},
  {'y', {0,17,17,17,15,1,14}},
  {'z', {0,0,31,2,4,8,31}},
  {0x00E4, {10,0,14,1,15,17,15}},   // ä
  {0x00F6, {10,0,14,17,17,17,14}},  // ö
  {0x00FC, {10,0,17,17,17,19,13}},  // ü
  {0x00C4, {10,0,14,17,31,17,17}},  // Ä
  {0x00D6, {10,0,14,17,17,17,14}},  // Ö
  {0x00DC, {10,0,17,17,17,17,14}},  // Ü
  {0x00DF, {14,17,18,20,18,17,22}}, // ß
  {0x1E9E, {14,17,18,20,18,17,22}}, // ẞ: bewusst dieselbe schmale Form
  {0x2764, {0,10,31,31,31,14,4}},   // ❤
  {'$', {4,15,20,14,5,30,4}},
  {0x20AC, {6,9,28,8,28,9,6}},      // €
  {0x00C7, {15,16,16,16,16,15,4}},  // Ç
  {0x00E7, {0,15,16,16,16,15,4}},   // ç
  {0x015E, {15,16,14,1,1,30,4}},    // Ş
  {0x015F, {0,15,16,14,1,30,4}},    // ş
  {0x011E, {17,15,16,16,23,17,15}}, // Ğ
  {0x011F, {17,14,17,17,15,1,14}},  // ğ
  {0x0130, {4,0,31,4,4,4,31}},      // İ
  {0x0131, {0,0,12,4,4,4,14}},      // ı
};

static const uint8_t UNKNOWN_GLYPH[7] = {14,17,1,2,4,0,4};

String jsonQuote(const String &s);

// Bounded in-RAM diagnostics. No background writes to SPIFFS or NVS.
// The BLE callback only increments counters; the main loop records events.
struct DiagnosticEvent {
  uint32_t atMs;
  char category[14];
  char details[92];
};
static constexpr uint8_t EVENT_CAPACITY = 56;
DiagnosticEvent eventRing[EVENT_CAPACITY] = {};
uint8_t eventNext = 0;
uint8_t eventCount = 0;

struct DiagnosticCounters {
  uint32_t bleAttempts = 0;
  uint32_t bleConnected = 0;
  uint32_t bleDisconnected = 0;
  uint32_t scanRuns = 0;          // Vor-Scans
  uint32_t scanSeen = 0;          //   Tafel gesehen
  uint32_t scanMissed = 0;        //   Tafel nicht gesehen, aber andere Geraete gehoert
  uint32_t scanInconclusive = 0;  //   gar nichts gehoert: ohne Aussagekraft, es wird trotzdem verbunden
  uint32_t bleWriteOK = 0;
  uint32_t bleWriteFailed = 0;
  uint32_t bleTimeouts = 0;
  uint32_t chunksSent = 0;
  uint32_t bytesSent = 0;
  uint32_t notificationsProcessed = 0;
  uint32_t ackOk = 0;       // Antwortcode der Tafel 0x00
  uint32_t ackNak = 0;      //   0x06 Pruefsummenfehler
  uint32_t ackFatal = 0;    //   0x01..0x05 und andere Fehlercodes
  uint32_t ackOther = 0;    //   Antwort nicht lesbar
  uint32_t jobsOK = 0;
  uint32_t jobsFailed = 0;
  uint32_t httpTextRequests = 0;
  uint32_t httpBrightnessRequests = 0;
  uint32_t httpRejectedRequests = 0;
  uint32_t lastJobDurationMs = 0;
  uint32_t errors = 0;
} diagnostics;

String latestError = "Kein Fehler seit Systemstart.";
uint32_t latestErrorAtMs = 0;
uint8_t knownWifiClients = 0;
volatile uint32_t notificationBytes = 0;

void diagnosticEvent(const char *category, const String &details, bool error = false) {
  DiagnosticEvent &e = eventRing[eventNext];
  e.atMs = millis();
  snprintf(e.category, sizeof(e.category), "%s", category);
  snprintf(e.details, sizeof(e.details), "%s", details.c_str());
  eventNext = (eventNext + 1) % EVENT_CAPACITY;
  if (eventCount < EVENT_CAPACITY) ++eventCount;
  if (error) {
    ++diagnostics.errors;
    latestError = String(category) + ": " + details;
    latestErrorAtMs = e.atMs;
  }
  Serial.printf("[%lu ms] [%s] %s\n", (unsigned long)e.atMs, e.category, e.details);
}

static void wifiEventDrain() {
  uint32_t total;
  portENTER_CRITICAL(&wifiEvtMux);
  total = wifiEvtTotal;
  portEXIT_CRITICAL(&wifiEvtMux);
  if (total - wifiEvtLogged > WIFI_EVT_CAP) wifiEvtLogged = total - WIFI_EVT_CAP;
  while (wifiEvtLogged != total) {
    WifiEvtMark m;
    portENTER_CRITICAL(&wifiEvtMux);
    m = wifiEvt[wifiEvtLogged % WIFI_EVT_CAP];
    portEXIT_CRITICAL(&wifiEvtMux);
    ++wifiEvtLogged;
    char buf[88];
    snprintf(buf, sizeof(buf), "%s bei %lu ms (frei %lu, Block %lu, Min %lu)", wifiEvtLabel(m.kind),
             (unsigned long)m.atMs, (unsigned long)m.freeBytes, (unsigned long)m.maxBlock, (unsigned long)m.minBytes);
    diagnosticEvent("WLAN-EVT", String(buf));
  }
}

String resetDescription() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "Einschalten / Stromversorgung";
    case ESP_RST_USB: return "USB-Reset";
    case ESP_RST_EXT: return "Externer Reset";
    case ESP_RST_JTAG: return "JTAG-Reset";
    case ESP_RST_SW: return "Software-Neustart";
    case ESP_RST_PANIC: return "Ausnahmefehler (Panic)";
    case ESP_RST_INT_WDT: return "Interrupt-Watchdog";
    case ESP_RST_TASK_WDT: return "Task-Watchdog";
    case ESP_RST_WDT: return "Watchdog-Reset";
    case ESP_RST_BROWNOUT: return "Spannungsabfall (Brownout)";
    case ESP_RST_DEEPSLEEP: return "Aufwachen aus Tiefschlaf";
    default: return String("Reset code ") + (int)esp_reset_reason();
  }
}

uint32_t appPartitionSize() {
  const esp_partition_t *p = esp_ota_get_running_partition();
  return p ? p->size : 0;
}
uint32_t appAvailable() {
  const uint32_t total = appPartitionSize(), used = sketchSizeCached;
  return total > used ? total - used : 0;
}

String uptimeText() {
  const uint32_t seconds = millis() / 1000;
  const uint32_t days = seconds / 86400;
  const uint32_t hours = (seconds % 86400) / 3600;
  const uint32_t minutes = (seconds % 3600) / 60;
  const uint32_t secs = seconds % 60;
  char temp[48];
  snprintf(temp, sizeof(temp), "%lu d %02lu:%02lu:%02lu", (unsigned long)days,
           (unsigned long)hours, (unsigned long)minutes, (unsigned long)secs);
  return String(temp);
}

// Fixed-size streaming buffer; only the current chunk is retained in heap.
// HTTP is synchronous; sendContent() may block while the TCP client reads.
class RbDiagnosticStream {
  String buffer;
public:
  RbDiagnosticStream() { buffer.reserve(448); }
  void append(const String& item) {
    if (buffer.length() && buffer.length() + item.length() > 448) flush();
    // Large event details are split rather than allocating a huge HTTP chunk.
    if (item.length() > 448) {
      for (size_t pos=0; pos<item.length(); pos+=320) {
        buffer += item.substring(pos, pos+320);
        flush();
      }
    } else {
      buffer += item;
      if (buffer.length() >= 448) flush();
    }
  }
  RbDiagnosticStream& operator+=(const String& item) { append(item); return *this; }
  RbDiagnosticStream& operator+=(const char* item) { append(String(item)); return *this; }
  RbDiagnosticStream& operator+=(char item) { buffer += item; if (buffer.length() >= 448) flush(); return *this; }
  // Defined inside the class so Arduino's .ino auto-prototyper cannot move
  // a declaration referring to RbDiagnosticStream above its definition.
  void appendJsonEscaped(const char *str) {
    if (!str) return;
    for (const unsigned char *p = (const unsigned char *)str; *p; ++p) {
      if (*p == '"' || *p == '\\') { *this += '\\'; *this += (char)*p; }
      else if (*p == '\n') *this += "\\n";
      else if (*p == '\r') *this += "\\r";
      else if (*p == '\t') *this += "\\t";
      else if (*p >= 0x20) *this += (char)*p;
    }
  }
  void flush() { if (buffer.length()) { rbExportWaitHeap(); web.sendContent(buffer); buffer = ""; } }   // kurz auf Heap warten
};

// Leave passwords, text content and BLE MAC addresses out of exported reports.
// Kleinster freier Stapel (Bytes), den der Arduino-Loop-Task seit dem Start hatte. Die Webhandler laufen in diesem Task;
// onAnimPut & Co. legen mehrere KB Puffer auf den Stapel. Wert nahe 0 = Stapelueberlauf droht (Befund M5).
static uint32_t rbStackFreeMin() { return (uint32_t)uxTaskGetStackHighWaterMark(nullptr); }
void diagnosticReportStream() {
  RbDiagnosticStream out;
  out += "RavestickBoard | Diagnose\n";
  out += "Firmware: v"; out += FW_VERSION; out += "\n";
  out += "Build: "; out += __DATE__; out += ' '; out += __TIME__; out += "\n";
  out += "Board: ESP32-C3 Super Mini (ESP32C3 Dev Module)\n";
  out += "Resetgrund: "; out += resetDescription(); out += "\n";
  out += "Laufzeit: "; out += uptimeText(); out += "\n";
  out += "Uptime ms (32 bit): "; out += String(millis()); out += "\n";
  out += "WLAN: Access Point / "; out += WIFI_SSID; out += "\n";
  out += "WLAN-Passwort: "; out += wifiCustom ? "eigenes Passwort aktiv" : "Standardpasswort (öffentlich)";
  out += " | geändert seit Start: "; out += String(wifiPasswordChanges); out += " | per BOOT-Taste zurückgesetzt: "; out += String(wifiPasswordResets); out += "\n";
  out += "WLAN-Puffer: "; out += wifiBufText(); out += "\n";
  out += "WLAN-Sicherheit: "; out += wifiSecActive ? "WPA2/WPA3" : "WPA2";
  if (wifiSecMode != wifiSecActive) out += " (WPA2/WPA3 eingestellt, Start fehlgeschlagen)";
  out += "\n";
  out += "WLAN Clients: "; out += String(WiFi.softAPgetStationNum()); out += " ["; out += rbStationEnds(); out += "]\n";
  out += "AP-IP: "; out += WiFi.softAPIP().toString(); out += "\n";
  out += "BLE verbunden (Momentaufnahme): ";
  out += (bleClient && bleClient->isConnected()) ? "ja\n" : "nein\n";
  out += "Freier Heap: "; out += String(ESP.getFreeHeap()); out += " Bytes\n";
  out += "Minimal freier Heap: "; out += String(ESP.getMinFreeHeap()); out += " Bytes\n";
  out += "Kleinster freier Stapel (Loop-Task): "; out += String(rbStackFreeMin()); out += " Bytes\n";
  // Webantworten waehrend einer Uebertragung (RB_WEB_DURING_BLE)
  out += "Webantworten in Übertragungen: "; out += RB_WEB_DURING_BLE ? "an" : "aus";
  out += " | Aufrufe "; out += String(rbTxWebCalls); out += " | Status "; out += String(rbTxWebStatus);
  out += " | Warteseite "; out += String(rbTxWebWait); out += " | 409 "; out += String(rbTxWebBusy);
  out += " | längster Aufruf "; out += String(rbTxWebMaxMs); out += " ms\n";
  out += "Stapel vor der ersten Webantwort in einer Übertragung: "; out += rbTxStackBefore ? String(rbTxStackBefore) + " Bytes" : String("noch keine");
  out += " | danach (kleinster Wert seit Start): "; out += rbTxStackAfter ? String(rbTxStackAfter) + " Bytes" : String("noch keine"); out += "\n";
  out += "Exporte: auf freien Heap gewartet: "; out += String(rbExportWaits); out += "x\n";
  out += "Größter allokierbarer Block: "; out += String(ESP.getMaxAllocHeap()); out += " Bytes\n";
  out += "Heap gesamt: "; out += String(ESP.getHeapSize()); out += " Bytes\n";
  if (ramHasSample) {
    out += "RAMTRACE niedrigste beobachtete Momentaufnahme: ";
    out += String(ramLowestFree.freeBytes); out += " Bytes bei ms ";
    out += String(ramLowestFree.atMs); out += " / ";
    out += ramStageLabel((RamStage)ramLowestFree.stage); out += " / Job ";
    out += String(ramLowestFree.jobSeq); out += "\n";
    out += "RAMTRACE niedrigstes System-Minimum beobachtet: ";
    out += String(ramLowestMin.minBytes); out += " Bytes bei ms ";
    out += String(ramLowestMin.atMs); out += " / ";
    out += ramStageLabel((RamStage)ramLowestMin.stage); out += "\n";
    out += "RAMTRACE kleinster beobachteter zusammenhängender Block: ";
    out += String(ramLowestBlock.maxBlock); out += " Bytes bei ms ";
    out += String(ramLowestBlock.atMs); out += "\n";
    out += "RAMTRACE: /api/ram.txt für Messreihe, Zeitpunkte und Jobzuordnung\n";
    if (ramLastJobHasSample) {
      out += "RAMTRACE letzter Job "; out += String(ramLastJobId);
      out += ": kleinster beobachteter Heap="; out += String(ramLastJobLowestFree.freeBytes);
      out += " B ("; out += ramStageLabel((RamStage)ramLastJobLowestFree.stage);
      out += "), kleinster Block="; out += String(ramLastJobLowestBlock.maxBlock);
      out += " B ("; out += ramStageLabel((RamStage)ramLastJobLowestBlock.stage);
      out += "), System-Min vorher/nachher="; out += String(ramLastJobBeginMin);
      out += "/"; out += String(ramLastJobEndMin); out += " B\n";
    }
  }

  out += "Flash physisch: "; out += String(ESP.getFlashChipSize()); out += " Bytes\n";
  out += "Sketch verwendet: "; out += String(sketchSizeCached); out += " Bytes\n";
  out += "App-Partition gesamt: "; out += String(appPartitionSize()); out += " Bytes\n";
  out += "App-Partition rechnerisch frei: "; out += String(appAvailable()); out += " Bytes\n";
  out += "Sketch-Größe einmal beim Start ermittelt, Dauer: "; out += String(sketchSizeMs); out += " ms\n";
  out += "AP max. Clients (Einstellung): "; out += String((int)RB_AP_MAX_CLIENTS); out += "\n";
  out += "BLE-Start: "; out += RB_LAZY_BLE_INIT ? "beim ersten Auftrag (Versuch)" : "beim Systemstart"; out += "\n";
  out += "Hang-Wächter: "; out += RB_HANG_RESTART_MS ? (String("Neustart nach ") + (unsigned long)(RB_HANG_RESTART_MS / 1000UL) + " s ohne Lebenszeichen") : String("aus"); out += "\n";
  out += "Abmelden vor Wächter-Neustart: "; out += (RB_DEAUTH_BEFORE_RESTART && rbDeauthOnHang) ? "ja" : "nein"; out += "\n";
  out += "Test-Auslöser /api/test/hang: "; out += RB_TEST_HANG ? "aktiv (nur Entwicklungsbuild)" : "aus"; out += "\n";
  out += "Build: "; out += RB_RELEASE ? "Freigabe (RB_RELEASE 1)" : "Entwicklung"; out += " | 20-ms-Heap-Messung: "; out += RB_DEV_SAMPLER ? "an" : "aus"; out += "\n";
  { const char *v = rbBleLibVersion(); out += "NimBLE-Arduino: "; out += v ? v : "Version nicht abfragbar (erst ab 2.4 vorgesehen)"; out += " (getestet: 2.5.2)\n"; }
  out += "Seitenband (Blocktext, ca. 8 KB): "; out += rb42BandAllocated() ? "angelegt" : "frei"; out += " | zu wenig Speicher seit Start: "; out += String(rb42BandFails()); out += "\n";
  out += "Absturzspur Vorlauf: "; out += rbPrevText[0] ? rbPrevText : "keine (Einschalten oder normaler Start)"; out += "\n";
  out += "LittleFS-Bibliothek: "; out += libraryReady ? "bereit" : "nicht bereit"; out += "\n";
  out += "Dateisystem: LittleFS-Bibliothek; Blockeditor-Entwurf im RAM; Diagnose-Log im RAM\n";
  out += "Seiten gespeichert: "; out += String(pageCount); out += "\n";
  out += "Seitenprogramm läuft: "; out += autoProgram ? "ja\n" : "nein\n";
  out += "Aktuelle Seite: "; out += String(currentPage + 1); out += "\n";
  out += "\nZÄHLER SEIT BOOT\n";
  out += "Tafel: "; out += signKind == 1 ? "Meine Tafel" : signKind == 2 ? "Fremde Tafel (bis Neustart)" : "keine eingerichtet";
  out += ", eigene Tafel gespeichert: "; out += signMine.addr[0] ? "ja" : "nein";
  out += ", Wechsel seit Boot: "; out += String((unsigned long)signSwitches); out += '\n';
  out += "BLE Versuche: "; out += String(diagnostics.bleAttempts); out += '\n';
  out += "BLE Erfolge: "; out += String(diagnostics.bleConnected); out += '\n';
  out += "BLE Trennungen: "; out += String(diagnostics.bleDisconnected); out += '\n';
  out += "BLE Vor-Scans: "; out += String(diagnostics.scanRuns);
  out += " (Tafel gesehen "; out += String(diagnostics.scanSeen);
  out += ", nicht gesehen "; out += String(diagnostics.scanMissed);
  out += ", ohne Aussage "; out += String(diagnostics.scanInconclusive); out += ")\n";
  if (diagnostics.scanRuns) {
    out += "Letzter Vor-Scan: "; out += String((unsigned long)scanLastMs); out += " ms";
    if (scanLastRssi) { out += ", Signal "; out += String(scanLastRssi); out += " dBm"; }
    out += "\n";
  }
  out += "Vor-Scan: "; out += RB_PRESCAN ? (String("an, höchstens ") + (int)RB_PRESCAN_S + " s") : String("aus"); out += "\n";
  out += "BLE Writes akzeptiert: "; out += String(diagnostics.bleWriteOK); out += '\n';
  out += "BLE Write-Fehler: "; out += String(diagnostics.bleWriteFailed); out += '\n';
  out += "BLE Notifications empfangen: "; out += String(notifyCount); out += '\n';
  out += "BLE Notification-Bytes: "; out += String(notificationBytes); out += '\n';
  out += "BLE-Bestätigungen empfangen: "; out += String(diagnostics.notificationsProcessed); out += '\n';
  out += "Antwortcodes der Tafel: in Ordnung="; out += String(diagnostics.ackOk);
  out += ", Prüfsummenfehler="; out += String(diagnostics.ackNak);
  out += ", Fehlercodes="; out += String(diagnostics.ackFatal);
  out += ", nicht lesbar="; out += String(diagnostics.ackOther); out += '\n';
  out += "BLE Notify-Timeouts: "; out += String(diagnostics.bleTimeouts); out += '\n';
  out += "Pakete gesendet: "; out += String(diagnostics.chunksSent); out += '\n';
  out += "BLE-Daten gesendet: "; out += String(diagnostics.bytesSent); out += " Bytes\n";
  out += "HTTP-Textaufträge: "; out += String(diagnostics.httpTextRequests); out += '\n';
  out += "HTTP-Helligkeitsaufträge: "; out += String(diagnostics.httpBrightnessRequests); out += '\n';
  out += "HTTP-Aufträge abgewiesen: "; out += String(diagnostics.httpRejectedRequests); out += '\n';
  out += "Programm durch Senden beendet (Anfragen): "; out += String(rbProgStopRequests); out += '\n';
  out += "HTTP-Anfragen wegen knappem Heap vertagt (503): "; out += String(httpHeapDeferred); out += '\n';
  out += "HTTP-Anfragen wegen Host/Origin abgewiesen (403): "; out += String(httpOriginRejected); out += '\n';
  out += "Seitenübertragungen OK: "; out += String(pageShows); out += '\n';
  out += "NVS-Seitenspeicherungen: "; out += String(pageSaveCount); out += '\n';
  out += "Automatische Seitenwechsel: "; out += String(autoCycles); out += '\n';
  out += "Jobs OK: "; out += String(diagnostics.jobsOK); out += '\n';
  out += "Jobs Fehler: "; out += String(diagnostics.jobsFailed); out += '\n';
  out += "Letzte Job-Dauer: "; out += String(diagnostics.lastJobDurationMs); out += " ms\n";
  out += "Fehler insgesamt: "; out += String(diagnostics.errors); out += '\n';
  out += "Letzter Fehler bei ms "; out += String(latestErrorAtMs); out += ": "; out += latestError; out += "\n";
  out += "\nHINWEISE\n";
  out += "BLE-Schreiberfolg und Bestätigung bedeuten nicht automatisch eine sichtbare Anzeigeänderung.\n";
  out += "Log-Ringpuffer: nur RAM; nach Stromverlust und Neustart leer.\n";
  out += "Keine Textinhalte, Zugangsdaten oder Geräteadressen im Export.\n";
  out += "Zeitstempel: Millisekunden seit letztem Start, keine Uhrzeit.\n";
  out += "\nLETZTE EREIGNISSE (ältestes zuerst)\n";
  // Avoid building a second large String for the event history.
  const uint8_t wanted = (eventCount < EVENT_CAPACITY) ? eventCount : EVENT_CAPACITY;
  const uint8_t start = (eventNext + EVENT_CAPACITY - wanted) % EVENT_CAPACITY;
  for (uint8_t i=0; i<wanted; ++i) {
    const DiagnosticEvent &e = eventRing[(start + i) % EVENT_CAPACITY];
    out += String(e.atMs); out += " ms | "; out += e.category;
    out += " | "; out += e.details; out += '\n';
  }
  out.flush();
}


void onRamTraceDownload() {
  ramTraceMark(RT_WEB_BEGIN);
  web.sendHeader("Cache-Control", "no-store");
  web.sendHeader("Content-Disposition", String("attachment; filename=RavestickBoard_RAM_v") + FW_VERSION + ".txt");
  web.setContentLength(CONTENT_LENGTH_UNKNOWN);
  web.send(200, "text/plain; charset=utf-8", "");
  RbExportOut out;   // gesammelt in 512-Byte-Stuecken statt Zeile fuer Zeile
  char line[200];
  snprintf(line, sizeof(line), "RavestickBoard RAMTRACE v%s | ms seit Boot\n", FW_VERSION);
  out += line;
  out += String("WLAN-Puffer: ") + wifiBufText() + " | WLAN-Sicherheit: " + (wifiSecActive ? "WPA2/WPA3" : "WPA2") + "\n";
  out += "Momentaufnahmen in RAM; nach Neustart verloren. Keine Texte, Passwörter oder BLE-Adressen.\n";
  out += "Speicher-Minimum (System) kann zwischen zwei Messpunkten entstanden sein.\n";
  out += "TX_PROGRESS daten = zuletzt bearbeitete Paketnummer; sonst Bild-Payload (Bytes).\n";
  snprintf(line, sizeof(line), "Uptime=%lu ms | Ring=%u/%u | WLAN=%u | aktuell frei=%lu min=%lu block=%lu | Stapel min=%lu\n",
      (unsigned long)millis(), ramTraceCount, RAM_TRACE_CAP, (unsigned)WiFi.softAPgetStationNum(),
      (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMinFreeHeap(), (unsigned long)ESP.getMaxAllocHeap(), (unsigned long)rbStackFreeMin());
  out += line;
  snprintf(line, sizeof(line), "Webantworten in Übertragungen=%lu (Status %lu, Warteseite %lu, 409 %lu) | längster Aufruf %lu ms | Stapel vorher/nachher=%lu/%lu\n",
      (unsigned long)rbTxWebCalls, (unsigned long)rbTxWebStatus, (unsigned long)rbTxWebWait, (unsigned long)rbTxWebBusy,
      (unsigned long)rbTxWebMaxMs, (unsigned long)rbTxStackBefore, (unsigned long)rbTxStackAfter);
  out += line;
  if (ramHasSample) {
    const RamSample *rs[3] = {&ramLowestFree,&ramLowestMin,&ramLowestBlock};
    const char *nm[3] = {"Niedrigster gemessener freier Heap", "Niedrigster beobachteter System-Min-Heap", "Kleinster gemessener Maxblock"};
    for (int i=0; i<3; ++i) {
      const RamSample &s=*rs[i];
      snprintf(line,sizeof(line),"%s: %lu ms | Job %lu | %s | frei=%lu | System-Min=%lu | Block=%lu | WLAN=%u\n",
        nm[i],(unsigned long)s.atMs,(unsigned long)s.jobSeq,ramStageLabel((RamStage)s.stage),
        (unsigned long)s.freeBytes,(unsigned long)s.minBytes,(unsigned long)s.maxBlock,s.wifiClients);
      out += line;
    }
  }
  if (ramLastJobHasSample) {
    snprintf(line, sizeof(line), "Letzter Job %u: Heap-Min-Messpunkt=%lu B (%s), Block-Min=%lu B (%s)\n",
      ramLastJobId, (unsigned long)ramLastJobLowestFree.freeBytes,
      ramStageLabel((RamStage)ramLastJobLowestFree.stage),
      (unsigned long)ramLastJobLowestBlock.maxBlock,
      ramStageLabel((RamStage)ramLastJobLowestBlock.stage));
    out += line;
    snprintf(line, sizeof(line), "System-Min vor/nach letztem Job: %lu / %lu B (historisch)\n",
      (unsigned long)ramLastJobBeginMin, (unsigned long)ramLastJobEndMin);
    out += line;
  }
  out += "\nSTART-AUFTEILUNG (Heap in Byte, Reihenfolge wie im setup())\nSchritt | ms | frei | größter Block | System-Min\n";
  for (uint8_t i=0; i<bootRamCount; ++i) {
    snprintf(line,sizeof(line),"%s | %lu | %lu | %lu | %lu\n", bootRam[i].label,(unsigned long)bootRam[i].atMs,
      (unsigned long)bootRam[i].freeBytes,(unsigned long)bootRam[i].maxBlock,(unsigned long)bootRam[i].minBytes);
    out += line;
  }
  snprintf(line,sizeof(line),"Sketch-Größe einmal beim Start: %lu B, Dauer %lu ms | AP max. Clients=%d | BLE-Start=%s | BLE-Stack=NimBLE (Verbindungs-Timeout %lu ms)\n",
    (unsigned long)sketchSizeCached,(unsigned long)sketchSizeMs,(int)RB_AP_MAX_CLIENTS,RB_LAZY_BLE_INIT?"spät (Versuch)":"beim Start",(unsigned long)RB_BLE_CONNECT_MS);
  out += line;
  out += String("Absturzspur Vorlauf: ") + (rbPrevText[0] ? rbPrevText : "keine (Einschalten oder normaler Start)") + "\n";
  out += "\nWLAN-EREIGNISSE (Zeitpunkt des Ereignisses selbst, älteste zuerst; Messwerte aus dem Event-Task)\nms | Ereignis | frei | größter Block | System-Min\n";
  {
    uint32_t total; WifiEvtMark copy[WIFI_EVT_CAP];
    portENTER_CRITICAL(&wifiEvtMux);
    total = wifiEvtTotal;
    for (uint8_t i=0; i<WIFI_EVT_CAP; ++i) copy[i] = wifiEvt[i];
    portEXIT_CRITICAL(&wifiEvtMux);
    const uint32_t first = total > WIFI_EVT_CAP ? total - WIFI_EVT_CAP : 0;
    for (uint32_t n=first; n<total; ++n) {
      const WifiEvtMark &m = copy[n % WIFI_EVT_CAP];
      snprintf(line,sizeof(line),"%lu | %s | %lu | %lu | %lu\n",(unsigned long)m.atMs,wifiEvtLabel(m.kind),
        (unsigned long)m.freeBytes,(unsigned long)m.maxBlock,(unsigned long)m.minBytes);
      out += line;
    }
  }
  out += "\nms | job | jobTyp | phase | daten | frei B | System-Min B | maxBlock B | WLAN-Clients\n";
  const uint8_t start = (ramTraceNext + RAM_TRACE_CAP - ramTraceCount) % RAM_TRACE_CAP;
  for (uint8_t i=0; i<ramTraceCount; ++i) {
    const RamSample &s = ramTrace[(start + i) % RAM_TRACE_CAP];
    snprintf(line,sizeof(line),"%lu | %lu | %s | %s | %u | %lu | %lu | %lu | %u\n",
      (unsigned long)s.atMs,(unsigned long)s.jobSeq,ramJobLabel(s.jobType),ramStageLabel((RamStage)s.stage),s.amount,
      (unsigned long)s.freeBytes,(unsigned long)s.minBytes,(unsigned long)s.maxBlock,s.wifiClients);
    out += line;
  }
  out.flush();
  web.sendContent("");
  ramTraceMark(RT_WEB_END);
}

void onDiagnosticsJson() {
  ramTraceMark(RT_WEB_BEGIN);
  web.sendHeader("Cache-Control", "no-store");
  web.setContentLength(CONTENT_LENGTH_UNKNOWN);
  web.send(200, "application/json; charset=utf-8", "");
  RbDiagnosticStream json;
  json += "{\"version\":\""; json += FW_VERSION;
  json += "\",\"uptime\":"; json += jsonQuote(uptimeText());
  json += ",\"reset\":"; json += jsonQuote(resetDescription());
  json += ",\"freeHeap\":"; json += String(ESP.getFreeHeap());
  json += ",\"minHeap\":"; json += String(ESP.getMinFreeHeap());
  json += ",\"minStack\":"; json += String(rbStackFreeMin());
  json += ",\"txWeb\":{\"on\":"; json += RB_WEB_DURING_BLE ? "true" : "false";
  json += ",\"calls\":"; json += String(rbTxWebCalls); json += ",\"status\":"; json += String(rbTxWebStatus);
  json += ",\"wait\":"; json += String(rbTxWebWait); json += ",\"busy\":"; json += String(rbTxWebBusy);
  json += ",\"maxMs\":"; json += String(rbTxWebMaxMs); json += ",\"stackBefore\":"; json += String(rbTxStackBefore);
  json += ",\"stackAfter\":"; json += String(rbTxStackAfter); json += '}';
  json += ",\"maxBlock\":"; json += String(ESP.getMaxAllocHeap());
  json += ",\"sketchSize\":"; json += String(sketchSizeCached);
  json += ",\"appPartitionSize\":"; json += String(appPartitionSize());
  json += ",\"appAvailable\":"; json += String(appAvailable());
  json += ",\"sketchSizeMs\":"; json += String(sketchSizeMs);
  json += ",\"apMaxClients\":"; json += String((int)RB_AP_MAX_CLIENTS);
  json += ",\"wifiCustom\":"; json += wifiCustom ? "true" : "false";   // nur ja/nein, nie das Passwort
  json += ",\"wifiBuf\":"; json += String(wifiBufMode); json += ",\"wifiBufActive\":"; json += String(wifiBufActive);
  json += ",\"wifiSec\":"; json += String(wifiSecMode); json += ",\"wifiSecActive\":"; json += String(wifiSecActive);
  json += ",\"hangDeauth\":"; json += (RB_DEAUTH_BEFORE_RESTART && rbDeauthOnHang) ? "true" : "false";
  json += ",\"testHang\":"; json += RB_TEST_HANG ? "true" : "false";
  json += ",\"hangWatchMs\":"; json += String((unsigned long)RB_HANG_RESTART_MS);
  json += ",\"prevRun\":"; json += jsonQuote(String(rbPrevText));
  json += ",\"libraryReady\":"; json += libraryReady ? "true" : "false";
  json += ",\"wifiClients\":"; json += String(WiFi.softAPgetStationNum());
  json += ",\"bleConnected\":"; json += ((bleClient && bleClient->isConnected()) ? "true" : "false");
  json += ",\"bleLast\":"; json += String((int)bleLast);
  json += ",\"bleAttempts\":"; json += String(diagnostics.bleAttempts);
  json += ",\"bleSuccess\":"; json += String(diagnostics.bleConnected);
  json += ",\"bleTimeouts\":"; json += String(diagnostics.bleTimeouts);
  json += ",\"ackOk\":"; json += String(diagnostics.ackOk);
  json += ",\"ackNak\":"; json += String(diagnostics.ackNak);
  json += ",\"ackFatal\":"; json += String(diagnostics.ackFatal);
  json += ",\"ackOther\":"; json += String(diagnostics.ackOther);
  json += ",\"writeFailures\":"; json += String(diagnostics.bleWriteFailed);
  json += ",\"notifications\":"; json += String(notifyCount);
  json += ",\"jobsOK\":"; json += String(diagnostics.jobsOK);
  json += ",\"jobsFailed\":"; json += String(diagnostics.jobsFailed);
  json += ",\"errors\":"; json += String(diagnostics.errors);
  json += ",\"pageShows\":"; json += String(pageShows);
  json += ",\"savedPages\":"; json += String(pageCount);
  json += ",\"autoProgram\":"; json += autoProgram ? "true" : "false";
  json += ",\"recent\":\"";
  const uint8_t recentCount = eventCount < 14 ? eventCount : 14;
  const uint8_t recentStart = (eventNext + EVENT_CAPACITY - recentCount) % EVENT_CAPACITY;
  for (uint8_t i=0; i<recentCount; ++i) {
    const DiagnosticEvent &e = eventRing[(recentStart+i) % EVENT_CAPACITY];
    json += String(e.atMs); json += " ms | ";
    json.appendJsonEscaped(e.category);
    json += " | ";
    json.appendJsonEscaped(e.details);
    json += "\\n";
  }
  json += '\"';
  json += ",\"lastError\":"; json += jsonQuote(latestError);
  json += "}";
  json.flush();
  web.sendContent("");
  ramTraceMark(RT_WEB_END);
}

void onDiagnosticsDownload() {
  ramTraceMark(RT_WEB_BEGIN);
  web.sendHeader("Cache-Control", "no-store");
  web.sendHeader("Content-Disposition", String("attachment; filename=RavestickBoard_Diagnose_v") + FW_VERSION + ".txt");
  web.setContentLength(CONTENT_LENGTH_UNKNOWN);
  web.send(200, "text/plain; charset=utf-8", "");
  diagnosticReportStream();
  web.sendContent("");
  ramTraceMark(RT_WEB_END);
}

void onFontJson() {
  String json;
  json.reserve(3300);
  json += '{';
  bool first = true;
  for (const Glyph &g : FONT) {
    if (!first) json += ',';
    first = false;
    json += '"'; json += String(g.code); json += "\":[";
    for (uint8_t i = 0; i < 7; i++) {
      if (i) json += ',';
      json += String(g.rows[i]);
    }
    json += ']';
  }
  json += '}';
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "application/json; charset=utf-8", json);
}

// HTML is served directly from the ESP32 flash; no filesystem upload needed.
// The full HTML/JavaScript UI is defined in RavestickBoard_WebUI.h.
// Arduino must not attempt to auto-prototype JavaScript functions.

// Decode short NVS block-page fields only; preserved for binary compatibility.
int decodeText(const String &input, uint32_t *output) {
  int count = 0;
  const uint8_t *data = reinterpret_cast<const uint8_t *>(input.c_str());
  const size_t len = input.length();
  for (size_t i = 0; i < len;) {
    uint8_t c = data[i++];
    uint32_t cp = c;
    if (c >= 0xC2 && c <= 0xDF && i < len) {
      cp = ((c & 0x1F) << 6) | (data[i++] & 0x3F);
    } else if (c >= 0xE0 && c <= 0xEF && i + 1 < len) {
      cp = ((c & 0x0F) << 12) | ((data[i] & 0x3F) << 6) | (data[i+1] & 0x3F);
      i += 2;
    } else if (c >= 0xF0 && c <= 0xF4 && i + 2 < len) {
      cp = ((c & 7) << 18) | ((data[i] & 63) << 12) | ((data[i+1] & 63) << 6) | (data[i+2] & 63);
      i += 3;
    } else if (c >= 0x80) {
      cp = '?';
    }
    if (cp == 0xFE0E) { // VS15 after banana selects our separately drawn Ravestick icon.
      if (count > 0 && output[count - 1] == 0x1F34C) output[count - 1] = 0xE34C;
      else if (count > 0 && output[count - 1] == 0x1F6F8) output[count - 1] = 0xE34D;
      continue;
    }
    if (cp == 0xFE0F) continue; // standard emoji presentation selector
    if (cp >= 0x90 && cp <= 0x9E) continue; // Stilmarken gehoeren nicht in Blockseiten
    if (cp == '\r' || cp == '\n' || cp == '\t') cp = ' ';
    if (count >= 48) return -1;
    output[count++] = cp;
  }
  return count;
}

// Streaming UTF-8 decoder: no global codepoint arrays for long Lauftext.
// A trailing VS15 selects Ravestick banana or the UFO with beam (same as decodeText).
uint32_t readUtf8Codepoint(const String &input, size_t &pos) {
  if (pos >= input.length()) return 0xFFFFFFFFUL;
  const uint8_t *data = reinterpret_cast<const uint8_t *>(input.c_str());
  const size_t len = input.length();
  uint8_t c = data[pos++];
  uint32_t cp = c;
  if (c >= 0xC2 && c <= 0xDF && pos < len)
    cp = ((c & 0x1F) << 6) | (data[pos++] & 0x3F);
  else if (c >= 0xE0 && c <= 0xEF && pos + 1 < len) {
    cp = ((c & 0x0F) << 12) | ((data[pos] & 0x3F) << 6) | (data[pos + 1] & 0x3F);
    pos += 2;
  } else if (c >= 0xF0 && c <= 0xF4 && pos + 2 < len) {
    cp = ((c & 7) << 18) | ((data[pos] & 63) << 12) | ((data[pos + 1] & 63) << 6) | (data[pos + 2] & 63);
    pos += 3;
  } else if (c >= 0x80) cp = '?';
  return cp;
}

bool nextTextCodepoint(const String &input, size_t &pos, uint32_t &cp) {
  while (pos < input.length()) {
    cp = readUtf8Codepoint(input, pos);
    if (cp == 0xFE0E || cp == 0xFE0F) continue;
    if ((cp == 0x1F34C || cp == 0x1F6F8) && pos < input.length()) {
      size_t lookahead = pos;
      if (readUtf8Codepoint(input, lookahead) == 0xFE0E) {
        pos = lookahead;
        cp = cp == 0x1F34C ? 0xE34C : 0xE34D;
      }
    }
    if (cp == '\r' || cp == '\n' || cp == '\t') cp = ' ';
    return true;
  }
  return false;
}

const uint8_t *lookupGlyph(uint32_t code) {
  for (const Glyph &g : FONT) if (g.code == code) return g.rows;
  return UNKNOWN_GLYPH;
}

void setPixel(uint16_t x, uint8_t y, uint8_t color, uint16_t width) {
  if (x >= width || y >= SIGN_HEIGHT) return;
  if (streamDrawingTile) {
    if (x < streamTileStart || x >= streamTileStart + streamTileCols) return;
    x -= streamTileStart;
    width = streamTileCols;
  }
  const uint16_t plane = width * (SIGN_HEIGHT / 8);
  const uint16_t offset = x * (SIGN_HEIGHT / 8) + y / 8;
  const uint8_t mask = 0x80 >> (y & 7);
  if (color & 4) pixelData[offset] |= mask;
  if (color & 2) pixelData[plane + offset] |= mask;
  if (color & 1) pixelData[plane * 2 + offset] |= mask;
}

// Reconstructed manufacturer glyphs and 16x16 symbols are stored in flash.
// Glyph encoding: Unicode BMP u16 (LE), visible width u8, 16 raster rows u16 (LE).
static const uint8_t *findOriginalGlyph(uint32_t cp, uint8_t layout) {
  if (cp > 0xFFFF) return nullptr;
  const uint8_t *base = layout == 4 ? RB_FONT_BOLD : RB_FONT_NORMAL;
  for (uint8_t i = 0; i < RB_ORIG_GLYPHS_PER_FACE; ++i) {
    const uint8_t *record = base + i * 35;
    const uint16_t code = pgm_read_byte(record) | (uint16_t(pgm_read_byte(record + 1)) << 8);
    if (code == cp) return record;
  }
  return nullptr;
}

// Symbol-Zuordnung – erzeugt aus der Tabelle SYMBOL_TABLE in web/index.html; Menüreihenfolge dort.
struct RbSymbolCp { uint32_t cp; uint8_t id; };
static const RbSymbolCp RB_SYMBOL_CP[] = {
  {0x2764, 3},   // Herz
  {0x1F48B, 25},   // Kussmund
  {0x1F440, 5},   // Augen
  {0x1F443, 67},   // Nase
  {0x1F413, 0},   // Huhn rot
  {0x1F424, 34},   // Huhn gelb
  {0x1F425, 70},   // Küken
  {0x1F986, 28},   // Gummientchen
  {0x1F438, 35},   // Frosch
  {0x1F404, 29},   // Kuh
  {0x1F980, 11},   // Krabbe
  {0x1F41D, 27},   // Biene
  {0x1F412, 9},   // Äffchen
  {0x1F41F, 10},   // Fisch
  {0x1F418, 15},   // Elefant
  {0x1F415, 80},   // Hund
  {0x1F416, 82},   // Schwein
  {0x1F697, 69},   // Auto
  {0x1F68C, 19},   // Bus
  {0x1F69A, 71},   // LKW
  {0x2708, 66},   // Flugzeug
  {0x1F680, 20},   // Rakete
  {0x1F388, 59},   // Heißluftballon
  {0x26FD, 68},   // Zapfsäule
  {0x1F6F8, 31},   // UFO
  {0xE34D, 32},   // UFO mit Strahl
  {0x1F47D, 33},   // Alien
  {0x1F33C, 26},   // Blume
  {0x1F335, 30},   // Kaktus
  {0x1F343, 39},   // Blatt
  {0x2600, 46},   // Sonne
  {0x2601, 21},   // Wolke
  {0x1F308, 22},   // Regenbogen
  {0x1F326, 73},   // Halber Regenbogen
  {0x26A1, 23},   // Blitz
  {0x2744, 2},   // Schneeflocke gelb
  {0x1F328, 37},   // Schneeflocke weiß
  {0x1F9CA, 72},   // Schneeflocke blau
  {0x1F4A6, 65},   // Wassertropfen
  {0x2B50, 1},   // Stern
  {0x1F7E6, 36},   // Viereck
  {0x1F48E, 38},   // Diamant
  {0x1F534, 47},   // Roter Punkt
  {0x2B07, 42},   // Pfeil nach unten
  {0x2B06, 43},   // Pfeil nach oben
  {0x2B05, 44},   // Pfeil nach links
  {0x27A1, 45},   // Pfeil nach rechts
  {0x1F34E, 12},   // Apfel
  {0x1F347, 13},   // Trauben
  {0x1F34C, 14},   // Banane
  {0x1F95A, 16},   // Ei
  {0x1F357, 17},   // Keule
  {0x1F4A7, 49},   // Wasserflasche
  {0x1F9F4, 64},   // Wasserflasche 2
  {0x1F37A, 83},   // Bier
  {0x1F964, 61},   // Strohhalm
  {0xE34C, 24},   // Ravestick-Banane
  {0x1F32B, 50},   // Nebel
  {0x1F6AC, 40},   // Zigarette
  {0x1F33F, 41},   // Joint
  {0x1F53B, 63},   // Ecke
  {0x26F2, 84},   // Brunnen
  {0x1F36D, 60},   // Lolli
  {0x1F3C6, 18},   // Pokal
  {0x1F3B5, 81},   // Musiknote
  {0x1F6D1, 6},   // Warnung rot
  {0x26A0, 7},   // Warnung gelb
  {0x1F53A, 8},   // Warndreieck
  {0x1F6AD, 54},   // Zigarette verboten
  {0x1F6AB, 55},   // Joint verboten
  {0x1F4F9, 62},   // NO REC
  {0x260E, 4},   // Telefon
  {0x1F38F, 79},   // Pride-Flagge
  {0x1F3F3, 75},   // Trans-Flagge
  {0x1F6A9, 77},   // Pansexuell-Flagge
  {0x1F38C, 74},   // Polysexuell-Flagge
  {0x1F3F4, 76},   // Polyamor-Flagge
  {0x1F3C1, 78},   // Straight-Ally-Flagge
  {0x1F339, 26},   // altes Zeichen (Rose) -> Blume
  {0x1FAAD, 59},   // altes Zeichen (Fächer) -> Heißluftballon
};
static constexpr uint8_t RB_SYMBOL_CP_COUNT = sizeof(RB_SYMBOL_CP) / sizeof(RB_SYMBOL_CP[0]);

// Faerbekanal je Sprite: 0 = nicht faerbbar, 8 = alle Pixel, 1..7 = nur Pixel dieser Palettenfarbe (Augen: Blau = Iris).
static uint8_t symbolChannel(int icon) {
  switch (icon) {
    case 3: case 69: case 68: case 42: case 43: case 44: case 45: case 61: return 8;
    case 5: return 1;
    default: return 0;
  }
}

// Altes Herz-Emoji in sieben Farben: weiter richtig zeichnen, im Menue nur noch Rot (Nr. 3).
int symbolIndex(uint32_t cp, uint8_t &recolor) {
  recolor = 0;
  switch (cp) {
    case 0x2764: recolor = 4; return 3;   // rot
    case 0x1F49B: recolor = 6; return 3;  // gelb
    case 0x1F49A: recolor = 2; return 3;  // gruen
    case 0x1FA75: recolor = 3; return 3;  // cyan
    case 0x1F499: recolor = 1; return 3;  // blau
    case 0x1F49C: recolor = 5; return 3;  // magenta
    case 0x1F90D: recolor = 7; return 3;  // weiss
  }
  for (uint8_t i = 0; i < RB_SYMBOL_CP_COUNT; ++i)
    if (RB_SYMBOL_CP[i].cp == cp) return RB_SYMBOL_CP[i].id;
  return -1;
}

// Pixelfarbe eines Symbols. tint = ausdruecklich gesetzte Zeichenfarbe (0 = keine) und gilt nur im Faerbekanal des Sprites.
static inline uint8_t symbolPixelColor(int icon, uint8_t col, uint8_t recolor, uint8_t tint) {
  if (tint) {
    const uint8_t ch = symbolChannel(icon);
    if (ch && (ch == 8 || ch == col)) return tint;
  }
  return recolor ? recolor : col;
}

uint8_t symbolColor(uint8_t icon, uint8_t x, uint8_t y) {
  const uint8_t packed = pgm_read_byte(RB_SYMBOLS_PACKED + uint16_t(icon) * 128 + uint16_t(y) * 8 + x / 2);
  return x & 1 ? packed & 0x0F : packed >> 4;
}

void symbolBounds(uint8_t icon, uint8_t &xmin, uint8_t &xmax) {
  xmin = 16; xmax = 0;
  for (uint8_t x = 0; x < 16; ++x) for (uint8_t y = 0; y < 16; ++y) {
    if (symbolColor(icon, x, y)) {
      if (x < xmin) xmin = x;
      if (x > xmax) xmax = x;
    }
  }
  if (xmin == 16) { xmin = 0; xmax = 0; }
}

uint8_t tokenWidth(uint32_t cp, uint8_t layout) {
  uint8_t color = 0;
  const int icon = symbolIndex(cp, color);
  if (icon >= 0) {
    uint8_t a, b; symbolBounds(icon, a, b);
    return b - a + 1;
  }
  if (layout == 3 || layout == 4) {
    const uint8_t *record = findOriginalGlyph(cp, layout);
    if (record) return pgm_read_byte(record + 2);
  }
  // Compact spaces in the two Mini fonts; other layouts keep their spacing.
  if (cp == ' ' && (layout == 1 || layout == 2)) return 2;
  return 5;
}

// Blume screenshot has an excessive right margin beside adjacent letters.
// Keep original 16x16 sprite pixels unchanged; tighten only the right-hand advance.
uint8_t tokenGap(uint32_t cp) { return cp == 0x1F339 || cp == 0x1F33C ? 0 : 1; }

// Mini is uppercase-only ON THE DISPLAY. The original UTF-8 text is kept in NVS.
uint32_t displayCp(uint32_t cp, uint8_t layout) {
  // Alle Apostroph-Formen (typografisch, Akzent, Gravis, Strich) zeigen dasselbe Zeichen.
  if (cp == 0x2018 || cp == 0x2019 || cp == 0x201B || cp == 0x02BC || cp == 0x2032 || cp == 0xB4 || cp == 0x60) cp = '\'';
  if (layout != 1 && layout != 2) return cp;
  if (cp >= 'a' && cp <= 'z') return cp - 32;
  if (cp == 0xE4) return 0xC4;
  if (cp == 0xF6) return 0xD6;
  if (cp == 0xFC) return 0xDC;
  if (cp == 0xE7) return 0xC7;
  if (cp == 0x15F) return 0x15E;
  if (cp == 0x11F) return 0x11E;
  if (cp == 0x131) return 'I';
  if (cp == 0xDF) return 0x1E9E;
  return cp;
}

int linePixelWidth(const uint32_t *codes, int count, uint8_t layout) {
  if (count <= 0) return 0;
  int w = 0;
  for (int i = 0; i < count; ++i) {
    const uint32_t cp = displayCp(codes[i], layout);
    w += tokenWidth(cp, layout) + (i + 1 < count ? tokenGap(cp) : 0);
  }
  return w;
}

void drawInline(const uint32_t *codes, int count, uint8_t layout, uint8_t align,
                uint8_t top, uint8_t color, uint16_t width) {
  const int used = linePixelWidth(codes, count, layout);
  // Layout 2 (Mini einzeilig): links/mittig/rechts wie die anderen Schriften.
  int x0 = align == 0 ? 0 : align == 2 ? int(width) - used : (int(width) - used) / 2;
  for (int i = 0; i < count; ++i) {
    const uint32_t cp = displayCp(codes[i], layout);
    uint8_t overrideColor = 0;
    const int icon = symbolIndex(cp, overrideColor);
    if (icon >= 0) {
      uint8_t minx, maxx; symbolBounds(icon, minx, maxx);
      for (uint8_t y = 0; y < 16; ++y) for (uint8_t x = minx; x <= maxx; ++x) {
        const uint8_t col = symbolColor(icon, x, y);
        if (col && x0 + x - minx >= 0 && x0 + x - minx < width)
          setPixel(x0 + x - minx, y, overrideColor ? overrideColor : col, width);
      }
    } else if (layout == 3 || layout == 4) {
      const uint8_t *record = findOriginalGlyph(cp, layout);
      if (record) {
        const uint8_t gw = pgm_read_byte(record + 2);
        for (uint8_t y = 0; y < 16; ++y) {
          const uint16_t bits = pgm_read_byte(record + 3 + 2 * y) | (uint16_t(pgm_read_byte(record + 4 + 2 * y)) << 8);
          for (uint8_t x = 0; x < gw; ++x) if (bits & (uint16_t(1) << (gw - 1 - x))) {
            if (x0 + x >= 0 && x0 + x < width) setPixel(x0 + x, y, color, width);
          }
        }
      }
    } else {
      const uint8_t *rows = lookupGlyph(cp);
      const uint8_t scale = layout == 0 ? 2 : 1;
      for (uint8_t y = 0; y < 7; ++y) for (uint8_t x = 0; x < 5; ++x) {
        if (!(rows[y] & (1 << (4 - x)))) continue;
        for (uint8_t z = 0; z < scale; ++z)
          if (x0 + x >= 0 && x0 + x < width) setPixel(x0 + x, top + y * scale + z, color, width);
      }
    }
    x0 += tokenWidth(cp, layout) + tokenGap(cp); // Blume: compact right margin
  }
}

// ---- Farbe und Schrift pro Zeichen --------------------------------------------------
// Ein Text darf unsichtbare Stilmarken enthalten (C1-Steuerzeichen U+0090..U+009E, in UTF-8 je
// 2 Byte). Sie haben keine Breite und gelten fuer alle folgenden Zeichen derselben Zeile bis zur
// naechsten Marke:
//   U+0090          Farbe der Zeile (Grundfarbe)
//   U+0091..U+0097  Farbe 1..7
//   U+0098..U+009B  Schrift Original Normal / Original Fett / Engschrift / Mini (einzeilig)
//   U+009C          Schrift der Zeile (Grundschrift)
//   U+009D          Das naechste Zeichen: ein faerbbares Symbol bekommt die aktuelle Markenfarbe (Faerbekanal des Sprites)
//   U+009E          reserviert (verworfene Funktion „Umkehren“). Die Marke wird nur ueberlesen (keine Breite,
//                   nicht gezeichnet), damit ein aelterer gespeicherter Text keine Luecke zeigt.
// Text ohne Marken wird exakt wie bisher berechnet und gezeichnet. Bei Mini zweizeilig gelten nur
// Farbmarken; Schriftmarken werden ueberlesen. Symbole behalten ihre eigenen Farben, ausser nach U+009D.
static const uint8_t RB_STYLE_FONT_LAYOUT[4] = {3, 4, 0, 2};

static inline void styleInit(TextStyle &st, uint8_t layout, uint8_t color) {
  st.baseColor = color; st.color = color; st.baseLayout = layout; st.layout = layout; st.tint = false;
}

// true = cp war eine Stilmarke und wurde angewendet (nicht zeichnen, keine Breite).
static inline bool styleApply(TextStyle &st, uint32_t cp) {
  if (cp < 0x90 || cp > 0x9E) return false;
  if (cp == 0x9D) { st.tint = true; return true; }   // naechstes Zeichen: faerbbares Symbol bekommt die aktuelle Markenfarbe
  if (cp == 0x9E) return true;                         // reserviert, wird nur ueberlesen
  if (cp == 0x90) st.color = st.baseColor;
  else if (cp <= 0x97) st.color = (uint8_t)(cp - 0x90);
  else if (cp <= 0x9B) { if (st.baseLayout != 1) st.layout = RB_STYLE_FONT_LAYOUT[cp - 0x98]; }
  else st.layout = st.baseLayout;
  return true;
}

// Oberkante einer einzeiligen Schrift (wie bisher: Engschrift 1, Mini 4, Original 0).
static inline uint8_t styleTop(uint8_t layout) { return layout == 0 ? 1 : layout == 2 ? 4 : 0; }

// Width and count are computed with exactly the same tokenWidth/displayCp
// as the firmware renderer. Limit is pixel/byte based, not character based.
TextMeasure measureText(const String &text, uint8_t layout) {
  TextMeasure m = {0, 0};
  size_t pos = 0;
  uint32_t raw = 0;
  uint8_t finalGap = 0;
  TextStyle st;
  styleInit(st, layout, 7);
  while (nextTextCodepoint(text, pos, raw)) {
    if (styleApply(st, raw)) continue;
    const uint32_t cp = displayCp(raw, st.layout);
    finalGap = tokenGap(cp);
    const uint32_t step = uint32_t(tokenWidth(cp, st.layout)) + finalGap;
    ++m.chars;
    m.pixels += step;
    if (m.pixels > MAX_COLUMNS + 1) break; // budget exceeded; reject early
  }
  if (m.chars) m.pixels -= finalGap; // last token has no trailing gap
  return m;
}

// Ein Zeichen (Symbol, Original-Glyphe oder 5x7-Schrift) an x0 zeichnen. Gemeinsamer Maler fuer
// drawInlineUtf8 und drawInlineUtf8Window; die Regeln sind fuer beide gleich.
static void drawToken(uint32_t cp, uint8_t layout, uint8_t top, uint8_t color, int x0, uint16_t width, uint8_t tint = 0) {
  uint8_t overrideColor = 0;
  const int icon = symbolIndex(cp, overrideColor);
  if (icon >= 0) {
    uint8_t minx, maxx; symbolBounds(icon, minx, maxx);
    for (uint8_t y = 0; y < 16; ++y) for (uint8_t x = minx; x <= maxx; ++x) {
      const uint8_t col = symbolColor(icon, x, y);
      if (col && x0 + x - minx >= 0 && x0 + x - minx < width)
        setPixel(x0 + x - minx, y, symbolPixelColor(icon, col, overrideColor, tint), width);
    }
  } else if (layout == 3 || layout == 4) {
    const uint8_t *record = findOriginalGlyph(cp, layout);
    if (record) {
      const uint8_t gw = pgm_read_byte(record + 2);
      for (uint8_t y = 0; y < 16; ++y) {
        const uint16_t bits = pgm_read_byte(record + 3 + 2 * y) | (uint16_t(pgm_read_byte(record + 4 + 2 * y)) << 8);
        for (uint8_t x = 0; x < gw; ++x) if (bits & (uint16_t(1) << (gw - 1 - x))) {
          if (x0 + x >= 0 && x0 + x < width) setPixel(x0 + x, y, color, width);
        }
      }
    }
  } else {
    const uint8_t *rows = lookupGlyph(cp);
    const uint8_t scale = layout == 0 ? 2 : 1;
    for (uint8_t y = 0; y < 7; ++y) for (uint8_t x = 0; x < 5; ++x) {
      if (!(rows[y] & (1 << (4 - x)))) continue;
      for (uint8_t z = 0; z < scale; ++z)
        if (x0 + x >= 0 && x0 + x < width) setPixel(x0 + x, top + y * scale + z, color, width);
    }
  }
}

void drawInlineUtf8(const String &text, uint8_t layout, uint8_t align,
                    uint8_t top, uint8_t color, uint16_t width,
                    uint16_t offset=0, uint16_t available=0) {
  const TextMeasure m = measureText(text, layout);
  const int span=available?available:width;
  int x0 = int(offset)+(align == 0 ? 0 : align == 2 ? span - int(m.pixels) : (span - int(m.pixels)) / 2);
  size_t pos = 0;
  uint32_t raw = 0;
  TextStyle st;
  styleInit(st, layout, color);
  while (nextTextCodepoint(text, pos, raw)) {
    if (styleApply(st, raw)) continue;
    const uint32_t cp = displayCp(raw, st.layout);
    // Ohne Schriftmarke bleibt `top` des Aufrufers; mit Schriftmarke gilt die Oberkante der Schrift.
    drawToken(cp, st.layout, st.layout == layout ? top : styleTop(st.layout), st.color, x0, width, st.tint ? st.color : 0);
    st.tint = false;
    x0 += tokenWidth(cp, st.layout) + tokenGap(cp);
  }
}

// Only draw tokens intersecting the current 64-column viewport. The pixel
// painter and all glyph/symbol rules are shared with drawInlineUtf8 above;
// only clipping and the pre-measured width differ. Stilmarken werden auch
// ausserhalb des Fensters gelesen, damit der Zustand an jeder Stelle stimmt.
void drawInlineUtf8Window(const String &text, uint8_t layout, uint8_t align,
                          uint8_t top, uint8_t color, uint16_t width, uint32_t measuredPixels,
                          uint16_t offset=0, uint16_t available=0) {
  const int span = available ? available : width;
  int x0 = int(offset) + (align == 0 ? 0 : align == 2 ? span - int(measuredPixels) : (span - int(measuredPixels)) / 2);
  const int right = int(streamTileStart + streamTileCols);
  const int left = int(streamTileStart);
  size_t pos = 0;
  uint32_t raw = 0;
  TextStyle st;
  styleInit(st, layout, color);
  while (nextTextCodepoint(text, pos, raw)) {
    if (styleApply(st, raw)) continue;
    const uint32_t cp = displayCp(raw, st.layout);
    const uint8_t advanceWidth = tokenWidth(cp, st.layout);
    if (x0 >= right) break;
    if (x0 + advanceWidth > left)
      drawToken(cp, st.layout, st.layout == layout ? top : styleTop(st.layout), st.color, x0, width, st.tint ? st.color : 0);
    st.tint = false;
    x0 += advanceWidth + tokenGap(cp); // Blume: compact right margin
  }
}

// For a long text, create only its original 107-byte protocol header.
// The following RGB bitplanes are generated lazily, as the BLE sender asks
// for bytes in wire order. No change to CoolLEDX framing, CRC/XOR or chunks.
size_t prepareStreamText(const String &line1, const String *line2,
                         uint8_t layout, uint8_t color1, uint8_t color2,
                         uint16_t width, uint32_t chars1, uint32_t chars2,
                         uint32_t pixels1, uint32_t pixels2) {
  if (width < SIGN_WIDTH || width > MAX_COLUMNS) return 0;
  const size_t rgbBytes = size_t(width) * BYTES_PER_COLUMN;
  if (rgbBytes + IMAGE_HEADER_BYTES > MAX_IMAGE_BYTES) return 0;
  if (textPayload) { free(textPayload); textPayload = nullptr; }
  pixelData = nullptr;
  streamPayload = true;
  streamDrawingTile = false;
  streamImageWidth = width;
  streamCachedTile = 0xFFFF;
  streamTileRenders = 0;
  streamFirstLine = &line1; streamSecondLine = line2;
  streamLayout = layout;
  streamFirstColor = color1; streamSecondColor = color2;
  streamFirstPixels = pixels1; streamSecondPixels = pixels2;
  memset(streamHeader, 0, sizeof(streamHeader));
  streamHeader[24] = (uint8_t)min(chars1 + chars2, (uint32_t)80);
  for (uint8_t i = 0; i < streamHeader[24]; ++i) streamHeader[25 + i] = 0x30;
  streamHeader[105] = rgbBytes >> 8;
  streamHeader[106] = rgbBytes & 0xFF;
  ramTraceMark(RT_RENDER_BEGIN, (uint16_t)(rgbBytes + IMAGE_HEADER_BYTES));
  ramTraceMark(RT_BUFFER_ALLOC, (uint16_t)sizeof(streamTile));
  Serial.printf("[STREAM] %u Bildbytes im 384-B-Tile statt Vollpuffer; Gesamtlänge=%u B\n",
    (unsigned)rgbBytes, (unsigned)(rgbBytes + IMAGE_HEADER_BYTES));
  return rgbBytes + IMAGE_HEADER_BYTES;
}

void renderStreamTile(uint16_t column) {
  const uint16_t begin = (column / STREAM_TILE_COLUMNS) * STREAM_TILE_COLUMNS;
  if (streamCachedTile == begin) return;
  streamTileStart = begin;
  streamTileCols = min((uint16_t)STREAM_TILE_COLUMNS, (uint16_t)(streamImageWidth - begin));
  memset(streamTile, 0, streamTileCols * BYTES_PER_COLUMN);
  // setPixel sees the true x coordinate but writes only the local tile.
  pixelData = streamTile;
  streamDrawingTile = true;
  if (streamLayout == 1) {
    drawInlineUtf8Window(*streamFirstLine, 1, 0, 0, streamFirstColor, streamImageWidth, streamFirstPixels);
    if (streamSecondLine)
      drawInlineUtf8Window(*streamSecondLine, 1, 0, 8, streamSecondColor, streamImageWidth, streamSecondPixels);
  } else {
    drawInlineUtf8Window(*streamFirstLine, streamLayout, 1,
      streamLayout == 0 ? 1 : streamLayout == 2 ? 4 : 0,
      streamFirstColor, streamImageWidth, streamFirstPixels);
  }
  streamDrawingTile = false;
  pixelData = nullptr;
  streamCachedTile = begin;
  ++streamTileRenders;
}

void copyPayloadSlice(size_t offset, size_t length, uint8_t *dest) {
  if (rb60AnimActive) { rb60CopyAnimSlice(offset, length, dest); return; }
  if (rb43StreamBand) { rb43CopyMixedSlice(offset,length,dest); return; }
  if (rb42StreamBand) { rb42CopyBandSlice(offset,length,dest); return; }
  if (!streamPayload) { memcpy(dest, textPayload + offset, length); return; }
  const size_t planeBytes = size_t(streamImageWidth) * (SIGN_HEIGHT / 8);
  for (size_t i = 0; i < length; ++i) {
    const size_t pos = offset + i;
    if (pos < IMAGE_HEADER_BYTES) { dest[i] = streamHeader[pos]; continue; }
    const size_t image = pos - IMAGE_HEADER_BYTES;
    const size_t plane = image / planeBytes;
    const size_t withinPlane = image % planeBytes;
    const uint16_t col = withinPlane / (SIGN_HEIGHT / 8);
    const uint8_t rowBlock = withinPlane % (SIGN_HEIGHT / 8);
    renderStreamTile(col);
    dest[i] = streamTile[plane * streamTileCols * (SIGN_HEIGHT / 8) +
      (col - streamTileStart) * (SIGN_HEIGHT / 8) + rowBlock];
  }
}


size_t renderText(const String &text, uint8_t color, uint16_t &width) {
  const TextMeasure m = measureText(text, pendingLayout);
  if (m.pixels < 1 || m.pixels > MAX_COLUMNS) return 0;
  width = m.pixels < SIGN_WIDTH ? SIGN_WIDTH : (uint16_t)m.pixels;
  const uint32_t rgbBytes = uint32_t(width) * BYTES_PER_COLUMN;
  if (rgbBytes + IMAGE_HEADER_BYTES >= STREAM_THRESHOLD_BYTES)
    return prepareStreamText(text, nullptr, pendingLayout, color, 0, width,
                             m.chars, 0, m.pixels, 0);
  if (!allocateRenderBuffer(rgbBytes)) return 0;
  drawInlineUtf8(text, pendingLayout, 1, pendingLayout == 0 ? 1 : pendingLayout == 2 ? 4 : 0, color, width);
  textPayload[24] = (uint8_t)min(m.chars, (uint32_t)80);
  for (uint8_t i = 0; i < textPayload[24]; ++i) textPayload[25 + i] = 0x30;
  textPayload[105] = rgbBytes >> 8;
  textPayload[106] = rgbBytes & 255;
  return IMAGE_HEADER_BYTES + rgbBytes;
}

// ---- Farbe und Schrift pro Zeichen auch in Blockseiten -----------------------------
// Eine Seitenzeile darf dieselben Stilmarken (U+0090..U+009C) enthalten wie ein Lauftext. Jede Marke
// belegt 2 Byte der 47 Byte je Zeile; das Dateiformat der Seiten (PageRecord) bleibt unveraendert.
// Zeilen OHNE Marken laufen exakt durch den bisherigen Weg (decodeText/linePixelWidth/drawInline),
// Zeilen MIT Marken durch denselben Maler wie der Lauftext (measureText/drawInlineUtf8).
static bool rbLineHasMarks(const char *s) {
  for (; *s; ++s)
    if ((uint8_t)s[0] == 0xC2 && (uint8_t)s[1] >= 0x90 && (uint8_t)s[1] <= 0x9E) return true;
  return false;
}

// Breite einer Seitenzeile in Pixeln; -1 = ungueltig (zu viele Zeichen).
static int rbPageLineWidth(const char *line, uint8_t layout) {
  if (rbLineHasMarks(line)) return (int)measureText(String(line), layout).pixels;
  uint32_t codes[48] = {};
  const int n = decodeText(String(line), codes);
  return n < 0 ? -1 : linePixelWidth(codes, n, layout);
}

// Anzahl der sichtbaren Zeichen (Marken zaehlen nicht); -1 = ungueltig.
static int rbPageLineChars(const char *line) {
  if (rbLineHasMarks(line)) return (int)measureText(String(line), 3).chars;
  uint32_t codes[48] = {};
  return decodeText(String(line), codes);
}

static void rbPageDrawLine(const char *line, uint8_t layout, uint8_t align, uint8_t top,
                           uint8_t color, uint16_t width) {
  if (rbLineHasMarks(line)) { drawInlineUtf8(String(line), layout, align, top, color, width); return; }
  uint32_t codes[48] = {};
  const int n = decodeText(String(line), codes);
  drawInline(codes, n < 0 ? 0 : n, layout, align, top, color, width);
}

size_t renderBlockPage(const PageRecord &p) {
  const int w1 = rbPageLineWidth(p.line1, p.layout);
  const int w2 = p.layout == 1 ? rbPageLineWidth(p.line2, p.layout) : 0;
  if (w1 < 0 || w2 < 0) return 0;
  if (w1 > SIGN_WIDTH || w2 > SIGN_WIDTH) return 0; // never crop text or symbols
  const uint16_t rgbBytes = SIGN_WIDTH * (SIGN_HEIGHT / 8) * 3;
  if (!allocateRenderBuffer(rgbBytes)) return 0;
  if (p.layout == 1) {
    rbPageDrawLine(p.line1, 1, p.align, 0, p.color1, SIGN_WIDTH);
    rbPageDrawLine(p.line2, 1, p.align, 8, p.color2, SIGN_WIDTH);
  } else {
    const uint8_t top = p.layout == 0 ? 1 : p.layout == 2 ? 4 : 0;
    rbPageDrawLine(p.line1, p.layout, p.align, top, p.color1, SIGN_WIDTH);
  }
  int n1 = rbPageLineChars(p.line1), n2 = p.layout == 1 ? rbPageLineChars(p.line2) : 0;
  if (n1 < 0) n1 = 0;
  if (n2 < 0) n2 = 0;
  const uint8_t characters = (uint8_t)(n1 + n2);
  textPayload[24] = characters;
  for (uint8_t i = 0; i < characters; ++i) textPayload[25 + i] = 0x30;
  textPayload[105] = rgbBytes >> 8;
  textPayload[106] = rgbBytes & 0xFF;
  return 107 + rgbBytes;
}

// CoolLEDX escaped framing: 01 + escaped(u16be(length) + raw) + 03.
size_t framePacket(const uint8_t *raw, size_t length, uint8_t *frame) {
  size_t n = 0;
  frame[n++] = 0x01;
  auto append = [&](uint8_t b) {
    if (b >= 1 && b <= 3) { frame[n++] = 0x02; frame[n++] = b + 4; }
    else frame[n++] = b;
  };
  append(length >> 8);
  append(length & 255);
  for (size_t i = 0; i < length; ++i) append(raw[i]);
  frame[n++] = 0x03;
  return n;
}

size_t makeChunk(size_t index, size_t payloadLen, uint8_t *raw) {
  const size_t offset = index * DATA_CHUNK;
  const size_t length = min((size_t)DATA_CHUNK, payloadLen - offset);
  size_t p = 0;
  raw[p++] = rb60AnimActive ? RB_ANIM_OPCODE : 0x02; // TEXT (0x02) oder Animation (0x04)
  raw[p++] = 0x00;
  raw[p++] = payloadLen >> 8;
  raw[p++] = payloadLen & 255;
  raw[p++] = index >> 8;
  raw[p++] = index & 255;
  raw[p++] = length;
  copyPayloadSlice(offset, length, raw + p);
  p += length;
  uint8_t xorByte = 0;
  for (size_t i = 1; i < p; ++i) xorByte ^= raw[i];
  raw[p++] = xorByte;
  return p;
}

// letzte Antwort fuer die Statusauswertung im Hauptlauf. Erst kopieren, dann zaehlen.
static volatile uint8_t rb60AckBytes[16] = {};
static volatile uint8_t rb60AckLength = 0;

void onNotify(NimBLERemoteCharacteristic *, uint8_t *data, size_t length, bool) {
  if (length <= sizeof(rb60AckBytes)) {
    for (size_t i = 0; i < length; ++i) rb60AckBytes[i] = data[i];
    rb60AckLength = (uint8_t)length;
  } else rb60AckLength = 0;
  ++notifyCount;
  notificationBytes += length;
  Serial.print("Antwort der Tafel: ");
  for (size_t i = 0; i < length; ++i) Serial.printf("%02X ", data[i]);
  Serial.println();
}

bool sendPacket(NimBLERemoteCharacteristic *c, uint8_t *data, size_t length, bool ack) {
  const uint32_t before = notifyCount;
  rb60LastAck = 0xFF;
  rbPhase("tx_write");
  if (!c->writeValue(data, length, false)) {
    ++diagnostics.bleWriteFailed;
    diagnosticEvent("BLE", "Write-Fehler (nicht übertragen)", true);
    return false;
  }
  ++diagnostics.bleWriteOK;
  ++diagnostics.chunksSent;
  diagnostics.bytesSent += length;
  if (!ack) { rbTxDelay(90, "tx_write"); return true; }
  const uint32_t start = millis();
  rbPhase("tx_wait_notify");
  while (notifyCount == before && millis() - start < 2500) { rbServeWebDuringTx("tx_wait_notify"); delay(10); }
  if (notifyCount == before) {
    ++diagnostics.bleTimeouts;
    diagnosticEvent("BLE", "Timeout: keine Notification zum Paket", true);
    return false;
  }
  ++diagnostics.notificationsProcessed;
  // Antwortcode lesen. Fuer alle Auftraege nur zaehlen und protokollieren; nur im Animationstest
  // (rb60AckStrict) macht ein Status ungleich 0 das Paket zum Fehler. Bestehendes Verhalten bleibt gleich.
  uint8_t ackCopy[16], ackCmd = 0, ackStatus = 0;
  uint16_t ackIndex = 0;
  const uint8_t ackLen = rb60AckLength;
  for (uint8_t i = 0; i < ackLen && i < sizeof(ackCopy); ++i) ackCopy[i] = rb60AckBytes[i];
  const bool parsed = ackLen && rb60ParseAck(ackCopy, ackLen, ackCmd, ackIndex, ackStatus) == 0;
  if (parsed) {
    rb60LastAck = ackStatus; rb60LastAckIndex = ackIndex;
    if (ackStatus == 0) ++diagnostics.ackOk;
    else if (ackStatus == 6) ++diagnostics.ackNak;
    else ++diagnostics.ackFatal;
    if (ackStatus != 0) {
      char msg[96];
      snprintf(msg, sizeof(msg), "Tafel meldet Status 0x%02X (%s) zu Paket %u", (unsigned)ackStatus,
               rb60AckText(ackStatus), (unsigned)ackIndex);
      diagnosticEvent("BLE", String(msg), true);
      if (rb60AckStrict) return false;
    }
  } else {
    rb60LastAck = 0xFF;
    ++diagnostics.ackOther;
  }
  diagnosticEvent("BLE", "Notification nach Schreibpaket empfangen");
  rbTxDelay(60, "tx_after_ack");
  return true;
}

bool sendSimple(NimBLERemoteCharacteristic *c, uint8_t cmd, uint8_t val) {
  uint8_t raw[] = {cmd, val};
  uint8_t frame[12];
  const size_t n = framePacket(raw, sizeof(raw), frame);
  return sendPacket(c, frame, n, false);
}

String currentState = "idle";
String currentMessage = "Bereit. Noch kein Inhalt übertragen.";
Job nextJob = NONE;
String pendingText;
String pendingSecondLine;

uint8_t pendingColor = 7;
uint8_t pendingColor2 = 7; // independent bottom-line color for Mini Zweizeilig Lauftext
uint8_t pendingBrightness = 75;
uint8_t pendingMode = 0x01;
uint8_t pendingSpeed = 80;
bool pendingPowerOn = true;
bool powerStateKnown = false;
bool lastCommandedPowerOn = true;

String jsonQuote(const String &s) {
  String out = "\"";
  for (size_t i = 0; i < s.length(); ++i) {
    char c = s[i];
    if (c == '\\' || c == '"') { out += '\\'; out += c; }
    else if (c == '\r') out += "\\r";
    else if (c == '\n') out += "\\n";
    else if ((uint8_t)c >= 0x20) out += c;
  }
  out += '"';
  return out;
}

void respond(bool ok, const String &message, int status = 200) {
  web.sendHeader("Cache-Control", "no-store");
  httpSetStatus((uint16_t)status);
  const String escaped = jsonQuote(message);
  String body;
  body.reserve(escaped.length() + 34);
  body += "{\"ok\":";
  body += ok ? "true" : "false";
  body += ",\"message\":";
  body += escaped;
  body += '}';
  web.send(status, "application/json; charset=utf-8", body);
}

bool v042IsPlaying();
void onStatus() {
  web.sendHeader("Cache-Control", "no-store");
  const String stateJson = jsonQuote(currentState);
  const String messageJson = jsonQuote(currentMessage);
  char result[768];
  const int written = snprintf(result, sizeof(result),
      "{\"state\":%s,\"message\":%s,\"playing\":%s,\"current\":%u,"
      "\"programPlaying\":%s,\"powerKnown\":%s,\"powerOn\":%s,\"brightness\":%u,\"speed\":%u,"
      "\"bleLink\":%s,\"bleLast\":%u,\"signKind\":%u,\"signName\":%s,\"animActive\":%s,\"onKind\":%u,\"onId\":%lu,"
      "\"boot\":%lu,\"up\":%lu,\"restart\":\"%s\",\"restartPhase\":\"%s\"}",
      stateJson.c_str(), messageJson.c_str(), autoProgram ? "true" : "false",
      (unsigned)currentPage, v042IsPlaying() ? "true" : "false",
      powerStateKnown ? "true" : "false", lastCommandedPowerOn ? "true" : "false",
      (unsigned)pendingBrightness, (unsigned)pendingSpeed,
      (bleClient && bleClient->isConnected()) ? "true" : "false", (unsigned)bleLast,
      (unsigned)signKind, jsonQuote(String(signActive.name)).c_str(), rb61LastKind == 2 ? "true" : "false",
      (unsigned)rbOnKind, (unsigned long)rbOnId,
      (unsigned long)rbBootId, (unsigned long)(millis() / 1000UL), rbRestartKind, rbRestartPhase);
  if (written < 0 || (size_t)written >= sizeof(result)) {
    httpSetStatus(500);
    web.send(500, "application/json", "{\"ok\":false,\"message\":\"Status zu lang\"}");
  } else web.send(200, "application/json; charset=utf-8", result);
  ramTraceMark(RT_STATUS_LOW, 0, false);
}

bool reserveJob() {
  if (currentState == "queued" || currentState == "sending") {
    if (rbProgStopReply(web.uri().c_str())) return false;
    ++diagnostics.httpRejectedRequests;
    diagnosticEvent("HTTP", "Auftrag abgewiesen: Controller beschäftigt");
    respond(false, "Der Controller ist beschäftigt.", 409);
    return false;
  }
  rbPendKind = 0; rbPendId = 0;   // jeder neue Auftrag gilt als „nichts Gespeichertes“, bis der Sender etwas vormerkt
  return true;
}

struct LibraryMeta;
bool v042DetachLibraryShortcuts(uint32_t, LibraryMeta &);
bool rb61AnimExists(uint32_t id);   // Kurzwahl Typ 4; Definition in RavestickBoard_Anim.h (dort hinter v042.h eingebunden)
bool rb61QueueAnim(uint32_t id);
void v042EraseBlock(uint32_t);
uint8_t v042BlockPageCount(uint32_t);
void v042SendBlock();
void v042StopProgram();   // beendet die Programmwiedergabe, wenn anderer Inhalt gesendet wird; Definition in v042.h
#include "RavestickBoard_Library.h"

void defaultPage(PageRecord &p) {
  memset(&p, 0, sizeof(p));
  p.line1[0] = 0;
  p.line2[0] = 0;
  p.layout = 3; p.align = 1; p.color1 = 6; p.color2 = 7;
  p.seconds = 7;
}

// Der Blockeditor ist ein fluechtiger Arbeitsbereich, keine zweite dauerhafte Bibliothek.
// Der alte NVS-Namensraum "rbpages" bleibt fuer aeltere Firmware unangetastet; er wird weder gelesen noch geloescht.
void loadPages() {
  for (auto &page : boardPages) defaultPage(page);
  pageCount = 1;
  diagnosticEvent("EDITOR", "Leere RAM-Arbeitsfläche initialisiert; kein NVS-Autospeichern");
}

bool savePages() {
  // Legacy editor endpoints still call this, but no flash write is performed.
  // Only an explicit /api/block/save persists a complete sequence in LittleFS.
  return true;
}

void onProgramGet() {
  String out;
  out.reserve(2800);
  out += "{\"ok\":true,\"count\":"; out += String(pageCount);
  out += ",\"playing\":"; out += autoProgram ? "true" : "false";
  out += ",\"current\":"; out += String(currentPage);
  out += ",\"pages\":[";
  for (uint8_t i = 0; i < pageCount; ++i) {
    if (i) out += ',';
    PageRecord &p = boardPages[i];
    out += "{\"line1\":"; out += jsonQuote(String(p.line1));
    out += ",\"line2\":"; out += jsonQuote(String(p.line2));
    out += ",\"layout\":"; out += String(p.layout);
    out += ",\"align\":"; out += String(p.align);
    out += ",\"color1\":"; out += String(p.color1);
    out += ",\"color2\":"; out += String(p.color2);
    out += ",\"duration\":"; out += String(p.seconds);
    out += '}';
  }
  out += "]}";
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "application/json; charset=utf-8", out);
}

bool validIndex(int idx) { return idx >= 0 && idx < pageCount; }

void onProgramSet() {
  const int idx = web.arg("index").toInt();
  const String top = web.arg("line1"), bottom = web.arg("line2");
  const int layout = web.arg("layout").toInt();
  const int align = web.arg("align").toInt();
  const int c1 = web.arg("color1").toInt(), c2 = web.arg("color2").toInt();
  const int seconds = web.arg("duration").toInt();
  // Zeilen duerfen Stilmarken enthalten (je 2 Byte der 47); Breite nach dem Weg der Zeile.
  const int w1 = rbPageLineWidth(top.c_str(), (uint8_t)layout);
  const int w2 = layout == 1 ? rbPageLineWidth(bottom.c_str(), (uint8_t)layout) : 0;
  if (!web.hasArg("index") || !validIndex(idx) || top.length() >= sizeof(boardPages[0].line1) ||
      bottom.length() >= sizeof(boardPages[0].line2) || w1 < 0 || w2 < 0 ||
      // Blank pages are valid: they can serve as a pause or dark screen.
      layout < 0 || layout > 4 || align < 0 || align > 2 ||
      c1 < 1 || c1 > 7 || c2 < 1 || c2 > 7 || seconds < PAGE_MIN_SECONDS || seconds > 60 ||
      w1 > SIGN_WIDTH || w2 > SIGN_WIDTH) {
    ++diagnostics.httpRejectedRequests;
    respond(false, "Seite ungültig: Text/Symbole breiter als 64 Pixel oder zu viele UTF-8-Bytes (Zeichenstile belegen je 2 Byte).", 400);
    return;
  }
  PageRecord &p = boardPages[idx];
  snprintf(p.line1, sizeof(p.line1), "%s", top.c_str());
  snprintf(p.line2, sizeof(p.line2), "%s", bottom.c_str());
  p.layout = layout; p.align = align;
  p.color1 = c1; p.color2 = c2; p.seconds = seconds;
  if (!savePages()) { respond(false, "Speicherfehler beim Sichern der Seite.", 500); return; }
  respond(true, "Seite im RAM-Editor aktualisiert.");
}

void onProgramAdd() {
  if (pageCount >= PAGE_LIMIT) { respond(false, String("Höchstens ") + PAGE_LIMIT + " Seiten möglich.", 400); return; }
  const int copy = web.hasArg("copy") ? web.arg("copy").toInt() : -1;
  if (copy >= 0 && validIndex(copy)) {
    // die Kopie steht direkt hinter dem Original
    for (int i = pageCount; i > copy + 1; --i) boardPages[i] = boardPages[i - 1];
    boardPages[copy + 1] = boardPages[copy];
  } else { defaultPage(boardPages[pageCount]); boardPages[pageCount].line1[0] = 0; }
  ++pageCount;
  if (!savePages()) { respond(false, "Speicherfehler.", 500); return; }
  respond(true, "Seite hinzugefügt.");
}
void onProgramDelete() {
  const int index = web.arg("index").toInt();
  if (!web.hasArg("index") || !validIndex(index) || pageCount <= 1) { respond(false, "Diese Seite kann nicht gelöscht werden.", 400); return; }
  autoProgram = false;
  for (int i = index; i < pageCount - 1; ++i) boardPages[i] = boardPages[i + 1];
  --pageCount;
  defaultPage(boardPages[pageCount]);
  currentPage = 0;
  if (!savePages()) { respond(false, "Speicherfehler.", 500); return; }
  respond(true, "Seite gelöscht.");
}
void onProgramMove() {
  const int index = web.arg("index").toInt();
  const int dir = web.arg("dir").toInt();
  if (!web.hasArg("index") || !validIndex(index) || (dir != -1 && dir != 1) || !validIndex(index + dir)) {
    respond(false, "Ungültige Seitenreihenfolge.", 400); return;
  }
  autoProgram = false;
  PageRecord tmp = boardPages[index];
  boardPages[index] = boardPages[index + dir];
  boardPages[index + dir] = tmp;
  currentPage = 0;
  if (!savePages()) { respond(false, "Speicherfehler.", 500); return; }
  respond(true, "Reihenfolge geändert.");
}
void onProgramShow() {
  if (!reserveJob()) return;
  const int idx = web.arg("index").toInt();
  if (!web.hasArg("index") || !validIndex(idx)) { respond(false, "Unbekannte Seite.", 400); return; }
  autoProgram = false; v042StopProgram();   // sonst startet v042Tick spaeter den naechsten Programmschritt
  pendingPage = idx; nextJob = PAGE;
  currentState = "queued";
  currentMessage = "Seite wird übertragen …";
  diagnosticEvent("PAGE", String("Manueller Sendeauftrag, Seite ") + (idx+1));
  respond(true, currentMessage, 202);
}

#include "RavestickBoard_v042.h"
// Anim.h braucht rb42ProgramPlaying (steht in v042.h) und muss deshalb HINTER v042.h eingebunden werden.
#include "RavestickBoard_Anim.h"

// Obergrenze fuer Freitext. Weit ueber dem Pixelbudget (ca. 5.000 Spalten), aber endlich:
// Stilmarken und Variationszeichen haben Breite 0 und wuerden die Pixelpruefung sonst ohne Ende bestehen.
static constexpr size_t RB_MAX_TEXT_BYTES = 16384;
void queueText() {
  if (!reserveJob()) return;
  const String text = web.arg("text");
  const String second = web.arg("line2");
  if (text.length() > RB_MAX_TEXT_BYTES || second.length() > RB_MAX_TEXT_BYTES) {
    ++diagnostics.httpRejectedRequests;
    respond(false, "Text ist zu lang.", 413);
    return;
  }
  // Fehlen Farbe, Modus oder Schrift (Kurzbefehl mit nur „text“), gelten die Standardwerte der Oberfläche:
  // weiß, Lauftext, „Original - Normal“. Siehe docs/KURZBEFEHLE.md.
  const int color = web.hasArg("color") ? web.arg("color").toInt() : 7;
  const int color2 = web.hasArg("color2") ? web.arg("color2").toInt() : color;
  const int brightness = pendingBrightness; // global live setting
  const String mode = web.hasArg("mode") ? web.arg("mode") : String("scroll");
  const int speed = pendingSpeed; // global live setting
  const uint8_t layout = web.hasArg("layout") ? constrain(web.arg("layout").toInt(), 0, 4) : 3;
  String trimmed = text;
  trimmed.trim();
  String trimmedSecond = second;
  trimmedSecond.trim();
  const TextMeasure first = measureText(text, layout);
  const TextMeasure bottom = layout == 1 ? measureText(second, layout) : TextMeasure{0, 0};
  const uint32_t pixels = max(first.pixels, bottom.pixels);
  const uint32_t bytes = IMAGE_HEADER_BYTES + (pixels < SIGN_WIDTH ? SIGN_WIDTH : pixels) * BYTES_PER_COLUMN;
  if ((trimmed.isEmpty() && (layout != 1 || trimmedSecond.isEmpty())) || bytes > MAX_IMAGE_BYTES) {
    ++diagnostics.httpRejectedRequests;
    diagnosticEvent("HTTP", String("Lauftext abgewiesen: Daten=") + bytes + " B / Budget=" + MAX_IMAGE_BYTES + " B", true);
    respond(false, "Bilddatenlimit überschritten oder Lauftext leer. Text bleibt im Editor.", 400);
    return;
  }
  if (color < 1 || color > 7 || (layout == 1 && (color2 < 1 || color2 > 7)) ||
      brightness < 1 || brightness > 100 || speed < 1 || speed > 100 ||
      !(mode == "static" || mode == "scroll")) {
    ++diagnostics.httpRejectedRequests;
    diagnosticEvent("HTTP", "Ungültige Farbe, Helligkeit, Geschwindigkeit oder Modus", true);
    respond(false, "Ungültige Farbe, Helligkeit, Geschwindigkeit oder Anzeigemodus.", 400);
    return;
  }
  ++diagnostics.httpTextRequests;
  diagnosticEvent("HTTP", String("Textauftrag angenommen: Zeichen=") + (first.chars + bottom.chars) +
                  ", Spalten=" + pixels + ", Daten=" + bytes + " B");
  autoProgram = false;rb42ProgramPlaying=false;
  pendingText = text;
  pendingSecondLine = second;
  pendingLayout = layout;
  pendingColor = color;
  pendingColor2 = color2;
  pendingMode = mode == "scroll" ? 0x02 : 0x01;
  nextJob = TEXT;
  currentState = "queued";
  currentMessage = "Text angenommen. Bluetooth-Übertragung startet …";
  respond(true, currentMessage, 202);
}

void queueBrightness() {
  if (!reserveJob()) return;
  const int brightness = web.arg("brightness").toInt();
  if (brightness < 1 || brightness > 100) {
    ++diagnostics.httpRejectedRequests;
    diagnosticEvent("HTTP", "Helligkeit außerhalb 1..100", true);
    respond(false, "Helligkeit muss zwischen 1 und 100 liegen.", 400); return;
  }
  ++diagnostics.httpBrightnessRequests;
  diagnosticEvent("HTTP", "Helligkeitsauftrag angenommen");
  pendingBrightness = brightness;
  nextJob = BRIGHTNESS;
  currentState = "queued";
  currentMessage = "Helligkeit angenommen. Verbindung startet …";
  respond(true, currentMessage, 202);
}

void queueSpeed() {
  if (rb42ProgramPlaying) { respond(false, "Während eines Programms bleibt das Tempo fest. Erst Programm stoppen.", 409); return; }
  if (!reserveJob()) return;
  const int val = web.arg("speed").toInt();
  if (val < 1 || val > 100) { respond(false, "Tempo muss zwischen 1 und 100 liegen.", 400); return; }
  pendingSpeed = val;
  nextJob = SPEED; currentState = "queued";
  currentMessage = "Tempo wird ohne Bild-Upload angepasst.";
  respond(true, currentMessage, 202);
}
// Ambiente: one normal 64x16 bitmap with all pixels set to the chosen RGB bitplanes.
// The normal picture upload is used; no unverified new CoolLEDX command.
size_t renderAmbience(uint8_t color) {
  const uint16_t rgbBytes = SIGN_WIDTH * BYTES_PER_COLUMN;
  if (color < 1 || color > 7 || !allocateRenderBuffer(rgbBytes)) return 0;
  const uint16_t plane = SIGN_WIDTH * (SIGN_HEIGHT / 8);
  if (color & 4) memset(pixelData, 0xFF, plane);
  if (color & 2) memset(pixelData + plane, 0xFF, plane);
  if (color & 1) memset(pixelData + plane * 2, 0xFF, plane);
  textPayload[24] = 1;
  textPayload[25] = 0x30;
  textPayload[105] = rgbBytes >> 8;
  textPayload[106] = rgbBytes & 0xFF;
  return IMAGE_HEADER_BYTES + rgbBytes;
}

void queueAmbience() {
  if (!reserveJob()) return;
  const int color = web.arg("color").toInt();
  if (color < 1 || color > 7) { respond(false, "Ungültige Ambiente-Farbe.", 400); return; }
  autoProgram = false;rb42ProgramPlaying=false;
  pendingColor = color;
  pendingMode = 0x01;
  rbOnPending(3, (uint32_t)color);
  nextJob = AMBIENCE;
  currentState = "queued";
  currentMessage = "Ambiente: einfarbiges 64x16-Bild wird gesendet ...";
  diagnosticEvent("AMBIENTE", String("Vollbild-Farbe ") + color);
  respond(true, currentMessage, 202);
}

// CoolLEDX SetMode: command 0x06, value 0x01..0x08.
// Alle acht Modi 0x01..0x08 sind an der eigenen CoolLEDX-Tafel getestet.
// Keep /api/text compatible with its existing 'scroll'/'static' modes.
uint8_t liveModeValue(const String &mode) {
  if (mode == "static") return 0x01;
  if (mode == "scroll") return 0x02;
  if (mode == "right") return 0x03;
  if (mode == "up") return 0x04;
  if (mode == "down") return 0x05;
  if (mode == "snowflake") return 0x06;
  if (mode == "picture") return 0x07;
  if (mode == "laser") return 0x08;
  return 0x00;
}
void queueMode() {
  if (!reserveJob()) return;
  const String mode = web.arg("mode");
  const uint8_t value = liveModeValue(mode);
  if (!value) { respond(false, "Unbekannter Modus.", 400); return; }
  pendingMode = value;
  nextJob = MODE; currentState = "queued";
  char hexValue[8];
  snprintf(hexValue, sizeof(hexValue), "0x%02X", (unsigned)value);
  diagnosticEvent("MODE", String("0x06 Steuerbefehl, hardwarebestätigter Moduswert ") + hexValue);
  currentMessage = String("Anzeigemodus ") + hexValue + " wird ohne Bild-Upload angepasst.";
  respond(true, currentMessage, 202);
}

// CoolLEDX app power switch (reference driver): 0x09 0x00 = OFF, 0x09 0x01 = ON.
// This controls the LED display, NOT ESP32/WLAN power. Physical state is not read back.
void queuePower() {
  if (!reserveJob()) return;
  const String state = web.arg("state");
  if (state != "on" && state != "off") {
    respond(false, "Bitte 'on' oder 'off' angeben.", 400); return;
  }
  pendingPowerOn = (state == "on");
  nextJob = POWER;
  currentState = "queued";
  currentMessage = "Anzeige wird ohne Bild-Upload geschaltet.";
  diagnosticEvent("POWER", String("BLE 0x09, Wert ") + (pendingPowerOn ? "0x01 EIN" : "0x00 AUS"));
  respond(true, currentMessage, 202);
}

// ---- Animationstest (Opcode 0x04) --------------------------------------------------
// POST /api/anim/test  pattern=colors|bar|limit  [n=Frames] [ms=Zeit je Frame] [mode=keep|static|scroll]
// Sendet ein eingebautes Testmuster als gespeicherte Animation. Ersetzt den Inhalt der Tafel.
// mode: Anzeigemodus (0x06), der NACH dem Upload gesetzt wird (keep = Modus nicht anruehren).
void queueAnimTest() {
  if (!reserveJob()) return;
  const String pat = web.arg("pattern");
  const uint8_t pattern = pat == "colors" ? ANIM_COLORS : pat == "bar" ? ANIM_BAR : pat == "limit" ? ANIM_LIMIT : ANIM_NONE;
  if (!pattern) { respond(false, "Unbekanntes Testmuster.", 400); return; }
  int n = web.hasArg("n") && web.arg("n").length() ? web.arg("n").toInt() : (pattern == ANIM_COLORS ? 7 : pattern == ANIM_BAR ? 16 : 79);
  int ms = web.hasArg("ms") && web.arg("ms").length() ? web.arg("ms").toInt() : (pattern == ANIM_COLORS ? 700 : pattern == ANIM_BAR ? 60 : 300);
  if (pattern == ANIM_COLORS) n = 7;
  const int maxFrames = pattern == ANIM_LIMIT ? ANIM_TEST_OVER_LIMIT : ANIM_MAX_FRAMES;
  if (n < 2 || n > maxFrames) { respond(false, "Frameanzahl muss zwischen 2 und 79 liegen.", 400); return; }
  if (ms < 1 || ms > 2000) { respond(false, "Zeit je Frame muss zwischen 1 und 2000 ms liegen.", 400); return; }
  const String mode = web.hasArg("mode") ? web.arg("mode") : String("keep");
  if (!(mode == "keep" || mode == "static" || mode == "scroll")) { respond(false, "Unbekannter Anzeigemodus.", 400); return; }
  autoProgram = false; rb42ProgramPlaying = false;
  rb61PendingAnimId = 0;
  rb60PendingAnimPattern = pattern; rb60PendingAnimFrames = (uint8_t)n; rb60PendingAnimMs = (uint16_t)ms;
  pendingMode = mode == "static" ? 0x01 : mode == "scroll" ? 0x02 : 0x00;   // 0 = Modus nicht senden
  nextJob = ANIM;
  currentState = "queued";
  currentMessage = "Animationstest angenommen. Bluetooth-Übertragung startet …";
  diagnosticEvent("ANIM", String("Test ") + rb60AnimName(pattern) + ", " + n + " Frames, " + ms + " ms, Modus danach: " + mode);
  respond(true, currentMessage, 202);
}

// NimBLE braucht zur Verbindung die Adressart (0 = public, 1 = random). Sie wird beim Hoeren der Tafel
// (Vor-Scan oder Tafel-Suche) gemerkt; ohne Treffer gilt "public".
static volatile uint8_t bleSignAddrType = 0;

#if RB_PRESCAN
// ---- Vor-Scan --------------------------------------------------------------
// Die Rueckruffunktion laeuft im BLE-Task und setzt nur Merker; ausgewertet wird danach im loop().
// Rueckruf nach NimBLE-Art (RbScanCallbacksBase, siehe RavestickBoard_Ble.h). Beim Treffer wird NICHT mehr
// aus dem Rueckruf heraus gestoppt; die Warteschleife in rbBleScanWait() sieht scanSignSeen und stoppt selbst.
// Sollte die Signatur in einer Bibliotheksversion nicht passen, uebersetzt der Sketch nicht (statt still nichts zu hoeren).
static volatile bool scanSignSeen = false;
static volatile uint16_t scanAnyAdv = 0;
static volatile int scanRssiRaw = 0;
class RbScanCallbacks : public RbScanCallbacksBase {
 public:
  void onResult(RbAdvArg dev) {
    if (scanAnyAdv < 65535) ++scanAnyAdv;
    if (signActive.addr[0] && strcasecmp(dev->getAddress().toString().c_str(), signActive.addr) == 0) {
      scanRssiRaw = dev->getRSSI();
      bleSignAddrType = dev->getAddressType();
      scanSignSeen = true;
    }
  }
};

// 1 = Tafel gesehen, 0 = nicht gesehen (andere Geraete waren zu hoeren), -1 = nichts gehoert (ohne Aussage)
static int8_t bleScanForSign() {
  static RbScanCallbacks callbacks;
  ++diagnostics.scanRuns;
  scanSignSeen = false; scanAnyAdv = 0; scanRssiRaw = 0;
  const uint32_t t0 = millis();
  NimBLEScan *scan = NimBLEDevice::getScan();
  rbBleScanConfig(scan, &callbacks, false);   // passiv: keine Scan-Antworten noetig, weniger Funkverkehr und Speicher
  rbPhase("ble_scan");
  if (rbBleScanBegin(scan, RB_PRESCAN_S * 1000UL)) rbBleScanWait(scan, RB_PRESCAN_S * 1000UL, &scanSignSeen);   // bis Ablauf oder Treffer
  scan->clearResults();           // Ergebnisliste der Bibliothek freigeben
  scanLastMs = millis() - t0;
  scanLastRssi = scanSignSeen ? scanRssiRaw : 0;
  int8_t verdict;
  if (scanSignSeen) { verdict = 1; ++diagnostics.scanSeen; }
  else if (scanAnyAdv > 0) { verdict = 0; ++diagnostics.scanMissed; }
  else { verdict = -1; ++diagnostics.scanInconclusive; }
  String msg = verdict == 1 ? "Vor-Scan: Tafel gesehen" : verdict == 0 ? "Vor-Scan: Tafel NICHT gesehen" : "Vor-Scan: ohne Aussage, nichts gehört";
  msg += " nach "; msg += String((unsigned long)scanLastMs); msg += " ms, "; msg += String((unsigned)scanAnyAdv); msg += " Geräte gehört";
  if (verdict == 1) { msg += ", Signal "; msg += String(scanLastRssi); msg += " dBm"; }
  diagnosticEvent("BLE", msg);
  return verdict;
}
#endif

// ---- Tafelverwaltung (Logik) ----------------------------------------------------
// Reine Logik (am Rechner mit Attrappen testbar): Adresse pruefen, Namen saeubern, Suchtreffer sammeln.
#ifndef RB_SIGN_SCAN_S
#define RB_SIGN_SCAN_S 4          // Dauer der Tafel-Suche in den Einstellungen (aktiver Scan, damit Namen ankommen)
#endif
static bool signAddrNormalize(const char *in, char *out) {   // out: mindestens 18 Byte
  if (!in || strlen(in) != 17) return false;
  for (int i = 0; i < 17; ++i) {
    const char c = in[i];
    if (i % 3 == 2) { if (c != ':') return false; out[i] = ':'; }
    else if (isxdigit((unsigned char)c)) out[i] = (char)tolower((unsigned char)c);
    else return false;
  }
  out[17] = 0;
  return true;
}
static void signNameClean(const char *in, char *out, size_t cap) {   // nur ASCII, kein " und \ (JSON-sicher)
  size_t n = 0;
  for (; in && *in && n + 1 < cap; ++in) {
    const unsigned char c = (unsigned char)*in;
    out[n++] = (c < 0x20 || c > 0x7E || c == '"' || c == '\\') ? '?' : (char)c;
  }
  out[n] = 0;
}
struct SignHit { char addr[18]; char name[24]; int16_t rssi; uint8_t cool; };
static constexpr uint8_t SIGN_HITS_MAX = 12;
static SignHit signHits[SIGN_HITS_MAX];
static volatile uint8_t signHitCount = 0;
static volatile uint16_t signHeardAll = 0;
static bool signNameLooksCool(const char *n) {
  for (; *n; ++n) if (strncasecmp(n, "cool", 4) == 0) return true;
  return false;
}
// "cool" = Name enthaelt "cool", wirbt mit Dienst FFF0 oder ist die gespeicherte eigene Tafel.
static void signHitAdd(const char *addrIn, const char *nameIn, int rssi, bool advFFF0) {
  if (signHeardAll < 65535) ++signHeardAll;
  char addr[18];
  if (!signAddrNormalize(addrIn, addr)) return;
  char name[24];
  signNameClean(nameIn, name, sizeof(name));
  const uint8_t cool = (advFFF0 || signNameLooksCool(name) || (signMine.addr[0] && strcmp(addr, signMine.addr) == 0)) ? 1 : 0;
  for (uint8_t i = 0; i < signHitCount; ++i) {
    if (strcmp(signHits[i].addr, addr) != 0) continue;
    if (rssi > signHits[i].rssi) signHits[i].rssi = (int16_t)rssi;
    if (!signHits[i].name[0] && name[0]) memcpy(signHits[i].name, name, sizeof(name));
    if (cool) signHits[i].cool = 1;
    return;
  }
  uint8_t slot = signHitCount;
  if (slot >= SIGN_HITS_MAX) {            // voll: nur eine Tafel darf das schwaechste Nicht-Tafel-Geraet verdraengen
    if (!cool) return;
    int weakest = -1;
    for (uint8_t i = 0; i < SIGN_HITS_MAX; ++i)
      if (!signHits[i].cool && (weakest < 0 || signHits[i].rssi < signHits[weakest].rssi)) weakest = i;
    if (weakest < 0) return;
    slot = (uint8_t)weakest;
  } else {
    ++signHitCount;
  }
  memcpy(signHits[slot].addr, addr, sizeof(addr));
  memcpy(signHits[slot].name, name, sizeof(name));
  signHits[slot].rssi = (int16_t)rssi;
  signHits[slot].cool = cool;
}
// Treffer als JSON, Tafeln zuerst, je Gruppe nach Signalstaerke. all=false blendet Nicht-Tafel-Geraete aus.
static String signHitsJson(bool all) {
  uint8_t order[SIGN_HITS_MAX];
  uint8_t n = 0;
  for (uint8_t i = 0; i < signHitCount; ++i) if (all || signHits[i].cool) order[n++] = i;
  for (uint8_t i = 1; i < n; ++i) {                      // Einfuegesortierung (hoechstens 12 Eintraege)
    const uint8_t v = order[i];
    int j = (int)i - 1;
    while (j >= 0) {
      const SignHit &a = signHits[order[j]], &b = signHits[v];
      const bool later = (a.cool < b.cool) || (a.cool == b.cool && a.rssi < b.rssi);
      if (!later) break;
      order[j + 1] = order[j];
      --j;
    }
    order[j + 1] = v;
  }
  String out = "{\"ok\":true,\"heard\":";
  out += String((unsigned)signHeardAll);
  out += ",\"all\":";
  out += all ? "true" : "false";
  out += ",\"items\":[";
  for (uint8_t k = 0; k < n; ++k) {
    const SignHit &h = signHits[order[k]];
    if (k) out += ',';
    out += "{\"addr\":\""; out += h.addr;
    out += "\",\"name\":\""; out += h.name;
    out += "\",\"rssi\":"; out += String((int)h.rssi);
    out += ",\"cool\":"; out += h.cool ? "true" : "false";
    out += ",\"mine\":"; out += (signMine.addr[0] && strcmp(h.addr, signMine.addr) == 0) ? "true" : "false";
    out += ",\"active\":"; out += (signActive.addr[0] && strcmp(h.addr, signActive.addr) == 0) ? "true" : "false";
    out += '}';
  }
  out += "]}";
  return out;
}
class RbListCallbacks : public RbScanCallbacksBase {
 public:
  void onResult(RbAdvArg dev) {
    const bool ffo = dev->haveServiceUUID() && dev->isAdvertisingService(NimBLEUUID((uint16_t)0xFFF0));
    const std::string addr = dev->getAddress().toString();
    if (signActive.addr[0] && strcasecmp(addr.c_str(), signActive.addr) == 0) bleSignAddrType = dev->getAddressType();
    signHitAdd(addr.c_str(), dev->haveName() ? dev->getName().c_str() : "", dev->getRSSI(), ffo);
  }
};
// Blockiert RB_SIGN_SCAN_S Sekunden (Webserver steht in dieser Zeit, wie bei jedem BLE-Auftrag).
static void signScanRun() {
  static RbListCallbacks listCallbacks;
  signHitCount = 0; signHeardAll = 0;
  rbPhase("ble_scan_list");
  NimBLEScan *scan = NimBLEDevice::getScan();
  rbBleScanConfig(scan, &listCallbacks, true);   // aktiv, damit Namen ankommen; der Vor-Scan stellt sich selbst wieder auf passiv
  if (rbBleScanBegin(scan, RB_SIGN_SCAN_S * 1000UL)) rbBleScanWait(scan, RB_SIGN_SCAN_S * 1000UL, nullptr);
  scan->clearResults();
}
// ---- Tafelverwaltung (Ende Logik) ------------------------------------------------


uint32_t controlIdleUntilMs = 0;

void disconnectSign() {
  if (bleClient && bleClient->isConnected()) {
    rbPhase("ble_disconnect");
    bleClient->disconnect();
    ++diagnostics.bleDisconnected;
    diagnosticEvent("BLE", "Verbindung getrennt");
  }
}

// ---- WLAN-Passwort einstellbar ------------------------
// Das Passwort liegt in NVS (Namensraum "rbwifi", Schluessel "pw"; NVS ueberlebt das Flashen, solange "Erase All Flash" aus ist).
// Fehlt es oder ist es ungueltig, gilt das oeffentliche Standardpasswort WIFI_PASSWORD. Die SSID bleibt immer "RavestickBoard".
// Erlaubt sind 8 bis 63 Zeichen, nur druckbares ASCII (Umlaute werden von Geraeten bei WPA2 unterschiedlich behandelt).
// Zuruecksetzen ohne WLAN: BOOT-Taste im laufenden Betrieb RB_WIFI_RESET_HOLD_MS lang halten. NICHT beim Einschalten druecken:
// GPIO 9 ist ein Strapping-Pin, gedrueckt beim Start bleibt der ESP32-C3 im Download-Modus und der Sketch laeuft gar nicht.
#ifndef RB_WIFI_RESET_PIN
#define RB_WIFI_RESET_PIN 9
#endif
static constexpr uint32_t RB_WIFI_RESET_HOLD_MS = 5000UL;
static uint32_t wifiApRestartAt = 0;      // > 0: AP nach der HTTP-Antwort mit dem neuen Passwort neu starten
static uint32_t wifiBootPressedSince = 0;
static bool wifiBootHandled = false;
static bool wifiPasswordValid(const char *pw) {
  const size_t n = strlen(pw);
  if (n < 8 || n > 63) return false;
  for (size_t i = 0; i < n; ++i) { const uint8_t c = (uint8_t)pw[i]; if (c < 0x20 || c > 0x7E) return false; }
  return true;
}
static void wifiPasswordUseDefault() {
  snprintf(wifiPassword, sizeof(wifiPassword), "%s", WIFI_PASSWORD); wifiCustom = false;
}
static void wifiPasswordLoad() {
  String pw;
  Preferences p;
  if (p.begin("rbwifi", true)) { pw = p.getString("pw", ""); p.end(); }   // fehlt der Namensraum, bleibt pw leer
  if (pw.length() && wifiPasswordValid(pw.c_str())) {
    snprintf(wifiPassword, sizeof(wifiPassword), "%s", pw.c_str()); wifiCustom = true;
    diagnosticEvent("WLAN", "Eigenes WLAN-Passwort aktiv");
  } else {
    wifiPasswordUseDefault();
    if (pw.length()) diagnosticEvent("WLAN", "Gespeichertes WLAN-Passwort ungültig, Standardpasswort aktiv", true);
  }
}
// pw == nullptr: eigenes Passwort loeschen (Standard).
static bool wifiPasswordStore(const char *pw) {
  Preferences p;
  if (!p.begin("rbwifi", false)) return false;
  bool ok;
  if (pw) ok = p.putString("pw", pw) == strlen(pw);
  else ok = !p.isKey("pw") || p.remove("pw");
  p.end();
  return ok;
}
static void wifiSettingsLoad() {
  Preferences p;
  if (!p.begin("rbwifi", true)) return;   // Namensraum fehlt: Standardwerte bleiben
  wifiBufMode = p.getUChar("buf", 1) ? 1 : 0;
  wifiSecMode = p.getUChar("sec", 0) ? 1 : 0;
  p.end();
}
static bool wifiSettingStore(const char *key, uint8_t value) {
  Preferences p;
  if (!p.begin("rbwifi", false)) return false;
  const bool ok = p.putUChar(key, value) == 1;
  p.end();
  return ok;
}
// Vor dem ersten WiFi-Aufruf: WLAN-Treiber mit begrenzten Empfangspuffern starten. Die uebrigen Werte entsprechen
// denen, die Arduino-ESP32 3.3 in wifiLowLevelInit() setzt.
static void wifiBuffersInit() {
  wifiBufActive = 0; wifiBufInitErr = 0;
  if (!wifiBufMode) return;
  if (!Network.begin()) { wifiBufInitErr = -1; diagnosticEvent("WLAN", "Netzwerk-Grundlage nicht gestartet, WLAN-Puffer bleiben beim Arduino-Standard", true); return; }
  wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
  cfg.static_tx_buf_num = 0;
  cfg.dynamic_tx_buf_num = 32;
  cfg.tx_buf_type = 1;
  cfg.cache_tx_buf_num = 4;
  cfg.static_rx_buf_num = RB_WIFI_RX_STATIC;
  cfg.dynamic_rx_buf_num = RB_WIFI_RX_DYNAMIC_LIMITED;
  const esp_err_t err = esp_wifi_init(&cfg);
  if (err == ESP_OK) {
    wifiBufActive = 1;
    diagnosticEvent("WLAN", String("WLAN-Puffer begrenzt: ") + RB_WIFI_RX_STATIC + " statische, " + RB_WIFI_RX_DYNAMIC_LIMITED + " dynamische Empfangspuffer");
  } else {
    wifiBufInitErr = (int)err;
    diagnosticEvent("WLAN", String("WLAN-Puffer konnten nicht begrenzt werden (Fehler ") + (int)err + "), Arduino-Standard aktiv", true);
  }
}
// Kurztext fuer Diagnose und den Kopf von ram.txt/http.txt
static String wifiBufText() {
  String t = wifiBufActive ? "begrenzt (" : "Arduino-Standard (";
  t += String(RB_WIFI_RX_STATIC); t += " statisch, ";
  t += String(wifiBufActive ? RB_WIFI_RX_DYNAMIC_LIMITED : RB_WIFI_RX_DYNAMIC_ARDUINO); t += " dynamisch)";
  if (wifiBufMode != wifiBufActive) t += wifiBufMode ? ", ab Neustart begrenzt" : ", ab Neustart Arduino-Standard";
  if (wifiBufInitErr) { t += ", eigene Initialisierung fehlgeschlagen ("; t += String(wifiBufInitErr); t += ")"; }
  return t;
}
static wifi_auth_mode_t wifiAuthMode(uint8_t sec) { return sec ? WIFI_AUTH_WPA2_WPA3_PSK : WIFI_AUTH_WPA2_PSK; }
// Access Point mit der gespeicherten Sicherheit starten; scheitert WPA2/WPA3, mit WPA2 erneut versuchen.
static bool wifiApStart() {
  bool ok = WiFi.softAP(WIFI_SSID, wifiPassword, 1, 0, RB_AP_MAX_CLIENTS, false, wifiAuthMode(wifiSecMode));
  wifiSecActive = ok ? wifiSecMode : 0;
  if (!ok && wifiSecMode) {
    diagnosticEvent("WLAN", "Start mit WPA2/WPA3 fehlgeschlagen, Rückfall auf WPA2", true);
    ok = WiFi.softAP(WIFI_SSID, wifiPassword, 1, 0, RB_AP_MAX_CLIENTS, false, WIFI_AUTH_WPA2_PSK);
  }
  return ok;
}
static void wifiApRestart() {
  diagnosticEvent("WLAN", wifiCustom ? "WLAN startet neu mit eigenem Passwort" : "WLAN startet neu mit Standardpasswort");
  WiFi.softAPdisconnect(false);   // meldet alle Geraete ab, WLAN-Modus bleibt an
  delay(100);
  if (!wifiApStart()) diagnosticEvent("WLAN", "Neustart des Access Points fehlgeschlagen", true);
}
// GET /api/wifi -> {"ok":true,"ssid":"RavestickBoard","custom":true|false,"min":8,"max":63,
//                   "standard":"<öffentliches Standardpasswort>","buf":1,"bufActive":1,"rxDynamic":8,"sec":0,"secActive":0}
//                   (das eigene Passwort steht nie in der Antwort)
static void onWifiInfo() {
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "application/json; charset=utf-8", String("{\"ok\":true,\"ssid\":") + jsonQuote(String(WIFI_SSID)) +
           ",\"custom\":" + (wifiCustom ? "true" : "false") + ",\"min\":8,\"max\":63" +
           ",\"standard\":" + jsonQuote(String(WIFI_PASSWORD)) +   // nur das öffentliche Standardpasswort
           ",\"buf\":" + wifiBufMode + ",\"bufActive\":" + wifiBufActive +
           ",\"rxDynamic\":" + (wifiBufActive ? RB_WIFI_RX_DYNAMIC_LIMITED : RB_WIFI_RX_DYNAMIC_ARDUINO) +
           ",\"sec\":" + wifiSecMode + ",\"secActive\":" + wifiSecActive + "}");
}
static uint32_t wifiRebootAt = 0;   // > 0: ESP32 nach der HTTP-Antwort neu starten (neue Puffer-Einstellung)
// POST /api/wifi/settings  buf=0|1 (wirkt nach Neustart; restart=1 startet gleich neu)  und/oder  sec=0|1 (WLAN startet neu)
static void onWifiSettings() {
  if (wifiApRestartAt || wifiRebootAt) { respond(false, "Das WLAN startet gerade neu.", 409); return; }
  const bool hasBuf = web.hasArg("buf"), hasSec = web.hasArg("sec");
  if (!hasBuf && !hasSec) { respond(false, "Keine Einstellung angegeben.", 400); return; }
  const uint8_t buf = web.arg("buf") == "1" ? 1 : 0, sec = web.arg("sec") == "1" ? 1 : 0;
  if ((hasBuf && !wifiSettingStore("buf", buf)) || (hasSec && !wifiSettingStore("sec", sec))) {
    respond(false, "Einstellung konnte nicht gespeichert werden.", 500); return;
  }
  String msg = "Gespeichert.";
  if (hasBuf) {
    wifiBufMode = buf;
    diagnosticEvent("WLAN", buf ? "WLAN-Puffer: begrenzt gespeichert (ab Neustart)" : "WLAN-Puffer: Arduino-Standard gespeichert (ab Neustart)");
    if (web.arg("restart") == "1") {
      uint32_t at = millis() + 1500UL; if (!at) at = 1;
      wifiRebootAt = at; msg = "Gespeichert. Der ESP32 startet gleich neu; danach bitte wieder verbinden.";
    } else if (buf != wifiBufActive) msg = "Gespeichert. Wirkt nach dem nächsten Neustart des ESP32.";
  }
  if (hasSec && sec != wifiSecActive) {
    wifiSecMode = sec;
    diagnosticEvent("WLAN", sec ? "WLAN-Sicherheit: WPA2/WPA3 gespeichert" : "WLAN-Sicherheit: WPA2 gespeichert");
    if (!wifiRebootAt) {
      uint32_t at = millis() + 1500UL; if (!at) at = 1;
      wifiApRestartAt = at; msg = "Gespeichert. Das WLAN startet gleich neu; bitte wieder verbinden.";
    }
  } else if (hasSec) wifiSecMode = sec;
  respond(true, msg);
}
// POST /api/wifi/password  pw=<neues Passwort>  oder  reset=1
static void onWifiPassword() {
  if (wifiApRestartAt) { respond(false, "Das WLAN startet gerade neu.", 409); return; }
  const bool toDefault = web.arg("reset") == "1";
  const String pw = web.arg("pw");
  if (!toDefault && !wifiPasswordValid(pw.c_str())) {
    respond(false, "Das Passwort braucht 8 bis 63 Zeichen: Buchstaben ohne Umlaute, Ziffern und die üblichen Satzzeichen.", 400); return;
  }
  if (!wifiPasswordStore(toDefault ? nullptr : pw.c_str())) { respond(false, "Passwort konnte nicht gespeichert werden.", 500); return; }
  if (toDefault) wifiPasswordUseDefault();
  else { snprintf(wifiPassword, sizeof(wifiPassword), "%s", pw.c_str()); wifiCustom = true; }
  ++wifiPasswordChanges;
  diagnosticEvent("WLAN", toDefault ? "WLAN-Passwort auf Standard gesetzt" : "Eigenes WLAN-Passwort gespeichert");
  uint32_t at = millis() + 1500UL; if (!at) at = 1;   // die Antwort soll das Geraet noch erreichen
  wifiApRestartAt = at;
  respond(true, toDefault ? "Standardpasswort gesetzt. Das WLAN startet gleich neu; bitte mit dem Standardpasswort neu verbinden."
                          : "Passwort gespeichert. Das WLAN startet gleich neu; bitte mit dem neuen Passwort neu verbinden.");
}
// Aus loop(): AP-Neustart nach der Antwort und BOOT-Taste.
static void wifiPoll() {
  const uint32_t now = millis();
  if (wifiApRestartAt && (int32_t)(now - wifiApRestartAt) >= 0 && nextJob == NONE) { wifiApRestartAt = 0; wifiApRestart(); }
  if (wifiRebootAt && (int32_t)(now - wifiRebootAt) >= 0 && nextJob == NONE) {
    diagnosticEvent("SYSTEM", "Neustart nach Änderung der WLAN-Puffer");
    Serial.println("[WLAN] Neustart für die neue Puffer-Einstellung");
    esp_wifi_deauth_sta(0); delay(200);
    ESP.restart();
  }
  if (digitalRead(RB_WIFI_RESET_PIN) != LOW) { wifiBootPressedSince = 0; wifiBootHandled = false; return; }
  if (!wifiBootPressedSince) { wifiBootPressedSince = now ? now : 1; return; }
  if (wifiBootHandled || now - wifiBootPressedSince < RB_WIFI_RESET_HOLD_MS) return;
  wifiBootHandled = true;
  ++wifiPasswordResets;
  const bool stored = wifiPasswordStore(nullptr) && wifiSettingStore("sec", 0);   // auch WPA2, falls ein Geraet WPA3 nicht kann
  wifiPasswordUseDefault();
  wifiSecMode = 0;
  diagnosticEvent("WLAN", stored ? "BOOT-Taste gehalten: Standardpasswort wiederhergestellt" : "BOOT-Taste gehalten: Standardpasswort aktiv, NVS nicht schreibbar", !stored);
  Serial.println("[WLAN] BOOT-Taste: WLAN-Passwort auf Standard zurückgesetzt");
  wifiApRestart();
}

// ---- Tafelverwaltung (Speicher und HTTP) ----------------------------------------
static void signLoad() {
  Preferences p;
  if (!p.begin("rbsign", false)) { diagnosticEvent("SYSTEM", "Tafel-Speicher (NVS) nicht lesbar", true); return; }
  const String a = p.getString("addr", ""), n = p.getString("name", "");
  p.end();
  char norm[18];
  if (signAddrNormalize(a.c_str(), norm)) {
    memcpy(signMine.addr, norm, sizeof(norm));
    signNameClean(n.c_str(), signMine.name, sizeof(signMine.name));
    signActive = signMine;
    signKind = 1;
    diagnosticEvent("SYSTEM", "Meine Tafel geladen");
  } else {
    diagnosticEvent("SYSTEM", "Keine Tafel eingerichtet");
  }
}
static bool signSaveMine(const SignRef &s) {
  Preferences p;
  if (!p.begin("rbsign", false)) return false;
  const size_t a = p.putString("addr", s.addr);
  p.putString("name", s.name);
  p.end();
  return a == 17;
}
static bool signBusy() { return currentState == "queued" || currentState == "sending" || nextJob != NONE; }
static bool signReadArgs(SignRef &out) {
  char norm[18];
  if (!signAddrNormalize(web.arg("addr").c_str(), norm)) return false;
  memcpy(out.addr, norm, sizeof(norm));
  signNameClean(web.arg("name").c_str(), out.name, sizeof(out.name));
  if (!out.name[0]) strcpy(out.name, "CoolLEDX");
  return true;
}
static void signApply(const SignRef &s, uint8_t kind) {
  disconnectSign();                       // eine bestehende Verbindung gehoert noch zur alten Tafel
  rbOnClear();                            // auf der anderen Tafel ist nichts davon zu sehen
  signActive = s;
  signKind = kind;
  bleSignAddrType = 0;                    // Adressart der alten Tafel nicht weiterverwenden; der Vor-Scan setzt sie neu
  bleLast = 0;
  scanLastRssi = 0;
  ++signSwitches;
}
static String signJson() {
  String out = "{\"ok\":true,\"kind\":";
  out += String((unsigned)signKind);
  out += ",\"mine\":{\"set\":";
  out += signMine.addr[0] ? "true" : "false";
  out += ",\"name\":\""; out += signMine.name;
  out += "\",\"tail\":\""; out += signMine.addr[0] ? signMine.addr + 12 : "";
  out += "\"},\"active\":{\"name\":\""; out += signActive.name;
  out += "\",\"tail\":\""; out += signActive.addr[0] ? signActive.addr + 12 : "";
  out += "\"}}";
  return out;
}
static void signSendJson(const String &body) {
  web.sendHeader("Cache-Control", "no-store");
  httpSetStatus(200);
  web.send(200, "application/json; charset=utf-8", body);
}
void onSignInfo() { signSendJson(signJson()); }
void onSignScan() {
  if (signBusy()) { respond(false, "Der Controller ist beschäftigt.", 409); return; }
  if (!bleEnsureInit()) { respond(false, "Bluetooth konnte nicht gestartet werden.", 500); return; }
  disconnectSign();
  const uint32_t t0 = millis();
  signScanRun();
  uint8_t cool = 0;
  for (uint8_t i = 0; i < signHitCount; ++i) cool += signHits[i].cool ? 1 : 0;
  diagnosticEvent("BLE", String("Tafel-Suche: ") + (unsigned)signHeardAll + " Geräte gehört, " + (unsigned)cool + " Tafeln, " + (unsigned long)(millis() - t0) + " ms");
  signSendJson(signHitsJson(web.arg("all") == "1"));
}
void onSignSave() {
  SignRef s = {};
  if (signBusy()) { respond(false, "Der Controller ist beschäftigt.", 409); return; }
  if (!signReadArgs(s)) { respond(false, "Ungültige Tafeladresse.", 400); return; }
  if (!signSaveMine(s)) { respond(false, "Speicherfehler: Meine Tafel konnte nicht gesichert werden.", 500); return; }
  signMine = s;
  signApply(s, 1);
  diagnosticEvent("SYSTEM", "Meine Tafel gespeichert (Adresse wird nicht protokolliert)");
  respond(true, "Meine Tafel gespeichert.");
}
void onSignUse() {
  SignRef s = {};
  if (signBusy()) { respond(false, "Der Controller ist beschäftigt.", 409); return; }
  if (!signReadArgs(s)) { respond(false, "Ungültige Tafeladresse.", 400); return; }
  const bool mine = signMine.addr[0] && strcmp(s.addr, signMine.addr) == 0;
  signApply(mine ? signMine : s, mine ? 1 : 2);
  diagnosticEvent("SYSTEM", mine ? "Meine Tafel aktiv" : "Fremde Tafel aktiv (nur bis zum Neustart)");
  respond(true, mine ? "Meine Tafel ist aktiv." : "Fremde Tafel ist aktiv, bis zum Neustart.");
}
// „Meine Tafel entfernen“. Loescht die gespeicherte Adresse; war sie gerade aktiv, ist danach keine Tafel aktiv.
void onSignForget() {
  if (signBusy()) { respond(false, "Der Controller ist beschäftigt.", 409); return; }
  if (!signMine.addr[0]) { respond(false, "Es ist keine eigene Tafel gespeichert.", 400); return; }
  Preferences p;
  if (!p.begin("rbsign", false)) { respond(false, "Speicherfehler: Meine Tafel konnte nicht entfernt werden.", 500); return; }
  p.clear();
  p.end();
  const bool wasActive = signKind == 1;
  signMine = SignRef{};
  if (wasActive) { SignRef none = {}; signApply(none, 0); }   // signApply loescht auch „auf der Tafel“
  diagnosticEvent("SYSTEM", "Meine Tafel entfernt");
  respond(true, wasActive ? "Meine Tafel entfernt. Es ist keine Tafel aktiv." : "Meine Tafel entfernt.");
}
void onSignBack() {
  if (signBusy()) { respond(false, "Der Controller ist beschäftigt.", 409); return; }
  if (!signMine.addr[0]) { respond(false, "Es ist keine eigene Tafel gespeichert.", 400); return; }
  signApply(signMine, 1);
  diagnosticEvent("SYSTEM", "Zurück zu Meiner Tafel");
  respond(true, "Meine Tafel ist aktiv.");
}


bool runJob(Job job, uint8_t color, uint8_t brightness, const String &message, uint8_t mode, uint8_t speed, uint8_t pageIndex) {
  // Releases temporary image memory on every exit path (success and error).
  RenderBufferCleanup renderBufferCleanup;
  ramTraceMark(RT_JOB_BEGIN);
  if (!signActive.addr[0]) {
    currentMessage = "Keine Tafel eingerichtet. Einstellungen, LED-Tafel, Suchen und als Meine Tafel speichern.";
    diagnosticEvent("BLE", "Kein Auftrag: keine Tafel eingerichtet", true);
    return false;
  }
  Serial.printf("Auftrag: %s\n", job == TEXT ? "TEXT" : job == PAGE ? "SEITE" : job == BAND ? "BLOCKBAND" : job == BRIGHTNESS ? "HELLIGKEIT" : job == SPEED ? "TEMPO" : job == MODE ? "MODUS" : job == AMBIENCE ? "AMBIENTE" : job == ANIM ? "ANIMATION" : "POWER");
  uint16_t width = SIGN_WIDTH;
  size_t payloadLen = 0;
  uint8_t raw[140];
  uint8_t frame[300];
  const uint16_t MAX_FRAME = sizeof(frame);
  if (job == BAND) {
    payloadLen = renderProgramBand();
    if (!payloadLen) { currentMessage = "Blockband nicht renderbar oder Datenlimit überschritten."; return false; }
  } else if (job == TEXT && rb43CurrentGroup) {
    payloadLen=rb43RenderGroup();
    if(!payloadLen){currentMessage="Gemeinsames Laufband konnte nicht gerendert werden.";return false;}
  } else if (job == TEXT) {
    const TextMeasure first = measureText(message, pendingLayout);
    const TextMeasure bottom = pendingLayout == 1 ? measureText(pendingSecondLine, 1) : TextMeasure{0, 0};
    const uint32_t columns = max(first.pixels, bottom.pixels);
    if (columns > MAX_COLUMNS || !columns) {
      currentMessage = "Text überschreitet das Bilddatenlimit.";
      return false;
    }
    if (pendingLayout == 1) {
      width = columns < SIGN_WIDTH ? SIGN_WIDTH : (uint16_t)columns;
      const uint32_t rgbBytes = uint32_t(width) * BYTES_PER_COLUMN;
      if (rgbBytes + IMAGE_HEADER_BYTES >= STREAM_THRESHOLD_BYTES) {
        payloadLen = prepareStreamText(message, &pendingSecondLine, 1, color, pendingColor2,
          width, first.chars, bottom.chars, first.pixels, bottom.pixels);
      } else {
        if (!allocateRenderBuffer(rgbBytes)) {
          currentMessage = "Nicht genug zusammenhängender RAM für diesen Lauftext.";
          return false;
        }
        drawInlineUtf8(message, 1, 0, 0, color, width);
        drawInlineUtf8(pendingSecondLine, 1, 0, 8, pendingColor2, width);
        textPayload[24] = (uint8_t)min(first.chars + bottom.chars, (uint32_t)80);
        for (uint8_t i = 0; i < textPayload[24]; ++i) textPayload[25 + i] = 0x30;
        textPayload[105] = rgbBytes >> 8;
        textPayload[106] = rgbBytes & 255;
        payloadLen = IMAGE_HEADER_BYTES + rgbBytes;
      }
    } else {
      payloadLen = renderText(message, color, width);
    }
    if (!payloadLen) {
      currentMessage = "Text passt nicht in den Pufferspeicher.";
      return false;
    }
  } else if (job == AMBIENCE) {
    payloadLen = renderAmbience(color);
    if (!payloadLen) { currentMessage = "Ambiente-Bild konnte nicht erstellt werden."; return false; }
  } else if (job == ANIM) {
    if (rb61PendingAnimId) {
      payloadLen = rb61PrepareAnimFile(rb61PendingAnimId);
      if (!payloadLen) { currentMessage = "Animation: Datei nicht gefunden oder beschädigt."; return false; }
    } else {
      payloadLen = rb60PrepareAnim(rb60PendingAnimPattern, rb60PendingAnimFrames, rb60PendingAnimMs);
      if (!payloadLen) { currentMessage = "Animationstest: ungültige Parameter."; return false; }
    }
  } else if (job == PAGE) {
    if (pageIndex >= pageCount) { currentMessage = "Seite nicht vorhanden."; return false; }
    payloadLen = renderBlockPage(boardPages[pageIndex]);
    if (!payloadLen) { currentMessage = "Seite passt nicht auf die 64x16-Pixelmatrix."; return false; }
  }

  ramTraceMark(RT_RENDER_END, (uint16_t)payloadLen);
  ramTraceMark(RT_BLE_BEGIN, (uint16_t)payloadLen);
  if (!bleEnsureInit()) {
    currentMessage = "Bluetooth konnte nicht gestartet werden.";
    diagnosticEvent("BLE", "Initialisierung fehlgeschlagen", true);
    return false;
  }
  const bool reused = bleClient && bleClient->isConnected();
#if RB_PRESCAN
  if (!reused && bleScanForSign() == 0) {
    bleLast = 2;
    currentMessage = "LED-Tafel nicht gefunden. Ist sie eingeschaltet, in Reichweite und nicht mit der Original-App verbunden?";
    diagnosticEvent("BLE", "Kein Verbindungsversuch: Tafel im Vor-Scan nicht gesehen", true);
    return false;
  }
#endif
  // Die Adresse wird erst NACH dem Vor-Scan gebildet. Vorher stand diese Zeile davor und
  // nutzte beim ersten Auftrag nach Start oder Tafelwechsel noch die alte Adressart (Tafeln mit random-Adresse).
  const NimBLEAddress address = rbBleAddress(signActive.addr, bleSignAddrType);   // Adressart aus dem Vor-Scan
  if (!reused) {
    ++diagnostics.bleAttempts;
    diagnosticEvent("BLE", "Verbindungsversuch zu CoolLEDX");
  }
  rbPhase(reused ? "ble_reuse" : "ble_connect");
  if (!reused && !rbBleConnect(bleClient, address)) {
    bleLast = 2;
    currentMessage = "LED-Tafel nicht erreichbar. Ist sie eingeschaltet oder mit der Original-App verbunden?";
    diagnosticEvent("BLE", "Verbindungsversuch fehlgeschlagen", true);
    return false;
  }
  bleLast = 1;
  if (!reused) {
    ++diagnostics.bleConnected;
    diagnosticEvent("BLE", "Verbindung hergestellt");
    rbPhase("ble_after_connect");
    rbTxDelay(650, "ble_after_connect");
  }
  ramTraceMark(RT_BLE_LINK, (uint16_t)payloadLen);
  rbPhase("ble_getService");
  NimBLERemoteService *svc = bleClient->getService(NimBLEUUID((uint16_t)0xFFF0));
  if (!svc) {
    currentMessage = "BLE-Service FFF0 nicht gefunden.";
    disconnectSign(); return false;
  }
  NimBLERemoteCharacteristic *c = svc->getCharacteristic(NimBLEUUID((uint16_t)0xFFF1));
  if (!c || !c->canWriteNoResponse()) {
    currentMessage = "FFF1 ist nicht schreibbar.";
    disconnectSign(); return false;
  }
  rbPhase("ble_regNotify");
  if (c->canNotify() && !rbBleSubscribe(c, onNotify)) {
    // ohne Anmeldung kommen keine Bestaetigungen; Pakete wuerden nur in Zeitueberschreitungen laufen.
    diagnosticEvent("BLE", "Benachrichtigungen konnten nicht angemeldet werden", true);
    currentMessage = "Die Tafel hat die Anmeldung für Bestätigungen abgelehnt. Bitte noch einmal senden.";
    disconnectSign(); return false;
  }
  ramTraceMark(RT_BLE_READY, (uint16_t)payloadLen);

  // Check negotiated MTU BEFORE writing any text or mode packets.
  const size_t chunks = (payloadLen + DATA_CHUNK - 1) / DATA_CHUNK;
  rbPhase("ble_getMTU");
  uint16_t mtu = rbBleWaitMtu(bleClient, DATA_CHUNK + 32, 1500);   // NimBLE handelt die MTU asynchron aus: kurz auf das Ergebnis warten
  // Seltener Fehler: Ein BLE-Client meldete nach dem Verbinden MTU=0.
  // Retry exactly once by rebuilding the connection, BEFORE sending commands.
  if (mtu < DATA_CHUNK + 32) {
    diagnosticEvent("BLE", String("MTU ungültig (") + mtu + "), Neuverbindung einmalig");
    disconnectSign();
    delay(250);
    ++diagnostics.bleAttempts;
    if (!rbBleConnect(bleClient, address)) {
      currentMessage = "Bluetooth-MTU ungültig und Neuverbindung fehlgeschlagen.";
      diagnosticEvent("BLE", currentMessage, true);
      return false;
    }
    ++diagnostics.bleConnected;
    diagnosticEvent("BLE", "Neuverbindung für MTU erfolgreich");
    delay(650);
    svc = bleClient->getService(NimBLEUUID((uint16_t)0xFFF0));
    if (!svc) { currentMessage = "BLE-Service nach MTU-Neuverbindung fehlt."; disconnectSign(); return false; }
    c = svc->getCharacteristic(NimBLEUUID((uint16_t)0xFFF1));
    if (!c || !c->canWriteNoResponse()) {
      currentMessage = "BLE-Charakteristik nach MTU-Neuverbindung fehlt.";
      disconnectSign(); return false;
    }
    rbPhase("ble_regNotify");
    if (c->canNotify() && !rbBleSubscribe(c, onNotify)) {
    // ohne Anmeldung kommen keine Bestaetigungen; Pakete wuerden nur in Zeitueberschreitungen laufen.
    diagnosticEvent("BLE", "Benachrichtigungen konnten nicht angemeldet werden", true);
    currentMessage = "Die Tafel hat die Anmeldung für Bestätigungen abgelehnt. Bitte noch einmal senden.";
    disconnectSign(); return false;
  }
    mtu = rbBleWaitMtu(bleClient, DATA_CHUNK + 32, 1500);
    ramTraceMark(RT_BLE_READY, (uint16_t)payloadLen);
  }
  Serial.printf("MTU: %u; Text: %u Bytes; Pakete: %u\n", mtu,
                (unsigned)payloadLen, (unsigned)chunks);
  diagnosticEvent("BLE", String("MTU=") + mtu + " Text-Payload=" + (unsigned)payloadLen + " Bytes, Pakete=" + (unsigned)chunks);
  if (mtu < DATA_CHUNK + 32) {
    currentMessage = "Bluetooth-MTU weiterhin ungültig nach Neuverbindung.";
    diagnosticEvent("BLE", currentMessage, true);
    disconnectSign(); return false;
  }
  if (job == TEXT || job == PAGE || job == AMBIENCE || job == BAND || job == ANIM) {
    for (size_t i = 0; i < chunks; ++i) {
      size_t rawN = makeChunk(i, payloadLen, raw);
      size_t frameN = framePacket(raw, rawN, frame);
      if (frameN > MAX_FRAME || frameN + 3 > mtu) {
        currentMessage = "Bluetooth-MTU zu klein für die Textpakete.";
        disconnectSign(); return false;
      }
    }
    if (job == ANIM && rb61ReadFailed) {
      currentMessage = "Animation: Datei konnte nicht gelesen werden. Nichts wurde gesendet.";
      diagnosticEvent("ANIM", "Lesefehler bei der Vorabprüfung, Auftrag abgebrochen", true);
      disconnectSign(); return false;
    }
  }

  const uint8_t rawBrightness = (uint16_t(brightness) * 255 + 50) / 100;
  if ((job == TEXT || job == BAND || job == BRIGHTNESS || job == AMBIENCE) && !sendSimple(c, 0x08, rawBrightness)) {
    currentMessage = "Helligkeit konnte nicht gesendet werden.";
    disconnectSign(); return false;
  }
  if (job == SPEED && !sendSimple(c, 0x07, (uint16_t(speed) * 255 + 50) / 100)) {
    currentMessage = "Tempo konnte nicht eingestellt werden.";
    disconnectSign(); return false;
  }
  if (job == MODE && !sendSimple(c, 0x06, mode)) {
    currentMessage = "Anzeigemodus konnte nicht eingestellt werden.";
    disconnectSign(); return false;
  }
  if (job == POWER && !sendSimple(c, 0x09, pendingPowerOn ? 0x01 : 0x00)) {
    currentMessage = "Ein/Aus-Befehl konnte nicht gesendet werden.";
    disconnectSign(); return false;
  }
  if (job == TEXT || job == PAGE || job == AMBIENCE || job == BAND || job == ANIM) {
    const uint8_t actualMode = (job == PAGE || job == AMBIENCE || job == BAND) ? 0x01 : mode;
    if (job != ANIM && !sendSimple(c, 0x06, actualMode)) {
      currentMessage = "Anzeigemodus konnte nicht gesetzt werden.";
      disconnectSign(); return false;
    }
    // Originalhardware: 0x07, Rohwert 0..255; UI-Regler 1..100. Laufzeitkalibrierung spaeter.
    if (job != ANIM && (job == BAND || (job == TEXT && mode == 0x02)) && !sendSimple(c, 0x07, (uint16_t(speed) * 255 + 50) / 100)) {
      currentMessage = "Laufgeschwindigkeit konnte nicht gesetzt werden.";
      disconnectSign(); return false;
    }
    ramTraceMark(RT_TX_BEGIN, (uint16_t)payloadLen);
    rbTxDataStarted = true;
    for (size_t i = 0; i < chunks; ++i) {
      const size_t rawN = makeChunk(i, payloadLen, raw);
      if (job == ANIM && rb61ReadFailed) {   // lieber abbrechen als Nullen an die Tafel zu schicken
        currentMessage = "Animation: Lesefehler beim Senden (Paket " + String((unsigned)(i+1)) + " von " + String((unsigned)chunks) + "). Übertragung abgebrochen.";
        diagnosticEvent("ANIM", currentMessage, true);
        disconnectSign(); return false;
      }
      const size_t frameN = framePacket(raw, rawN, frame);
      Serial.printf("Textpaket %u/%u (%u Bytes)\n", (unsigned)(i+1),
                    (unsigned)chunks, (unsigned)frameN);
      // Animationstest: Pruefsummenfehler (0x06) der Tafel -> dasselbe Paket bis zu zweimal neu senden.
      bool sent = false;
      for (uint8_t attempt = 0; attempt < (job == ANIM ? 3 : 1); ++attempt) {
        rb60AckStrict = (job == ANIM);
        sent = sendPacket(c, frame, frameN, true);
        rb60AckStrict = false;
        if (sent || !(job == ANIM && rb60LastAck == 0x06)) break;
        diagnosticEvent("BLE", String("Paket ") + (unsigned)(i+1) + " wird nach Prüfsummenfehler erneut gesendet", true);
      }
      if (!sent) {
        if (job == ANIM && rb60LastAck != 0xFF && rb60LastAck != 0x06) {
          char msg[120];
          snprintf(msg, sizeof(msg), "Tafel lehnt Paket %u von %u ab: Code 0x%02X (%s).", (unsigned)(i+1),
                   (unsigned)chunks, (unsigned)rb60LastAck, rb60AckText(rb60LastAck));
          currentMessage = msg;
        } else {
          // Wortlaut nach Auftragsart: eine Animation ist keine „Textübertragung“
          const char *what = job == ANIM ? "Animationsübertragung" : (job == BAND || job == PAGE) ? "Blocktextübertragung" :
                             job == AMBIENCE ? "Ambiente-Übertragung" : "Textübertragung";
          currentMessage = String(what) + " abgebrochen: Paket " + String((unsigned)(i+1)) +
                           " von " + String((unsigned)chunks) + " nicht bestätigt.";
        }
        disconnectSign(); return false;
      }
      ramTraceMark(RT_TX_PROGRESS, (uint16_t)(i+1), ((i+1)%32==0 || i+1==chunks));
    }
    ramTraceMark(RT_TX_END, (uint16_t)payloadLen);
    if (job == ANIM && mode != 0x00 && !sendSimple(c, 0x06, mode)) {
      currentMessage = "Anzeigemodus nach der Animation konnte nicht gesetzt werden.";
      disconnectSign(); return false;
    }
    // Erster Text-, Block- oder Ambiente-Auftrag nach einer Animation (oder nach dem Start, wenn unbekannt ist, was
    // die Tafel zeigt) lief der Inhalt auf der Hardware mit Linkslauf, obwohl der Modus vor den Daten
    // gesetzt war; erst ein zweiter Auftrag korrigierte es. Deshalb wird der Modus hier hinter den Datenpaketen
    // noch einmal gesetzt. Schlaegt das fehl, gilt der Auftrag trotzdem als gesendet (die Daten sind angekommen).
    if (job != ANIM && rb61LastKind != 1) {
      const bool again = sendSimple(c, 0x06, actualMode);
      diagnosticEvent("BLE", again ? "Anzeigemodus nach den Daten erneut gesetzt (vorher Animation oder unbekannt)"
                                   : "Anzeigemodus nach den Daten: erneutes Setzen nicht bestätigt", !again);
    }
    if (streamPayload || rb43StreamBand) {
      Serial.printf("[STREAM] Fertig: %lu Tiles berechnet (einschl. MTU-Vorabprüfung)\n",
                    (unsigned long)streamTileRenders);
    }
  }
  rbTxDelay((job == PAGE || job == TEXT || job == AMBIENCE || job == ANIM) ? 220 : 30, "job_end");
  const bool controlJob = job == BRIGHTNESS || job == SPEED || job == MODE || job == POWER;
  if (controlJob) controlIdleUntilMs = millis() + 2500UL;
  else { controlIdleUntilMs = 0; disconnectSign(); }
  currentMessage = job == BAND ? "Blocktext mit einem Upload übertragen."
      : job == PAGE ? String("Seite ") + (pageIndex + 1) + " angezeigt."
      : job == AMBIENCE ? "Ambiente-Farbe übertragen."
      : job == ANIM ? (rb61PendingAnimId
                      ? String("Animation gesendet: ") + rb61AnimName + ", " + (unsigned)rb60AnimFrames + " Frames, " + (unsigned)rb60AnimMs + " ms je Frame."
                      : String("Animationstest gesendet: ") + rb60AnimName(rb60PendingAnimPattern) + ", " +
                        (unsigned)rb60PendingAnimFrames + " Frames, " + (unsigned)rb60PendingAnimMs + " ms je Frame.")
      : job == TEXT ? String("Text erfolgreich gesendet. ") + (mode == 0x02 ? "Lauftext." : "Standbild.")
      : job == BRIGHTNESS ? "Helligkeit ohne Bild-Upload gesendet."
      : job == SPEED ? "Laufgeschwindigkeit ohne Bild-Upload gesendet."
      : job == MODE ? "Anzeigemodus ohne Bild-Upload gesendet."
      : String("Anzeige ") + (pendingPowerOn ? "EIN" : "AUS") + "-Befehl ohne Bild-Upload gesendet (Hardwarewirkung testen).";
  if (job == POWER) { lastCommandedPowerOn = pendingPowerOn; powerStateKnown = true; }
  if (job == PAGE) { currentPage = pageIndex; ++pageShows; }
  if (job == ANIM || job == TEXT || job == PAGE || job == BAND || job == AMBIENCE) {   // „auf der Tafel“
    if (rb42ProgramPlaying) rbOnSet(2, rb42ProgramId);   // Programm laeuft: das Programm ist auf der Tafel, nicht der einzelne Schritt
    else rbOnSet(rbPendKind, rbPendId);
    rbPendKind = 0; rbPendId = 0;
  }
  if (job == ANIM) rb61LastKind = 2;
  else if (job == TEXT || job == PAGE || job == BAND || job == AMBIENCE) rb61LastKind = 1;
  return true;
}

// Die Oberflaeche ist gepackt rund 85 KB gross; ihr Versand senkt den freien Heap kurzzeitig um 13 bis 16 KB.
// Ist der Heap schon knapp (direkt nach einem BLE-Auftrag, zwei Geraete), kommt statt dessen eine kleine Seite, die sich
// nach zwei Sekunden selbst neu laedt. "/?force=1" umgeht die Pruefung (Notausgang, falls der Heap dauerhaft niedrig ist).
static const char RB_WAIT_PAGE[] =
  "<!doctype html><html lang=\"de\"><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
  "<meta http-equiv=\"refresh\" content=\"2\"><title>RavestickBoard</title></head>"
  "<body style=\"font-family:system-ui,sans-serif;background:#11141c;color:#ecf1fa;padding:24px\"><h1 style=\"font-size:20px\">RavestickBoard</h1>"
  "<p>Der Controller hat gerade wenig freien Speicher. Die Seite l&auml;dt in zwei Sekunden von selbst neu.</p>"
  "<p><a style=\"color:#ffd45c\" href=\"/?force=1\">Trotzdem laden</a></p></body></html>";
static void onHomePage() {
  if (web.header("If-None-Match") != PAGE_HTML_ETAG && !web.hasArg("force") && ESP.getFreeHeap() < RB_PAGE_MIN_HEAP) {
    ++httpHeapDeferred;
    httpSetStatus(503);
    web.sendHeader("Cache-Control", "no-store");
    web.sendHeader("Retry-After", "2");
    web.send(503, "text/html; charset=utf-8", RB_WAIT_PAGE);
    return;
  }
  web.sendHeader("Cache-Control", "no-cache");
  web.sendHeader("ETag", PAGE_HTML_ETAG);
  web.sendHeader("Vary", "Accept-Encoding");
  if (web.header("If-None-Match") == PAGE_HTML_ETAG) {
    httpSetStatus(304);
    web.send(304, "text/html; charset=utf-8", "");
    return;
  }
  web.sendHeader("Content-Encoding", "gzip");
  // The binary gzip payload contains NUL bytes. Explicit byte length is REQUIRED.
  web.send_P(200, "text/html; charset=utf-8", (PGM_P)PAGE_HTML_GZIP, PAGE_HTML_GZIP_LEN);
}

void setup() {
  Serial.begin(115200);
  delay(1200);
  Serial.print("RavestickBoard Webcontroller v"); Serial.println(FW_VERSION);
  diagnosticEvent("SYSTEM", String("Start v") + FW_VERSION + " Reset=" + resetDescription());
  rbCrumbBoot();
  rbPhase("setup");
  if (rbPrevText[0]) {
    Serial.printf("[VORLAUF] %s\n", rbPrevText);
    diagnosticEvent("SYSTEM", String(rbPrevShort), true);
  }
  bootRamMark("Start");
  {
    // ESP.getSketchSize() prueft bei jedem Aufruf das Flash-Image (esp_image_verify).
    // Darum nur einmal hier; Diagnose und Export nutzen den gemerkten Wert.
    const uint32_t t0 = millis();
    sketchSizeCached = ESP.getSketchSize();
    sketchSizeMs = millis() - t0;
    diagnosticEvent("SYSTEM", String("Sketch-Größe einmal ermittelt: ") + sketchSizeCached + " B in " + sketchSizeMs + " ms");
  }
  bootRamMark("Nach Sketch-Größe");
#if !RB_LAZY_BLE_INIT
  bleEnsureInit();
#endif
  loadPages();
  bootRamMark("Nach NVS-Seiten");
  signLoad();
  rbOnLoad();
  libraryBegin();
  rb61AnimBegin();
  bootRamMark("Nach LittleFS-Bibliothek");
  v042Begin();
  bootRamMark("Nach Programmen");

  WiFi.onEvent(wifiEventMark);
  pinMode(RB_WIFI_RESET_PIN, INPUT_PULLUP);   // BOOT-Taste (im Betrieb halten = Standardpasswort)
  wifiPasswordLoad();
  wifiSettingsLoad();
  wifiBuffersInit();
  const bool apStarted = WiFi.mode(WIFI_AP) && wifiApStart();
  if (!apStarted) {
    Serial.println("WLAN konnte nicht gestartet werden!");
    currentState = "error";
    currentMessage = "WLAN-Start fehlgeschlagen.";
    diagnosticEvent("WLAN", "Access Point Start fehlgeschlagen", true);
  } else {
    Serial.print("WLAN: "); Serial.println(WIFI_SSID);
    Serial.print("Adresse: http://"); Serial.println(WiFi.softAPIP());
    diagnosticEvent("WLAN", String("AP bereit, SSID=") + WIFI_SSID + ", max. Clients " + (int)RB_AP_MAX_CLIENTS);
  }
  bootRamMark("Nach WLAN-AP");

  ramTraceMark(RT_BOOT);
  httpStartSampler();
  static const char *requestHeaders[] = {"If-None-Match", "Origin"};
  web.collectHeaders(requestHeaders, 2);
  httpRoute("/", HTTP_GET, onHomePage);
  httpRoute("/api/status", HTTP_GET, onStatus);
  httpRouteGuarded("/api/sign", onSignInfo);
  httpRoute("/api/sign/scan", HTTP_POST, onSignScan);
  httpRoute("/api/wifi", HTTP_GET, onWifiInfo);
  httpRoute("/api/wifi/password", HTTP_POST, onWifiPassword);
  httpRoute("/api/wifi/settings", HTTP_POST, onWifiSettings);
  httpRoute("/api/sign/save", HTTP_POST, onSignSave);
  httpRoute("/api/sign/use", HTTP_POST, onSignUse);
  httpRoute("/api/sign/back", HTTP_POST, onSignBack);
  httpRoute("/api/sign/forget", HTTP_POST, onSignForget);
  httpRouteGuarded("/api/font", onFontJson);
  httpRoute("/api/diagnostics", HTTP_GET, onDiagnosticsJson);
  httpRoute("/api/diagnostics.txt", HTTP_GET, onDiagnosticsDownload);
  httpRoute("/api/ram.txt", HTTP_GET, onRamTraceDownload);
  httpRoute("/api/http.txt", HTTP_GET, onHttpTraceDownload);
#if RB_TEST_HANG
  httpRoute("/api/test/hang", HTTP_GET, onTestHang);
#endif
  httpRouteGuarded("/api/program", onProgramGet);
  httpRoute("/api/program/set", HTTP_POST, onProgramSet);
  httpRoute("/api/program/add", HTTP_POST, onProgramAdd);
  httpRoute("/api/program/delete", HTTP_POST, onProgramDelete);
  httpRoute("/api/program/move", HTTP_POST, onProgramMove);
  httpRoute("/api/program/show", HTTP_POST, onProgramShow);
  httpRouteGuarded("/api/library", onLibraryList);
  httpRouteGuarded("/api/library/get", onLibraryGet);
  httpRoute("/api/library/init", HTTP_POST, onLibraryInit);
  httpRoute("/api/library/save", HTTP_POST, onLibrarySave);
  httpRoute("/api/library/delete", HTTP_POST, onLibraryDelete);
  httpRoute("/api/library/move", HTTP_POST, onLibraryMove);
  httpRoute("/api/library/shortcut", HTTP_POST, onLibraryShortcut);
  httpRoute("/api/library/send", HTTP_POST, onLibrarySend);
  httpRoute("/api/block/save", HTTP_POST, v042SaveBlock);
  httpRoute("/api/block/clone", HTTP_POST, v042CloneBlock);
  httpRoute("/api/block/show", HTTP_POST, v042SendDraftBand);
  httpRouteGuarded("/api/block/get", v042GetBlock);
  httpRoute("/api/block/load", HTTP_POST, v042LoadBlock);
  httpRoute("/api/block/send", HTTP_POST, v042SendBlock);
  httpRoute("/api/block/reset", HTTP_POST, v042ResetBlock);
  httpRoute("/api/block/meta", HTTP_POST, v042BlockMeta);
  httpRouteGuarded("/api/collections", v042ListCollections);
  httpRouteGuarded("/api/collections/get", v042GetCollection);
  httpRoute("/api/collections/save", HTTP_POST, v042SaveCollection);
  httpRoute("/api/collections/delete", HTTP_POST, v042DeleteCollection);
  httpRoute("/api/collections/move", HTTP_POST, v044MoveCollection);
  httpRoute("/api/collections/run", HTTP_POST, v042RunCollection);
  httpRoute("/api/collections/stop", HTTP_POST, v042StopCollection);
  httpRouteGuarded("/api/shortcuts", v042GetShortcuts);
  httpRoute("/api/shortcuts/set", HTTP_POST, v042SetShortcut);
  httpRoute("/api/shortcuts/run", HTTP_POST, v042RunShortcut);
  httpRoute("/apple-touch-icon.png", HTTP_GET, v042ServeIcon);
  httpRoute("/favicon.ico", HTTP_GET, v042ServeIcon);
  httpRoute("/api/text", HTTP_POST, queueText);
  httpRoute("/api/brightness", HTTP_POST, queueBrightness);
  httpRoute("/api/speed", HTTP_POST, queueSpeed);
  httpRoute("/api/mode", HTTP_POST, queueMode);
  httpRoute("/api/power", HTTP_POST, queuePower);
  httpRoute("/api/ambience", HTTP_POST, queueAmbience);
  httpRoute("/api/anim/test", HTTP_POST, queueAnimTest);
  httpRouteGuarded("/api/anim/list", onAnimList);
  httpRoute("/api/anim/get", HTTP_GET, onAnimGet);
  httpRoute("/api/anim/thumb", HTTP_GET, onAnimThumb);
  httpRoute("/api/anim/put", HTTP_POST, onAnimPut);
  httpRoute("/api/anim/send", HTTP_POST, onAnimSend);
  httpRoute("/api/anim/rename", HTTP_POST, onAnimRename);
  httpRoute("/api/anim/delete", HTTP_POST, onAnimDelete);
  httpRoute("/api/anim/move", HTTP_POST, onAnimMove);
  web.onNotFound([]() { httpBegin(); if (rbTxActive) rbTxReply("?"); else respond(false, "Nicht gefunden.", 404); httpEnd(); });
  if (apStarted) {
    web.begin();
    Serial.println("Webserver bereit.");
    diagnosticEvent("HTTP", "Webserver gestartet");
  } else {
    Serial.println("Webserver nicht gestartet (kein WLAN-AP).");
  }
}

void loop() {
  // Read once per loop; timer callback uses this cached value without Wi-Fi calls.
  rbBeat = millis();
  httpClientsCached = WiFi.softAPgetStationNum();
  web.handleClient();
#if RB_TEST_HANG
  if (rbTestHangAt && (int32_t)(millis() - rbTestHangAt) >= 0) {
    rbTestHangAt = 0;
    diagnosticEvent("TEST", "Absichtlicher Hang: loop() blockiert", true);
    Serial.println("[TEST] loop() wird absichtlich blockiert");
    rbPhase("test_hang");
    for (;;) delay(100);
  }
#endif
  rbProgStopApply();
  rb61UpPoll();
  v042Tick();
  // Seitenband freigeben, sobald kein Blockauftrag und kein Programm mehr laeuft (RB_BAND_DYNAMIC).
  if (rb42BandAllocated() && nextJob == NONE && !v042IsPlaying() && currentState != "queued" && currentState != "sending") rb42BandRelease();
  if (nextJob == NONE && controlIdleUntilMs &&
      (int32_t)(millis() - controlIdleUntilMs) >= 0) {
    disconnectSign(); controlIdleUntilMs = 0;
  }
  const uint8_t wifiClients = WiFi.softAPgetStationNum();
  if (wifiClients != knownWifiClients) {
    knownWifiClients = wifiClients;
    diagnosticEvent("WLAN", String("Verbundene Clients: ") + wifiClients + " [" + rbStationEnds() + "]");
  }
  wifiEventDrain();
  wifiPoll();   // AP-Neustart nach Passwortwechsel, BOOT-Taste
  if (nextJob != NONE) {
    const Job job = nextJob;
    const uint8_t color = pendingColor;
    const uint8_t brightness = pendingBrightness;
    const uint8_t mode = pendingMode;
    const uint8_t speed = pendingSpeed;
    const uint8_t pageIndex = pendingPage;
    const String text = pendingText;
    nextJob = NONE;
    currentState = "sending";
    currentMessage = "Bluetooth-Übertragung läuft …";
    const uint32_t started = millis();
    diagnosticEvent("JOB", job == TEXT ? "Textübertragung startet"
      : job == PAGE ? "Seitenübertragung startet"
      : job == BAND ? "Blockband-Übertragung startet"
      : job == SPEED ? "Tempowechsel startet"
      : job == MODE ? "Moduswechsel startet"
      : job == POWER ? "Anzeige Ein/Aus startet" : job == AMBIENCE ? "Ambiente startet" : job == ANIM ? (rb61PendingAnimId ? "Animation startet" : "Animationstest startet") : "Helligkeit startet");
    ramActiveJob = ++ramJobSeq;
    ramActiveJobType = (uint8_t)job;
    rbTxActive = rbTxLongJob(job);    // bei Datenuebertragungen beantworten die Routen nur noch Status/Warteseite/409
    rbTxWebLastMs = 0;
    bool ok = runJob(job, color, brightness, text, mode, speed, pageIndex);
    // Restart a failed picture upload from packet 1; never resume a partial bitmap.
    // No automatic retry of manual BLE control commands (they may have taken effect).
    if (!ok && (job==TEXT || job==BAND || job==PAGE || job==AMBIENCE) &&
        currentMessage.indexOf("nicht bestätigt")>=0) {
      diagnosticEvent("BLE", "Vollständiger Wiederholungsversuch (1/1) nach Paketfehler");
      disconnectSign();
      rbTxDelay(400, "job_retry");
      ok=runJob(job, color, brightness, text, mode, speed, pageIndex);
    }
    rbTxActive = false;
    const bool finishedScrollGroup = (job == TEXT && rb43CurrentGroup);
    // Bricht die Uebertragung nach Beginn der Datenpakete ab, zeigt die Tafel das Herstellerbild; die
    // Markierung „auf der Tafel“ des zuletzt gesendeten Eintrags waere dann falsch und wird entfernt.
    if (!ok && rbTxDataStarted) { rbOnClear(); rbPendKind = 0; rbPendId = 0; }
    rbTxDataStarted = false;
    v042AfterJob(job, ok);
    rbProgStopApply();
    // A completed one-shot scrollband must not hijack the next ordinary text upload.
    if (finishedScrollGroup) rb43CurrentGroup = false;
    ramTraceMark(RT_JOB_END);
    ramActiveJob = 0;
    ramActiveJobType = NONE;
    diagnostics.lastJobDurationMs = millis() - started;
    currentState = ok ? "ok" : "error";
    if (ok) ++diagnostics.jobsOK;
    else ++diagnostics.jobsFailed;
    diagnosticEvent("JOB", String(ok ? "OK" : "FEHLER") +
                    " nach " + diagnostics.lastJobDurationMs + " ms: " + currentMessage, !ok);
    Serial.println(currentMessage);

  }
  delay(3);
}
