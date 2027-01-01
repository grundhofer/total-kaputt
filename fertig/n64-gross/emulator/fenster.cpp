// Fenster fuer die N64-Fassung: derselbe ares-Kern samt Startzustand und Zeitmodell wie n64pruef,
// dazu Bild, Ton und Tasten ueber SDL3 (liegt bei ares in ketten/n64/). Kein BIOS noetig.
#include <n64/n64.hpp>
#include <nall/arguments.hpp>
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
#define main pruef_main        // Kern-Anbindung aus dem Pruefprogramm uebernehmen, nur sein main() nicht
#include "n64pruef.cpp"
#undef main
#include <SDL3/SDL.h>
namespace nall { auto main(Arguments) -> void {} }

static SDL_AudioStream* lautsprecher = nullptr;
static SDL_Gamepad* spielpad = nullptr; static SDL_Gamepad* zweitpad = nullptr;
static vector<float> tonBild;
static bool stumm = false; static int ruettelWechsel = 0;

struct Fenster : Umgebung {
  auto audio(Node::Audio::Stream s) -> void override {
    while(s->pending()) { f64 p[8] = {}; s->read(p); tonBild.push_back(p[0]); tonBild.push_back(p[1]); }
  }
  auto input(Node::Input::Input n) -> void override {
    if(auto r = n->cast<Node::Input::Rumble>()) {
      static bool altZwei[2]; bool zwei = false; for(auto p = n->parent().lock(); p; p = p->parent().lock()) zwei |= p->name() == "Controller Port 2";
      bool& alt = altZwei[zwei]; SDL_Gamepad* pad = zwei ? zweitpad : spielpad;
      if(r->enable() != alt) { alt = r->enable(); ruettelWechsel++; if(pad) SDL_RumbleGamepad(pad, alt ? 0xa000 : 0, alt ? 0xc000 : 0, alt ? 5000 : 0); }
      return;
    }
    Umgebung::input(n);
  }
} fenster;

// Tastatur: Lage der Taste zaehlt, auf deutscher und englischer Tastatur gleich beschriftet
static const std::map<int, const char*> TASTE = {
  {SDL_SCANCODE_SPACE, "A"}, {SDL_SCANCODE_X, "Z"}, {SDL_SCANCODE_Q, "B"}, {SDL_SCANCODE_F, "L"}, {SDL_SCANCODE_R, "R"},
  {SDL_SCANCODE_RETURN, "Start"}, {SDL_SCANCODE_ESCAPE, "Start"},
  {SDL_SCANCODE_W, "C-Up"}, {SDL_SCANCODE_S, "C-Down"}, {SDL_SCANCODE_A, "C-Left"}, {SDL_SCANCODE_D, "C-Right"},
  {SDL_SCANCODE_I, "Up"}, {SDL_SCANCODE_K, "Down"}, {SDL_SCANCODE_J, "Left"}, {SDL_SCANCODE_L, "Right"}};
static bool unten[SDL_SCANCODE_COUNT];

static void tastenZuPad() {
  for(auto& [_, n] : tasten) eingabe[n] = 0;
  for(auto& [_, n] : tasten) eingabe["2 " + n] = 0;
  for(auto& [s, n] : TASTE) if(unten[s]) eingabe[n] = 1;
  // Pfeile: erst langsam, nach einer Drittelsekunde schnell. Umschalt: fein
  static int seit = 0;
  double x = unten[SDL_SCANCODE_RIGHT] - unten[SDL_SCANCODE_LEFT], y = unten[SDL_SCANCODE_DOWN] - unten[SDL_SCANCODE_UP];
  // Jeder neue Druck gibt vier Bilder lang einen Anstoss: die Menues zaehlen den Stick erst ab 45 von 85, blosses Antippen blieb darunter
  static int anstoss = 0; static double ax = 0, ay = 0, vx = 0, vy = 0;
  if((x || y) && (x != vx || y != vy)) anstoss = 4, ax = x, ay = y;
  vx = x; vy = y;
  if(anstoss && !x && !y) x = ax, y = ay;
  seit = x || y ? seit + 1 : 0;
  double v = unten[SDL_SCANCODE_LSHIFT] || unten[SDL_SCANCODE_RSHIFT] ? 25 : std::min(100, (anstoss ? 52 : 40) + std::max(0, seit - 10) * 3);
  if(anstoss) anstoss--;
  if(x && y) v *= 0.75;
  x *= v; y *= v;
  for(int w = 0; w < 2; w++) if(SDL_Gamepad* pad = w ? zweitpad : spielpad) {
    Text vor = w ? "2 " : ""; double x2 = 0, y2 = 0; double& x1 = w ? x2 : x; double& y1 = w ? y2 : y;
    auto achse = [&](SDL_GamepadAxis a) { return SDL_GetGamepadAxis(pad, a) / 327.67; };
    auto knopf = [&](SDL_GamepadButton b) { return SDL_GetGamepadButton(pad, b); };
    double sx = achse(SDL_GAMEPAD_AXIS_LEFTX), sy = achse(SDL_GAMEPAD_AXIS_LEFTY), cx = achse(SDL_GAMEPAD_AXIS_RIGHTX), cy = achse(SDL_GAMEPAD_AXIS_RIGHTY);
    if(std::hypot(sx, sy) > 10) x1 = sx, y1 = sy;
    auto an = [&](const char* n, bool b) { if(b) eingabe[vor + n] = 1; };
    an("A", knopf(SDL_GAMEPAD_BUTTON_SOUTH)); an("B", knopf(SDL_GAMEPAD_BUTTON_WEST) || knopf(SDL_GAMEPAD_BUTTON_EAST));
    an("Z", achse(SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 40 || achse(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 40);
    an("L", knopf(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER)); an("R", knopf(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)); an("Start", knopf(SDL_GAMEPAD_BUTTON_START));
    an("Up", knopf(SDL_GAMEPAD_BUTTON_DPAD_UP)); an("Down", knopf(SDL_GAMEPAD_BUTTON_DPAD_DOWN));
    an("Left", knopf(SDL_GAMEPAD_BUTTON_DPAD_LEFT)); an("Right", knopf(SDL_GAMEPAD_BUTTON_DPAD_RIGHT));
    an("C-Left", cx < -50); an("C-Right", cx > 50); an("C-Up", cy < -50); an("C-Down", cy > 50);
    if(w) eingabe["2 X-Axis"] = x2, eingabe["2 Y-Axis"] = y2;
  }
  eingabe["X-Axis"] = x; eingabe["Y-Axis"] = y;
}

// Probe ohne Fenster: Zeilen "VI-Bild Taste an|aus", "VI-Bild bild Datei.bmp", "VI-Bild ende"
struct Schritt { s64 bild; Text was, wert; };

int main(int argc, char** argv) {
  Text romPfad, probe; vector<Schritt> plan;
  for(int i = 1; i < argc; i++) {
    Text a = argv[i];
    if(a == "--stumm") stumm = true;
    else if(a == "--ram4") N::system.expansionPak = false;
    else if(a == "--probe" && i + 1 < argc) probe = argv[++i];
    else if(a == "--eeprom" && i + 1 < argc) eepromPfad = argv[++i];
    else if(a[0] == '-') abbruch(2, "fenster ROM [--stumm] [--ram4] [--eeprom DATEI] [--probe DATEI]");
    else romPfad = a;
  }
  if(romPfad.empty()) abbruch(2, "ROM fehlt");
  if(!probe.empty()) {
    std::ifstream f(probe); Text z;
    while(std::getline(f, z)) { std::stringstream q(z); Schritt s; if(q >> s.bild >> s.was) { q >> s.wert; plan.push_back(s); } }
    if(plan.empty()) abbruch(2, "Probe leer oder nicht da: %s", probe.c_str());
  }

  auto rom = datei(romPfad);
  if(rom.size() < 0x1000 || rom[0] != 0x80) abbruch(2, "keine .z64-ROM: %s", romPfad.c_str());
  rom.resize((rom.size() + 3) & ~3);
  fenster.modulPak->append("program.rom", std::span<const u8>(rom));
  fenster.modulPak->setAttribute("title", "Bruchlast");
  fenster.modulPak->setAttribute("region", "NTSC");
  fenster.modulPak->setAttribute("cic", "CIC-NUS-6102");
  eepromLaden(fenster);
  protokoll = fopen("/dev/null", "w");

  SDL_SetAppMetadata("Total Kaputt 64", "1", "bruchlast.n64");
  if(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | (stumm ? 0 : SDL_INIT_AUDIO))) abbruch(2, "SDL: %s", SDL_GetError());
  SDL_Window* w; SDL_Renderer* r;
  if(!SDL_CreateWindowAndRenderer("Total Kaputt 64", 960, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY, &w, &r)) abbruch(2, "SDL: %s", SDL_GetError());
  SDL_SetRenderLogicalPresentation(r, 320, 240, SDL_LOGICAL_PRESENTATION_INTEGER_SCALE);
  SDL_HideCursor();
  SDL_Texture* t = nullptr; u32 tb = 0, th = 0;
  if(!stumm) {
    SDL_AudioSpec s{SDL_AUDIO_F32, 2, 48000};
    lautsprecher = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &s, nullptr, nullptr);
    if(!lautsprecher) fprintf(stderr, "Kein Ton: %s\n", SDL_GetError());
  }

  setenv("GRANITE_VULKAN_LIBRARY", MOLTENVK, 0);
  setenv("MVK_CONFIG_LOG_LEVEL", "0", 0);
  ares::platform = &fenster;
  N::option("Enable GPU acceleration", "true");
  N::option("Quality", "SD");
  N::option("Homebrew Mode", "true");
  N::option("Recompiler", "true");
  Node::System wurzel;
  if(!N::load(wurzel, "[Nintendo] Nintendo 64 (NTSC)")) abbruch(2, "ares laedt nicht");
  auto port = [&](Node::Port p, const char* geraet) {
    if(!p) abbruch(2, "Anschluss fehlt");
    if(geraet) p->allocate(geraet); else p->allocate();
    p->connect();
  };
  port(wurzel->find<Node::Port>("Cartridge Slot"), nullptr);
  auto p1 = wurzel->find<Node::Port>("Controller Port 1");
  port(p1, "Gamepad");
  port(p1->find<Node::Port>("Gamepad/Pak"), "Rumble Pak");
  wurzel->power(false);
  vulkan.load({});
  rdpBefehl = rdpHaken;
  rdpSyncFull = rdpSyncHaken;
  starten(rom);

  bool ende = false, tonLaeuft = false; size_t naechster = 0; s64 bild = 0;
  u64 faellig = SDL_GetTicksNS(), rechenNs = 0, laengstesNs = 0; int leer = 0, zuLang = 0; const u64 beginn = faellig;
  const double VI = 1e9 / 59.8261;
  while(!ende) {
    for(; naechster < plan.size() && plan[naechster].bild <= bild; naechster++) {
      auto& s = plan[naechster];
      if(s.was == "ende") ende = true;
      else if(s.was == "bild") {
        if(auto b = SDL_RenderReadPixels(r, nullptr)) SDL_SaveBMP(b, s.wert.c_str()), SDL_DestroySurface(b);
        else fprintf(stderr, "Bild: %s\n", SDL_GetError());
      } else {
        SDL_Event e{}; e.type = s.wert == "an" ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
        e.key.scancode = SDL_GetScancodeFromName(s.was.c_str());
        if(!e.key.scancode) abbruch(2, "Taste unbekannt: %s", s.was.c_str());
        SDL_PushEvent(&e);
      }
    }
    SDL_Event e;
    while(SDL_PollEvent(&e)) switch(e.type) {
      case SDL_EVENT_QUIT: ende = true; break;
      case SDL_EVENT_WINDOW_FOCUS_LOST: memset(unten, 0, sizeof unten); break;
      case SDL_EVENT_GAMEPAD_ADDED:      // das zweite Pad kommt an Anschluss 2, auch mitten im Spiel
        if(!spielpad) spielpad = SDL_OpenGamepad(e.gdevice.which);
        else if(!zweitpad && (zweitpad = SDL_OpenGamepad(e.gdevice.which))) { auto p2 = wurzel->find<Node::Port>("Controller Port 2"); port(p2, "Gamepad"); port(p2->find<Node::Port>("Gamepad/Pak"), "Rumble Pak"); }
        break;
      case SDL_EVENT_GAMEPAD_REMOVED: if(spielpad && SDL_GetGamepadID(spielpad) == e.gdevice.which) SDL_CloseGamepad(spielpad), spielpad = nullptr;
        else if(zweitpad && SDL_GetGamepadID(zweitpad) == e.gdevice.which) { SDL_CloseGamepad(zweitpad), zweitpad = nullptr; wurzel->find<Node::Port>("Controller Port 2")->disconnect(); }
        break;
      case SDL_EVENT_KEY_UP: unten[e.key.scancode] = false; break;
      case SDL_EVENT_KEY_DOWN:
        if(e.key.mod & SDL_KMOD_GUI) break;
        unten[e.key.scancode] = true;
        if(e.key.repeat) break;
        if(e.key.scancode == SDL_SCANCODE_V) SDL_SetWindowFullscreen(w, !(SDL_GetWindowFlags(w) & SDL_WINDOW_FULLSCREEN));
        if(e.key.scancode == SDL_SCANCODE_M && lautsprecher) { static bool aus = false; aus = !aus; SDL_SetAudioStreamGain(lautsprecher, aus ? 0 : 1); }
        break;
    }
    tastenZuPad();

    u64 a = SDL_GetTicksNS(), vz = schirmZaehler; u32 schritte = 0;
    while(!vi.refreshed) {
      if((++schritte & 0xffff) == 0 && SDL_GetTicksNS() - a > 20'000'000'000ull) abbruch(3, "Das Spiel haengt.");
      if(!cpu.instruction()) continue;
      zeitVorher = zeit; zeit += cpu.clock;
      cpu.synchronize();
    }
    vi.refreshed = false; bild++; if(bild % 60 == 0) eepromSichern();      // je Sekunde, geschrieben wird nur bei Aenderung
    if(vi.active()) for(int i = 0; i < 20000 && schirmZaehler == vz; i++) usleep(50);
    u64 d = SDL_GetTicksNS() - a; if(bild > 120) { rechenNs += d; laengstesNs = std::max(laengstesNs, d); zuLang += d > VI; }

    { // Die Bildausgabe verdoppelt 320 Spalten und fuellt die ungeraden mit Mittelwerten. Nur die geraden zeigen: scharfe Punkte
      std::lock_guard<std::mutex> l(schirmSperre);
      u32 teil = schirmB >= 640 ? 2 : 1, b = schirmB / teil;
      if(b && (b != tb || schirmH != th)) {
        if(t) SDL_DestroyTexture(t);
        t = SDL_CreateTexture(r, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, tb = b, th = schirmH);
        SDL_SetTextureScaleMode(t, SDL_SCALEMODE_NEAREST);
      }
      void* z; int breite;
      if(t && SDL_LockTexture(t, nullptr, &z, &breite)) {
        for(u32 y = 0; y < th; y++) for(u32 x = 0; x < tb; x++) ((u32*)((u8*)z + y * breite))[x] = schirm[y * schirmB + x * teil];
        SDL_UnlockTexture(t);
      }
    }
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255); SDL_RenderClear(r);
    if(t) SDL_RenderTexture(r, t, nullptr, nullptr);
    if(naechster >= plan.size() || plan[naechster].was != "bild" || plan[naechster].bild > bild) SDL_RenderPresent(r);

    // Takt: Der Ton gibt das Tempo vor, 40 bis 60 ms Vorrat. Ohne Ton die Uhr
    if(lautsprecher) {
      auto rest = [] { return SDL_GetAudioStreamQueued(lautsprecher) / 384.0; };   // ms
      if(tonLaeuft && rest() < 1) leer++;
      if(!tonBild.empty()) SDL_PutAudioStreamData(lautsprecher, tonBild.data(), tonBild.size() * 4);
      if(!tonLaeuft && rest() > 60) SDL_ResumeAudioStreamDevice(lautsprecher), tonLaeuft = true;
      for(int i = 0; i < 100 && tonLaeuft && rest() > 60; i++) SDL_Delay(1);
    }
    faellig += (u64)VI; u64 jetzt = SDL_GetTicksNS();
    if(!tonLaeuft && faellig > jetzt) SDL_DelayNS(faellig - jetzt);
    if(jetzt > faellig + 100'000'000 || tonLaeuft) faellig = SDL_GetTicksNS();
    tonBild.clear();
    if(rdp.command.crashed || fenster.fertig) ende = true;
  }
  if(!probe.empty()) printf("Probe: %lld VI-Bilder in %.1f s (Soll %.1f s), Rechnen im Mittel %.2f ms, laengstes %.1f ms, %d ueber 16,7 ms, Ton lief %d-mal leer, Ruetteln %d-mal geschaltet, Bild %ux%u, Treiber %s/%s/%s\n",
    (long long)bild, (SDL_GetTicksNS() - beginn) / 1e9, bild * VI / 1e9, rechenNs / 1e6 / std::max<s64>(1, bild - 120), laengstesNs / 1e6, zuLang, leer, ruettelWechsel, tb, th,
    SDL_GetCurrentVideoDriver(), SDL_GetRendererName(r), lautsprecher ? SDL_GetCurrentAudioDriver() : "kein Ton");
  eepromSichern(); fflush(nullptr);
  SDL_Quit();
  _exit(0);
}
