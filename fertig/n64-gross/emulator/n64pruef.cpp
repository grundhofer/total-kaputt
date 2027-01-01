// n64pruef: spielt eine N64-ROM ohne Fenster und ohne Ton ab, folgt einem Eingabeskript,
// speichert Bilder, liest benannte Variablen und misst Zeiten. Beendet sich selbst.
// Kern: ares (ISC-Lizenz). Kein PIF-ROM noetig: der Startzustand wird direkt gesetzt.
#include <n64/n64.hpp>
#include <nall/arguments.hpp>
namespace nall { auto main(Arguments arguments) -> void; }
#include <nall/gdb/server.hpp>
#include <zlib.h>
#include <algorithm>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include <sys/stat.h>
#include <unistd.h>
#include "rdpzeit.hpp"

using namespace ares;
using namespace ares::Nintendo64;
namespace N = ares::Nintendo64;
using std::vector;
using Text = std::string;

static constexpr double TAKT = 187'500'000.0;     // Zeiteinheit in ares: halber CPU-Takt
static constexpr double CPU_TAKT = 93'750'000.0;
static constexpr u32 PRUEF_LOS = 0x4c4f5321;        // wie in messen.h

[[noreturn]] static void abbruch(int code, const char* f, ...) {
  va_list a; va_start(a, f); fprintf(stderr, "n64pruef: "); vfprintf(stderr, f, a); fprintf(stderr, "\n"); va_end(a);
  fflush(nullptr);
  _exit(code);
}

static vector<u8> datei(const Text& p) {
  std::ifstream f(p, std::ios::binary);
  if(!f) abbruch(2, "Datei fehlt: %s", p.c_str());
  return {std::istreambuf_iterator<char>(f), {}};
}

static Text jtext(const Text& s) {
  Text o = "\"";
  for(char c : s) {
    if(c == '"' || c == '\\') o += '\\', o += c;
    else if(c == '\n') o += "\\n";
    else if((u8)c < 32) o += ' ';
    else o += c;
  }
  return o + "\"";
}

// ---------------------------------------------------------------- Symbole aus der ELF-Datei

struct Symbol { u32 adresse, groesse; bool funktion; };
static std::map<Text, Symbol> symbole;
static vector<std::pair<u32, Text>> funktionen;   // nach Adresse sortiert

static void elfLesen(const Text& pfad) {
  auto d = datei(pfad);
  auto w = [&](size_t o) -> u32 { return o + 4 <= d.size() ? d[o] << 24 | d[o+1] << 16 | d[o+2] << 8 | d[o+3] : 0; };
  auto h = [&](size_t o) -> u32 { return o + 2 <= d.size() ? d[o] << 8 | d[o+1] : 0; };
  if(d.size() < 52 || memcmp(d.data(), "\x7f" "ELF\x01\x02", 6)) abbruch(2, "keine 32-Bit-Big-Endian-ELF: %s", pfad.c_str());
  u32 shoff = w(32), shent = h(46), shnum = h(48);
  for(u32 i = 0; i < shnum; i++) {
    u32 s = shoff + i * shent;
    if(w(s + 4) != 2) continue;
    u32 off = w(s + 16), size = w(s + 20), stroff = w(shoff + w(s + 24) * shent + 16);
    for(u32 e = off; e + 16 <= off + size; e += 16) {
      u32 name = w(e), typ = d[e + 12] & 15;
      if(typ != 1 && typ != 2 && typ != 0) continue;
      Text n = (const char*)&d[stroff + name];
      if(n.empty() || h(e + 14) == 0) continue;
      if(!symbole.count(n) || typ) symbole[n] = {w(e + 4), w(e + 8), typ == 2};
      if(typ == 2) funktionen.push_back({w(e + 4), n});
    }
  }
  std::sort(funktionen.begin(), funktionen.end());
}

static Text funktionBei(u32 pc) {
  auto i = std::upper_bound(funktionen.begin(), funktionen.end(), pc, [](u32 a, auto& b) { return a < b.first; });
  if(i == funktionen.begin()) return "?";
  return std::prev(i)->second;
}

// Angabe: name[+versatz][:typ][*anzahl]
struct Feld { Text text; u32 adresse; Text typ; u32 anzahl; };

static u32 typGroesse(const Text& t) {
  if(t == "u8" || t == "s8") return 1;
  if(t == "u16" || t == "s16") return 2;
  if(t == "u32" || t == "s32" || t == "f32" || t == "hex") return 4;
  if(t == "u64") return 8;
  abbruch(2, "unbekannter Typ: %s", t.c_str());
}

static Feld feld(const Text& s) {
  Feld f{s, 0, "", 1};
  Text n = s;
  if(auto p = n.find('*'); p != Text::npos) f.anzahl = std::stoul(n.substr(p + 1)), n.resize(p);
  if(auto p = n.find(':'); p != Text::npos) f.typ = n.substr(p + 1), n.resize(p);
  u32 versatz = 0;
  if(auto p = n.find('+'); p != Text::npos) versatz = std::stoul(n.substr(p + 1), nullptr, 0), n.resize(p);
  if(n.starts_with("0x")) f.adresse = std::stoul(n, nullptr, 16);
  else {
    auto i = symbole.find(n);
    if(i == symbole.end()) abbruch(2, "Variable nicht in der ELF-Datei: %s", n.c_str());
    f.adresse = i->second.adresse;
    if(f.typ.empty()) f.typ = i->second.groesse == 1 ? "u8" : i->second.groesse == 2 ? "s16" : "s32";
  }
  if(f.typ.empty()) f.typ = "hex";
  f.adresse += versatz;
  typGroesse(f.typ);
  return f;
}

static double lesen(const Feld& f, u32 i = 0) {
  u32 g = typGroesse(f.typ);
  u64 a = (s64)(s32)(f.adresse + i * g);
  if(g == 1) { u8 v = cpu.readDebug<N::Byte>(a); return f.typ == "s8" ? (double)(s8)v : v; }
  if(g == 2) { u16 v = cpu.readDebug<Half>(a); return f.typ == "s16" ? (double)(s16)v : v; }
  if(g == 8) return (double)(cpu.readDebug<Word>(a) << 32 | cpu.readDebug<Word>(a + 4));
  u32 v = cpu.readDebug<Word>(a);
  if(f.typ == "f32") { float x; memcpy(&x, &v, 4); return x; }
  return f.typ == "s32" ? (double)(s32)v : v;
}

static void schreiben(const Feld& f, double x) {
  u64 a = (s64)(s32)f.adresse;
  u32 g = typGroesse(f.typ);
  if(g == 1) cpu.writeDebug<N::Byte>(a, (u8)(s64)x);
  else if(g == 2) cpu.writeDebug<Half>(a, (u16)(s64)x);
  else if(g == 4) {
    u32 v = (u32)(s64)x;
    if(f.typ == "f32") { float y = x; memcpy(&v, &y, 4); }
    cpu.writeDebug<Word>(a, v);
  } else abbruch(2, "setze kann u64 nicht");
}

static Text zahl(double x) {
  char b[64];
  if(x == (s64)x) snprintf(b, 64, "%lld", (long long)x); else snprintf(b, 64, "%.6g", x);
  return b;
}

static Text feldJson(const Feld& f) {
  if(f.anzahl == 1) return zahl(lesen(f));
  Text o = "[";
  for(u32 i = 0; i < f.anzahl; i++) o += (i ? "," : "") + zahl(lesen(f, i));
  return o + "]";
}

// ---------------------------------------------------------------- RDP: Zaehler und Zeitmodell
//
// ares zeichnet sofort, der RDP kostet dort keine Zeit. Hier wird jeder Befehl nachgerechnet:
//   spitze:  max(Takte der Zyklusart, Bytes / 8 je Takt)  = untere Schranke laut Datenblatt
//   konsole: nach Messungen an einer echten Konsole, siehe rdpzeit.hpp

static struct Rdp {
  int verzoegern = 2;                                    // 0 aus, 1 spitze, 2 konsole
  u32 zyklus = 0, farbe = 2, bildTex = 2;
  bool zVergleich = 0, zSchreiben = 0, bildLesen = 0;
  double sx0 = 0, sy0 = 0, sx1 = 320, sy1 = 240;
  // Summen
  double pixel = 0, pixelFuell = 0, spitze = 0, konsole = 0, ladeBytes = 0;
  double zeilen = 0, zeilenEnge = 0;                     // Dreieckszeilen, davon mit Farbe und Z in einer Bank
  u32 farbAdr = 0, zAdr = 0;
  u64 dreiecke = 0, rechtecke = 0, befehle = 0, syncs = 0, zustand = 0;
  s64 frei = 0;                                          // Zeitpunkt, ab dem der RDP leer ist
} rdpM;
static konsole::RdpTiming rdpZeit;

static s64 zeit = 0;           // halbe CPU-Takte seit Start, nach dem laufenden Abgleich
static s64 zeitVorher = 0;     // Beginn des laufenden Abgleichs

static s64 jetztRsp() { return std::clamp<s64>(zeit + rsp.clock, zeitVorher, zeit); }

static void rdpWarten(double takte) { rdpM.frei = std::max(rdpM.frei, jetztRsp()) + (s64)(takte * 3); }

static void rdpKosten(double px) {
  auto& r = rdpM;
  double bytes = r.farbe == 3 ? 4 : r.farbe == 2 ? 2 : 1, spitze;
  if(r.zyklus >= 2) {
    spitze = px * bytes / 8;
    r.pixelFuell += px;
  } else {
    double b = bytes + (r.bildLesen ? bytes : 0) + (r.zVergleich ? 2 : 0) + (r.zSchreiben ? 2 : 0);
    spitze = std::max(px * (r.zyklus + 1), px * b / 8);
    r.pixel += px;
  }
  r.spitze += spitze;
  if(r.verzoegern == 1) rdpWarten(spitze);
}

static void rdpLaden(double bytes) {
  auto& r = rdpM;
  r.ladeBytes += bytes;
  r.spitze += bytes / 8;
  if(r.verzoegern == 1) rdpWarten(bytes / 8);
}

static void rdpHaken(u32 code, const u32* w, u32 laenge) {
  auto& r = rdpM;
  r.befehle++;
  u64 w64[22];
  for(u32 i = 0; i < laenge && i < 22; i++) w64[i] = (u64)w[i * 2] << 32 | w[i * 2 + 1];
  double k = rdpZeit.cost(w64, code);
  if(r.frei < jetztRsp()) k += konsole::RdpTiming::kStartLatency;
  r.konsole += k;
  if(r.verzoegern == 2) rdpWarten(k), N::rdpPipeTakte += (u32)k;
  if(code >= 0x08 && code <= 0x0f) {
    auto q = [](u32 v) { return (double)((s32)(v << 18) >> 18) / 4; };
    auto f = [](u32 v) { return (double)(s32)v / 65536; };
    double yl = q(w[0]), ym = q(w[1] >> 16), yh = q(w[1]);
    double xl = f(w[2]), dl = f(w[3]), xh = f(w[4]), dh = f(w[5]), xm = f(w[6]), dm = f(w[7]);
    double y0 = std::floor(yh), px = 0, zeilen = 0;
    for(double y = std::max(y0, r.sy0); y < std::min(std::ceil(yl), r.sy1); y++) {
      double oben = std::max(y, yh), unten = std::min(y + 1, yl), m = (oben + unten) / 2;
      if(unten <= oben) continue;
      double a = xh + dh * (m - y0), b = m < ym ? xm + dm * (m - y0) : xl + dl * (m - ym);
      double li = std::clamp(std::min(a, b), r.sx0, r.sx1), re = std::clamp(std::max(a, b), r.sx0, r.sx1);
      px += (re - li) * (unten - oben);
      zeilen++;
    }
    r.dreiecke++;
    r.zeilen += zeilen;
    if((r.zVergleich || r.zSchreiben) && r.farbAdr >> 20 == r.zAdr >> 20) r.zeilenEnge += zeilen;
    rdpKosten(px);
    return;
  }
  auto o = [&](int wort, int bit) { return (w[wort] >> bit & 0xfff) / 4.0; };
  switch(code) {
  case 0x24: case 0x25: case 0x36: {
    double x1 = o(0, 12), y1 = o(0, 0), x0 = o(1, 12), y0 = o(1, 0);
    if(r.zyklus >= 2) x1 = std::floor(x1) + 1, y1 = std::floor(y1) + 1;
    x0 = std::clamp(x0, r.sx0, r.sx1); x1 = std::clamp(x1, r.sx0, r.sx1);
    y0 = std::clamp(y0, r.sy0, r.sy1); y1 = std::clamp(y1, r.sy0, r.sy1);
    double b = std::max(0.0, x1 - x0), h = std::max(0.0, y1 - y0);
    r.rechtecke++;
    rdpKosten(b * h);
    break; }
  case 0x29: r.syncs++; break;
  case 0x2d: r.sx0 = o(0, 12), r.sy0 = o(0, 0), r.sx1 = o(1, 12), r.sy1 = o(1, 0); break;
  case 0x2f:
    r.zustand++;
    r.zyklus = w[0] >> 20 & 3;
    r.zVergleich = w[1] >> 4 & 1; r.zSchreiben = w[1] >> 5 & 1; r.bildLesen = w[1] >> 6 & 1;
    break;
  case 0x30: rdpLaden((o(1, 12) - o(0, 12) + 1) * 2); break;
  case 0x33: rdpLaden((((w[1] >> 12 & 0xfff) - (w[0] >> 12 & 0xfff) + 1) << r.bildTex) / 2.0); break;
  case 0x34: rdpLaden((o(1, 12) - o(0, 12) + 1) * (o(1, 0) - o(0, 0) + 1) * (1 << r.bildTex) / 2.0); break;
  case 0x3d: r.bildTex = w[0] >> 19 & 3; break;
  case 0x3e: r.zAdr = w[1] & 0xffffff; break;
  case 0x3f: r.farbe = w[0] >> 19 & 3; r.farbAdr = w[1] & 0xffffff; break;
  }
}

static bool rdpSyncHaken() {
  if(!rdpM.verzoegern) return false;
  s64 ende = std::max(rdpM.frei, jetztRsp());
  s64 rest = std::max<s64>(1, ende - zeitVorher);    // die Warteschlange zaehlt ab Beginn des Abgleichs
  return N::queue.insert(Queue::DP_SyncFull, (u32)rest);
}

// ---------------------------------------------------------------- Anbindung an ares

static std::map<Text, double> eingabe;               // Name in ares -> Wert; zweites Pad: "2 " davor
static vector<u32> schirm; static u32 schirmB = 0, schirmH = 0;
static std::atomic<u64> schirmZaehler = 0;
static std::mutex schirmSperre;
static FILE* protokoll = nullptr;
static Text protokollText;
static vector<s16> ton;
static bool tonAn = false;

struct Umgebung : ares::Platform {
  std::shared_ptr<vfs::directory> systemPak = std::make_shared<vfs::directory>();
  std::shared_ptr<vfs::directory> modulPak = std::make_shared<vfs::directory>();
  bool fertig = false;

  auto attach(Node::Object node) -> void override {
    if(auto s = node->cast<Node::Audio::Stream>()) s->setResamplerFrequency(48000);
  }
  auto pak(Node::Object node) -> std::shared_ptr<vfs::directory> override {
    if(node->name() == "Nintendo 64") return systemPak;
    if(node->name() == "Nintendo 64 Cartridge") return modulPak;
    return std::make_shared<vfs::directory>();
  }
  auto event(ares::Event e) -> void override { if(e == ares::Event::Shutdown) fertig = true; }
  auto log(Node::Debugger::Tracer::Tracer, string_view m) -> void override {
    fwrite(m.data(), 1, m.size(), protokoll);
    protokollText.append(m.data(), m.size());
  }
  auto status(string_view m) -> void override {
    Text t(m.data(), m.size());
    if(t.find("fail") != Text::npos || t.find("No RDP") != Text::npos) abbruch(2, "%s", t.c_str());
  }
  auto video(Node::Video::Screen, const u32* d, u32 pitch, u32 b, u32 h) -> void override {
    std::lock_guard<std::mutex> l(schirmSperre);
    schirm.resize(b * h); schirmB = b; schirmH = h;
    for(u32 y = 0; y < h; y++) memcpy(&schirm[y * b], (const u8*)d + y * pitch, b * 4);
    schirmZaehler++;
  }
  auto audio(Node::Audio::Stream s) -> void override {
    while(s->pending()) {
      f64 p[8] = {};
      s->read(p);
      if(tonAn) for(int i = 0; i < 2; i++) ton.push_back((s16)std::clamp(p[i] * 32767, -32768.0, 32767.0));
    }
  }
  auto input(Node::Input::Input n) -> void override {
    Text name = (const char*)n->name();
    for(auto p = n->parent().lock(); p; p = p->parent().lock()) if(p->name() == "Controller Port 2") { name = "2 " + name; break; }
    auto i = eingabe.find(name);
    double v = i == eingabe.end() ? 0 : i->second;
    if(auto b = n->cast<Node::Input::Button>()) b->setValue(v != 0);
    if(auto a = n->cast<Node::Input::Axis>()) a->setValue((s64)(v * 327.67));
  }
} umgebung;

// EEPROM des Moduls (4 Kbit). Fehlt die Datei, ist es neu und leer. Ohne Dateinamen hat das Modul keines, wie bisher
static Text eepromPfad;
static void eepromLaden(Umgebung& u) {
  if(eepromPfad.empty()) return;
  vector<u8> e(512, 0xff); if(std::ifstream f{eepromPfad, std::ios::binary}) f.read((char*)e.data(), 512);
  u.modulPak->append("save.eeprom", std::span<const u8>(e));
}
static void eepromSichern() {      // erst daneben, dann umbenennen: ein Abbruch laesst den alten Stand heil
  if(eepromPfad.empty() || cartridge.eeprom.size != 512) return;
  static vector<u8> alt; vector<u8> e(512); for(u32 i = 0; i < 512; i++) e[i] = cartridge.eeprom.read<N::Byte>(i);
  if(e == alt) return;
  Text neu = eepromPfad + ".neu"; FILE* f = fopen(neu.c_str(), "wb");
  if(!f || fwrite(e.data(), 1, 512, f) != 512 || fclose(f) || rename(neu.c_str(), eepromPfad.c_str())) { fprintf(stderr, "Spielstand nicht gesichert: %s\n", eepromPfad.c_str()); return; }
  alt = e;
}

// Zustand nach IPL1/IPL2 laut n64brew-Wiki (PIF-NUS, "Boot process"). Es wird kein Nintendo-Code
// gebraucht: IPL3 kommt aus der ROM und ist bei libdragon frei.
static void starten(const vector<u8>& rom) {
  for(u32 i = 0; i < 0x1000; i += 4)
    rsp.dmem.write<Word>(i, rom[i] << 24 | rom[i+1] << 16 | rom[i+2] << 8 | rom[i+3]);
  cpu.ipu.r[11].u64 = 0xffff'ffff'a400'0040ull;   // t3
  cpu.ipu.r[19].u64 = 0;                          // s3: 0 = Modul
  cpu.ipu.r[20].u64 = 1;                          // s4: 1 = NTSC
  cpu.ipu.r[21].u64 = 0;                          // s5: 0 = Kaltstart
  cpu.ipu.r[22].u64 = 0x3f;                       // s6: Startwert CIC 6102
  cpu.ipu.r[23].u64 = 0;                          // s7
  cpu.ipu.r[29].u64 = 0xffff'ffff'a400'1ff0ull;   // sp
  cpu.ipu.r[31].u64 = 0xffff'ffff'a400'1550ull;   // ra
  cpu.setControlRegister(12, 0x3400'0000);        // Status
  cpu.setControlRegister(16, 0x0006'e463);        // Config
  Thread leer{};
  u32 kopf = rom[0] << 24 | rom[1] << 16 | rom[2] << 8 | rom[3];
  pi.writeWord(0x0460'0014, kopf & 0xff, leer);
  pi.writeWord(0x0460'0018, kopf >> 8 & 0xff, leer);
  pi.writeWord(0x0460'001c, kopf >> 16 & 0xf, leer);
  pi.writeWord(0x0460'0020, kopf >> 20 & 3, leer);
  pif.joyInit();
  pif.io.romLockout = 1;
  pif.intram.bootTimeout = 6 * 187'500'000;
  pif.state = PIF::WaitTerminateBoot;
  cpu.pipeline.setPc(0xffff'ffff'a400'0040ull);
}

static void png(const Text& pfad) {
  std::lock_guard<std::mutex> l(schirmSperre);
  if(schirm.empty()) { fprintf(stderr, "n64pruef: noch kein Bild fuer %s\n", pfad.c_str()); return; }
  vector<u8> roh;
  // 240-Zeilen-Bilder kommen als 640x240 aus der Bildausgabe; Zeilen verdoppeln ergibt 4:3 wie am Fernseher
  u32 mal = schirmH <= 288 ? 2 : 1;
  for(u32 y = 0; y < schirmH * mal; y++) {
    roh.push_back(0);
    for(u32 x = 0; x < schirmB; x++) {
      u32 c = schirm[y / mal * schirmB + x];
      roh.push_back(c >> 16); roh.push_back(c >> 8); roh.push_back(c);
    }
  }
  uLongf n = compressBound(roh.size());
  vector<u8> z(n);
  compress2(z.data(), &n, roh.data(), roh.size(), 6);
  FILE* f = fopen(pfad.c_str(), "wb");
  if(!f) abbruch(2, "kann nicht schreiben: %s", pfad.c_str());
  auto be = [](u32 v) { return vector<u8>{u8(v >> 24), u8(v >> 16), u8(v >> 8), u8(v)}; };
  auto stueck = [&](const char* t, vector<u8> d) {
    auto l = be(d.size()); fwrite(l.data(), 1, 4, f);
    d.insert(d.begin(), t, t + 4);
    fwrite(d.data(), 1, d.size(), f);
    auto c = be(crc32(0, d.data(), d.size())); fwrite(c.data(), 1, 4, f);
  };
  fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
  auto kopf = be(schirmB); for(u8 b : be(schirmH * mal)) kopf.push_back(b);
  for(u8 b : {8, 2, 0, 0, 0}) kopf.push_back(b);
  stueck("IHDR", kopf);
  stueck("IDAT", {z.begin(), z.begin() + n});
  stueck("IEND", {});
  fclose(f);
}

static void wav(const Text& pfad) {
  FILE* f = fopen(pfad.c_str(), "wb");
  if(!f) abbruch(2, "kann nicht schreiben: %s", pfad.c_str());
  u32 n = ton.size() * 2;
  struct __attribute__((packed)) { char r[4]; u32 g; char w[8]; u32 f; u16 t, k; u32 hz, bs; u16 ba, bit; char d[4]; u32 n; }
    k{{'R','I','F','F'}, 36 + n, {'W','A','V','E','f','m','t',' '}, 16, 1, 2, 48000, 192000, 4, 16, {'d','a','t','a'}, n};
  fwrite(&k, 1, sizeof k, f); fwrite(ton.data(), 2, ton.size(), f); fclose(f);
}

// ---------------------------------------------------------------- Eingabeskript

struct Befehl { s64 bild; int zeile; vector<Text> w; };
static const std::map<Text, Text> tasten = {
  {"A","A"}, {"B","B"}, {"Z","Z"}, {"L","L"}, {"R","R"}, {"START","Start"},
  {"HOCH","Up"}, {"RUNTER","Down"}, {"LINKS","Left"}, {"RECHTS","Right"},
  {"C-HOCH","C-Up"}, {"C-RUNTER","C-Down"}, {"C-LINKS","C-Left"}, {"C-RECHTS","C-Right"},
};

static vector<Text> tastenListe(const Text& s) {
  vector<Text> l; std::stringstream q(s); Text t;
  while(std::getline(q, t, '+')) {
    if(t == "nichts") continue;
    auto i = tasten.find(t);
    if(i == tasten.end()) abbruch(2, "unbekannte Taste: %s", t.c_str());
    l.push_back(i->second);
  }
  return l;
}

static vector<Befehl> skriptLesen(const Text& pfad) {
  static const std::map<Text, u32> mindest = {
    {"halte",3}, {"tippe",3}, {"stick",4}, {"bild",3}, {"lies",3}, {"setze",4}, {"erwarte",5},
    {"messen",3}, {"ende",2}, {"halte2",3}, {"tippe2",3}, {"stick2",4}, {"pad2",3}};      // ...2: zweites Pad (pad2 an|aus steckt es ein oder ab)
  vector<Befehl> b; std::ifstream f(pfad);
  if(!f) abbruch(2, "Skript fehlt: %s", pfad.c_str());
  Text z; int nr = 0;
  while(std::getline(f, z)) {
    nr++;
    if(auto p = z.find('#'); p != Text::npos) z.resize(p);
    std::stringstream q(z); vector<Text> w; Text t;
    while(q >> t) w.push_back(t);
    if(w.empty()) continue;
    if(w.size() < 2 || !mindest.count(w[1]) || w.size() < mindest.at(w[1])) abbruch(2, "%s:%d nicht verstanden", pfad.c_str(), nr);
    s64 a, e, s = 1; char r;
    std::stringstream n(w[0]);
    if(!(n >> a)) abbruch(2, "%s:%d Bildnummer fehlt", pfad.c_str(), nr);
    e = a;
    if(n >> r && r == '-') { n >> e; if(n >> r && r == '/') n >> s; }
    for(s64 i = a; i <= e; i += std::max<s64>(1, s)) b.push_back({i, nr, w});
  }
  std::stable_sort(b.begin(), b.end(), [](auto& x, auto& y) { return x.bild < y.bild; });
  if(b.empty() || b.back().w[1] != "ende") abbruch(2, "%s: letzter Befehl muss 'ende' sein", pfad.c_str());
  return b;
}

// ---------------------------------------------------------------- Zaehlerstand

struct Stand {
  s64 zeit; u64 bilder, wechsel; double rspTakte;
  u64 icMiss, dcMiss, dcBack;
  double pixel, fuell, spitze, konsole, lade, zeilen, enge; u64 dreiecke, rechtecke, syncs, zustand;
  u64 bytes[(u32)RBusDevice::NUM_RBUS_HW_DEVICES];
};
static u64 viBilder = 0, bildWechsel = 0;

static Stand stand() {
  Stand s{};
  s.zeit = zeit; s.bilder = viBilder; s.wechsel = bildWechsel; s.rspTakte = rspLaufzeit;
  s.icMiss = cpu.profile.icacheMisses; s.dcMiss = cpu.profile.dcacheMisses; s.dcBack = cpu.profile.dcacheWritebacks;
  s.pixel = rdpM.pixel; s.fuell = rdpM.pixelFuell; s.spitze = rdpM.spitze; s.konsole = rdpM.konsole; s.lade = rdpM.ladeBytes; s.zeilen = rdpM.zeilen; s.enge = rdpM.zeilenEnge;
  s.dreiecke = rdpM.dreiecke; s.rechtecke = rdpM.rechtecke; s.syncs = rdpM.syncs; s.zustand = rdpM.zustand;
  for(u32 i = 0; i < (u32)RBusDevice::NUM_RBUS_HW_DEVICES; i++) s.bytes[i] = rdram.profile.metrics[i].total();
  return s;
}

static Text abschnittJson(const Stand& a, const Stand& b) {
  double n = std::max<double>(1, b.wechsel - a.wechsel), t = (b.zeit - a.zeit) / TAKT;
  double rcp = 62'500.0;   // RCP-Takte je ms
  char o[2048];
  auto by = [&](RBusDevice d) { return (b.bytes[(u32)d] - a.bytes[(u32)d]) / n / 1024; };
  snprintf(o, sizeof o,
    "{\"sekunden\":%.4f,\"vi_bilder\":%llu,\"spielbilder\":%llu,\"spielbilder_je_s\":%.2f,\"ms_je_spielbild\":%.3f,"
    "\"je_spielbild\":{\"rsp_beschaeftigt_ms\":%.3f,\"rdp_spitze_ms\":%.3f,\"rdp_konsole_ms\":%.3f,"
    "\"dreiecke\":%.1f,\"dreieckszeilen\":%.0f,\"zeilen_farbe_z_gleiche_bank\":%.0f,\"rechtecke\":%.1f,\"pixel\":%.0f,\"schirme_320x240\":%.2f,\"fuellpixel\":%.0f,"
    "\"textur_lade_kb\":%.1f,\"moduswechsel\":%.1f,\"cpu_icache_fehler\":%.0f,\"cpu_dcache_fehler\":%.0f,"
    "\"cpu_dcache_rueckschreiben\":%.0f,\"kb_rsp_dma\":%.1f,\"kb_rdp_befehle\":%.1f,\"kb_pi_dma\":%.1f,\"kb_ai_dma\":%.1f}}",
    t, (unsigned long long)(b.bilder - a.bilder), (unsigned long long)(b.wechsel - a.wechsel),
    (b.wechsel - a.wechsel) / std::max(t, 1e-9), 1000 * t / n,
    (b.rspTakte - a.rspTakte) / TAKT * 1000 / n, (b.spitze - a.spitze) / rcp / n, (b.konsole - a.konsole) / rcp / n,
    (b.dreiecke - a.dreiecke) / n, (b.zeilen - a.zeilen) / n, (b.enge - a.enge) / n, (b.rechtecke - a.rechtecke) / n, (b.pixel - a.pixel) / n, (b.pixel - a.pixel) / n / 76800,
    (b.fuell - a.fuell) / n, (b.lade - a.lade) / n / 1024, (b.zustand - a.zustand) / n,
    (b.icMiss - a.icMiss) / n, (b.dcMiss - a.dcMiss) / n, (b.dcBack - a.dcBack) / n,
    by(RBusDevice::SP_DMA), by(RBusDevice::DP_DMA), by(RBusDevice::PI_DMA), by(RBusDevice::AI_DMA));
  return o;
}

// ---------------------------------------------------------------- Ablauf

static const char* HILFE =
  "n64pruef ROM --skript DATEI --aus ORDNER [--elf DATEI] [--start VARIABLE]\n"
  "  --rdp aus|spitze|konsole  Zeitmodell des RDP (Vorgabe konsole; aus = ares unveraendert)\n"
  "  --ram 4|8               RAM in MB (Vorgabe 8)\n"
  "  --eeprom DATEI          Modul mit 4-Kbit-EEPROM, Inhalt bleibt in DATEI (Vorgabe: Modul ohne)\n"
  "  --speicher              RDRAM am Ende als rdram.bin ablegen\n"
  "  --genau                 Interpreter statt Recompiler (langsam)\n"
  "  --ton                   Ton als ton.wav ablegen (es wird nie etwas abgespielt)\n"
  "  --max-sekunden N        Abbruch nach N Sekunden echter Zeit (Vorgabe 300)\n"
  "  --startfrist N          Abbruch, wenn die Startvariable nach N Bildern nicht PRUEF_LOS ist (Vorgabe 900)\n"
  "Rueckgabe: 0 gut, 1 Erwartung verfehlt, 2 Bedienfehler, 3 Absturz der ROM, 4 Zeit abgelaufen\n";

// nall verlangt diese Funktion; ihr Zerlegen der Argumente veraendert Ordnernamen, daher eigenes main().
auto nall::main(nall::Arguments) -> void {}

int main(int argc, char** argv) {
  Text romPfad, elf, skript, aus, startVar; double maxS = 300; u32 startfrist = 900; bool genau = false, abzug = false;
  vector<Text> a(argv + 1, argv + argc);
  for(size_t i = 0; i < a.size(); i++) {
    auto wert = [&]() -> Text { if(++i >= a.size()) abbruch(2, "Wert fehlt nach %s", a[i-1].c_str()); return a[i]; };
    if(a[i] == "--skript") skript = wert();
    else if(a[i] == "--aus") aus = wert();
    else if(a[i] == "--elf") elf = wert();
    else if(a[i] == "--start") startVar = wert();
    else if(a[i] == "--rdp") { auto w = wert(); rdpM.verzoegern = w == "aus" ? 0 : w == "spitze" ? 1 : w == "konsole" ? 2 : -1;
      if(rdpM.verzoegern < 0) abbruch(2, "--rdp aus|spitze|konsole"); }
    else if(a[i] == "--ram") N::system.expansionPak = wert() == "8";
    else if(a[i] == "--genau") genau = true;
    else if(a[i] == "--eeprom") eepromPfad = wert();
    else if(a[i] == "--speicher") abzug = true;
    else if(a[i] == "--ton") tonAn = true;
    else if(a[i] == "--max-sekunden") maxS = std::stod(wert());
    else if(a[i] == "--startfrist") startfrist = std::stoul(wert());
    else if(a[i][0] == '-') abbruch(2, "unbekannt: %s\n%s", a[i].c_str(), HILFE);
    else romPfad = a[i];
  }
  if(romPfad.empty() || skript.empty() || aus.empty()) abbruch(2, "\n%s", HILFE);
  if(elf.empty() && !startVar.empty()) abbruch(2, "--start braucht --elf");
  auto plan = skriptLesen(skript);
  if(!elf.empty()) elfLesen(elf);
  for(auto& b : plan) {   // Namen vorab pruefen, nicht erst nach Minuten
    if(b.w[1] == "lies") for(size_t i = 2; i < b.w.size(); i++) feld(b.w[i]);
    if(b.w[1] == "setze" || b.w[1] == "erwarte") feld(b.w[2]);
    if(b.w[1] == "halte" || b.w[1] == "tippe" || b.w[1] == "halte2" || b.w[1] == "tippe2") tastenListe(b.w[2]);
  }
  mkdir(aus.c_str(), 0755);
  protokoll = fopen((aus + "/protokoll.txt").c_str(), "w");
  if(!protokoll) abbruch(2, "Ordner nicht beschreibbar: %s", aus.c_str());

  auto rom = datei(romPfad);
  if(rom.size() < 0x1000 || rom[0] != 0x80) abbruch(2, "keine .z64-ROM: %s", romPfad.c_str());
  rom.resize((rom.size() + 3) & ~3);
  umgebung.modulPak->append("program.rom", std::span<const u8>(rom));
  umgebung.modulPak->setAttribute("title", "Bruchlast");
  umgebung.modulPak->setAttribute("region", "NTSC");
  umgebung.modulPak->setAttribute("cic", "CIC-NUS-6102");
  eepromLaden(umgebung);

  setenv("GRANITE_VULKAN_LIBRARY", MOLTENVK, 0);
  setenv("MVK_CONFIG_LOG_LEVEL", "0", 0);
  ares::platform = &umgebung;
  N::option("Enable GPU acceleration", "true");
  N::option("Quality", "SD");
  N::option("Homebrew Mode", "true");
  N::option("Recompiler", genau ? "false" : "true");

  Node::System wurzel;
  if(!N::load(wurzel, "[Nintendo] Nintendo 64 (NTSC)")) abbruch(2, "ares laedt nicht");
  auto port = [&](const char* name, const char* geraet) {
    auto p = wurzel->find<Node::Port>(name);
    if(!p) abbruch(2, "Anschluss fehlt: %s", name);
    if(geraet) p->allocate(geraet); else p->allocate();
    p->connect();
  };
  port("Cartridge Slot", nullptr);
  port("Controller Port 1", "Gamepad");
  // zweites Pad: von Anfang an da, wenn das Skript es benutzt und nicht selbst einsteckt
  bool zwei = false, selbst = false; for(auto& b : plan) zwei |= b.w[1].ends_with("2"), selbst |= b.w[1] == "pad2" && b.w[2] == "an";
  if(zwei && !selbst) port("Controller Port 2", "Gamepad");
  wurzel->power(false);
  vulkan.load({});
  rdpBefehl = rdpHaken;
  rdpSyncFull = rdpSyncHaken;
  starten(rom);

  Feld startFeld; if(!startVar.empty()) startFeld = feld(startVar);
  FILE* csv = fopen((aus + "/bilder.csv").c_str(), "w");
  fprintf(csv, "vi_bild,spielbild,rsp_ms,rdp_spitze_ms,rdp_konsole_ms,dreiecke,pixel,icache_fehler,dcache_fehler\n");

  std::map<Text, double> profil; double profilSumme = 0;
  std::map<u32, u32> dauer;             // VI-Bilder je Spielbild -> Anzahl
  std::map<Text, Stand> messAnfang; vector<std::pair<Text, Text>> messungen;
  vector<Text> gelesen, erwartet; vector<Text> bilder; int verfehlt = 0;
  std::map<Text, s64> loslassen;
  s64 startBild = startVar.empty() ? 0 : -1; double startMs = 0;
  size_t naechster = 0; u32 altesBild = 0; u64 letzterWechsel = 0;
  Stand vorher = stand(), beimStart = vorher; int code = 0; Text grund = "ende";
  auto uhr0 = std::chrono::steady_clock::now();
  bool ende = false;

  while(!ende) {
    u64 vz = schirmZaehler;
    // Wache auch innerhalb eines Bildes, falls die ROM oder der Emulator haengt
    auto bild0 = std::chrono::steady_clock::now(); u32 schritte = 0;
    while(!vi.refreshed) {
      if((++schritte & 0xffff) == 0 && std::chrono::duration<double>(std::chrono::steady_clock::now() - bild0).count() > 20) {
        code = 4; grund = "haengt innerhalb eines Bildes bei " + funktionBei((u32)cpu.ipu.pc); break;
      }
      if(!cpu.instruction()) continue;
      s64 c = cpu.clock;
      zeitVorher = zeit; zeit += c;
      if(startBild >= 0) { profil[funktionBei((u32)cpu.ipu.pc)] += c; profilSumme += c; }
      cpu.synchronize();
    }
    if(code) break;
    vi.refreshed = false;
    if(vi.active()) for(int i = 0; i < 20000 && schirmZaehler == vz; i++) usleep(50);
    viBilder++;
    u32 bildAdr = vi.io.dramAddress & ~0xfff;
    if(bildAdr != altesBild) {
      if(startBild >= 0) { if(bildWechsel && letzterWechsel) dauer[viBilder - letzterWechsel]++; bildWechsel++; letzterWechsel = viBilder; }
      altesBild = bildAdr;
    }

    if(startBild < 0) {
      if((u32)(s64)lesen(startFeld) == PRUEF_LOS) { startBild = viBilder; startMs = zeit / TAKT * 1000; beimStart = vorher = stand(); }
      else if(viBilder > startfrist) { code = 3; grund = "Startvariable kam nie auf PRUEF_LOS"; break; }
    }
    auto uhr = std::chrono::duration<double>(std::chrono::steady_clock::now() - uhr0).count();
    if(uhr > maxS) { code = 4; grund = "Zeit abgelaufen"; break; }
    for(auto wort : {"CPU EXCEPTION", "ASSERTION FAILED", "RSP CRASH", "RDP CRASH", "C++ EXCEPTION"})
      if(strcasestr(protokollText.c_str(), wort)) { code = 3; grund = Text("Absturz gemeldet: ") + wort; ende = true; }
    if(rdp.command.crashed) { code = 3; grund = "RDP abgestuerzt"; ende = true; }
    if(umgebung.fertig) { grund = "ROM hat beendet"; ende = true; }
    if(ende) { png(aus + "/absturz.png"); break; }
    if(startBild < 0) continue;

    s64 jetzt = viBilder - startBild;
    auto s = stand();
    fprintf(csv, "%lld,%llu,%.3f,%.3f,%.3f,%llu,%.0f,%llu,%llu\n", (long long)jetzt, (unsigned long long)bildWechsel,
      (s.rspTakte - vorher.rspTakte) / TAKT * 1000, (s.spitze - vorher.spitze) / 62500, (s.konsole - vorher.konsole) / 62500,
      (unsigned long long)(s.dreiecke - vorher.dreiecke), s.pixel - vorher.pixel,
      (unsigned long long)(s.icMiss - vorher.icMiss), (unsigned long long)(s.dcMiss - vorher.dcMiss));
    vorher = s;

    for(auto i = loslassen.begin(); i != loslassen.end();)
      if(jetzt >= i->second) eingabe[i->first] = 0, i = loslassen.erase(i); else ++i;

    for(; naechster < plan.size() && plan[naechster].bild <= jetzt; naechster++) {
      auto& w = plan[naechster].w; auto& t = w[1];
      if(t == "halte") {
        for(auto& [_, n] : tasten) eingabe[n] = 0;
        for(auto& n : tastenListe(w[2])) eingabe[n] = 1;
      } else if(t == "tippe") {
        for(auto& n : tastenListe(w[2])) eingabe[n] = 1, loslassen[n] = jetzt + (w.size() > 3 ? std::stoi(w[3]) : 4);
      } else if(t == "stick") {
        eingabe["X-Axis"] = std::stod(w[2]);
        eingabe["Y-Axis"] = -std::stod(w[3]);      // im Skript zeigt +y nach oben
      } else if(t == "halte2") {
        for(auto& [_, n] : tasten) eingabe["2 " + n] = 0;
        for(auto& n : tastenListe(w[2])) eingabe["2 " + n] = 1;
      } else if(t == "tippe2") {
        for(auto& n : tastenListe(w[2])) eingabe["2 " + n] = 1, loslassen["2 " + n] = jetzt + (w.size() > 3 ? std::stoi(w[3]) : 4);
      } else if(t == "stick2") {
        eingabe["2 X-Axis"] = std::stod(w[2]); eingabe["2 Y-Axis"] = -std::stod(w[3]);
      } else if(t == "pad2") {
        if(w[2] == "an") port("Controller Port 2", "Gamepad"); else if(auto p = wurzel->find<Node::Port>("Controller Port 2")) p->disconnect();
      } else if(t == "bild") {
        char nr[16]; snprintf(nr, 16, "%05lld", (long long)jetzt);
        Text p = aus + "/" + nr + "-" + w[2] + ".png";
        png(p); bilder.push_back(p);
      } else if(t == "lies") {
        Text o = "{\"bild\":" + zahl(jetzt);
        for(size_t i = 2; i < w.size(); i++) o += "," + jtext(w[i]) + ":" + feldJson(feld(w[i]));
        gelesen.push_back(o + "}");
      } else if(t == "setze") {
        schreiben(feld(w[2]), std::stod(w[3]));
      } else if(t == "erwarte") {
        double x = lesen(feld(w[2])), y = std::stod(w[4]);
        bool ok = w[3] == "==" ? x == y : w[3] == "!=" ? x != y : w[3] == "<" ? x < y : w[3] == ">" ? x > y
                : w[3] == "<=" ? x <= y : w[3] == ">=" ? x >= y : (abbruch(2, "Vergleich? %s", w[3].c_str()), false);
        if(!ok) verfehlt++;
        erwartet.push_back("{\"bild\":" + zahl(jetzt) + ",\"zeile\":" + zahl(plan[naechster].zeile) + ",\"was\":" +
          jtext(w[2] + " " + w[3] + " " + w[4]) + ",\"ist\":" + zahl(x) + ",\"gut\":" + (ok ? "true" : "false") + "}");
        printf("%s Bild %lld: %s %s %s (ist %s)\n", ok ? "gut   " : "FEHLER", (long long)jetzt, w[2].c_str(), w[3].c_str(), w[4].c_str(), zahl(x).c_str());
      } else if(t == "messen") {            // erstes Mal beginnt, zweites Mal endet
        if(messAnfang.count(w[2])) messungen.push_back({w[2], abschnittJson(messAnfang[w[2]], s)}), messAnfang.erase(w[2]);
        else messAnfang[w[2]] = s;
      } else if(t == "ende") { ende = true; break; }
    }
  }
  fclose(csv); fclose(protokoll); eepromSichern();
  if(tonAn) wav(aus + "/ton.wav");
  if(abzug) {
    FILE* f = fopen((aus + "/rdram.bin").c_str(), "wb");
    for(u32 i = 0; i < rdram.ram.size; i += 4) { u32 v = cpu.readDebug<Word>((s64)(s32)(0x80000000 | i)); u8 b[4] = {u8(v >> 24), u8(v >> 16), u8(v >> 8), u8(v)}; fwrite(b, 1, 4, f); }
    fclose(f);
  }
  if(!code && verfehlt) code = 1, grund = "Erwartung verfehlt";
  double echt = std::chrono::duration<double>(std::chrono::steady_clock::now() - uhr0).count();

  FILE* f = fopen((aus + "/messwerte.json").c_str(), "w");
  auto liste = [&](const vector<Text>& l) { Text o = "["; for(size_t i = 0; i < l.size(); i++) o += (i ? ",\n    " : "\n    ") + l[i]; return o + "]"; };
  vector<std::pair<double, Text>> p; for(auto& [n, x] : profil) p.push_back({x, n});
  std::sort(p.rbegin(), p.rend());
  vector<Text> pj, mj, bj, dj;
  for(size_t i = 0; i < p.size() && i < 25; i++) { char b[32]; snprintf(b, 32, "%.2f", 100 * p[i].first / profilSumme); pj.push_back("{\"funktion\":" + jtext(p[i].second) + ",\"prozent\":" + b + "}"); }
  for(auto& [n, j] : messungen) mj.push_back("{\"name\":" + jtext(n) + ",\"wert\":" + j + "}");
  for(auto& b : bilder) bj.push_back(jtext(b));
  for(auto& [d, n] : dauer) dj.push_back("{\"vi_bilder\":" + zahl(d) + ",\"anzahl\":" + zahl(n) + "}");
  vector<Text> uhren;                    // Variablen mess_* aus messen.h
  for(auto& [n, y] : symbole) {
    if(!n.starts_with("mess_") || y.groesse != 24 || y.funktion) continue;
    auto u = [&](u32 o, const char* t) { return lesen({"", y.adresse + o, t, 1}); };
    double k = 1000 / (CPU_TAKT / 2), anzahl = u(12, "u32");
    char b[256];
    snprintf(b, sizeof b, "{\"name\":%s,\"anzahl\":%.0f,\"mittel_ms\":%.4f,\"groesste_ms\":%.4f,\"letzte_ms\":%.4f}",
      jtext(n.substr(5)).c_str(), anzahl, anzahl ? u(16, "u64") / anzahl * k : 0, u(8, "u32") * k, u(4, "u32") * k);
    uhren.push_back(b);
  }
  static const char* modell[] = {"aus", "spitze", "konsole"};
  fprintf(f, "{\n  \"ergebnis\":%d,\n  \"grund\":%s,\n  \"rom\":%s,\n  \"start_ms\":%.2f,\n  \"echte_sekunden\":%.2f,\n"
    "  \"rdp_modell\":\"%s\",\n"
    "  \"gesamt\":%s,\n  \"stoppuhren\":%s,\n  \"spielbild_dauer\":%s,\n  \"messungen\":%s,\n  \"gelesen\":%s,\n  \"erwartet\":%s,\n  \"cpu_profil\":%s,\n  \"bilder\":%s\n}\n",
    code, jtext(grund).c_str(), jtext(romPfad).c_str(), startMs, echt, modell[rdpM.verzoegern],
    abschnittJson(beimStart, stand()).c_str(), liste(uhren).c_str(), liste(dj).c_str(), liste(mj).c_str(), liste(gelesen).c_str(), liste(erwartet).c_str(), liste(pj).c_str(), liste(bj).c_str());
  fclose(f);
  printf("%s: %s, %llu VI-Bilder in %.1f s, Ergebnisse in %s\n", code ? "FEHLER" : "gut", grund.c_str(), (unsigned long long)viBilder, echt, aus.c_str());
  fflush(nullptr);
  _exit(code);
}
