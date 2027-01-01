-- Spielt nur mit dem Pad. local s = dofile(... "/spieler.lua"); s.los(function() ... end)
-- Gelesen wird aus dem Speicher (wo eine Zelle zu sehen ist, was gerade gilt), geschrieben nie.
local h = dofile(os.getenv("BL_ORDNER") .. "/hilfe.lua"); local p, q = h.p, h.q; local MD = emu.memType.snesDebug
local s = { h = h, p = p, q = q, zug = 0 }
-- Mitschrift aller Knoepfe nach pad.txt: dieselbe Partie laesst sich damit in bsnes nachspielen (pruefung/gegenprobe.py)
local mit, taste0 = {}, p.taste
function p.taste(a, b, k) taste0(a, b, k); local m = mit[k]; if not m then m = {}; mit[k] = m end; for i = a, b do m[i] = true end end
local function pad_schreiben() local f = assert(io.open(os.getenv("BL_AUSGABE") .. "/pad.txt", "w")); for k, m in pairs(mit) do local a; for i = 1, p.bild() + 1 do if m[i] and not a then a = i elseif a and not m[i] then f:write(string.format("%d-%d:%s\n", a, i - 1, k)); a = nil end end end f:write("ende ", p.bild(), "\n"); f:close() end
local N = { GO=0, FERTIG=2, LAD_N=36, LEVEL=38, RUHT=46, ANSICHT=30, WERKZEUG=32, ZUEND=34, BEFEHL=48, MODUS=50, HAMMER=52, KANONE=54, LADUNG=56, KOSTEN=58, GEFALLEN=60, NB_WEG=62, NB_VOLL=64, ERGEBNIS=66, STUFE=68, BLICK=70, BRAND_N=72, ZUENDUNGEN=74, BAND=104, STURZ=78, ZIEL=80, SPARSAM=82, STARTZ=84, ZIELT=86, DREHBAR=90, ZURUECK=92, EINGRIFFE=96, MASSE=100, ZEITLUPE=22, STEHT=24, VOLL=26, MX=10, MY=12, FEHLTX=106, DRAN=108, PHASE=110, SIEGER=112, ZUG=114, BEDENK=116, ZITTER=120, STUETZE=122, SEIL=124, SEILX=126, SEILY=128, WINDEX=130, WINDEY=132, GELD=134, DINGE=136, DING=138 }
function s.x(n) return p.u16(0x3700 + N[n]) end
function s.warte(n) for _ = 1, n do coroutine.yield() end end
function s.foto(n) p.foto(p.bild() + 1, n); s.warte(1) end
function s.druck(k, n, w) p.taste(p.bild() + 1, p.bild() + (n or 3), k); s.warte((n or 3) + (w or 5)) end
-- Zelle des Kerns im Bild beim Blick v
function s.zelle(x, y, z, v) local X, D = x + 1, 10 - z; for _ = 1, v or s.x("BLICK") do X, D = D, 16 - X end return y << 8 | D << 4 | X end
local BUF = 0x408000
-- Bildorte, an denen das Zielkreuz diese Zelle trifft: Mitte des groessten sichtbaren Rests einer Seite
function s.sicht(x, y, z) local c = s.zelle(x, y, z); local best
  for k = 1, 30 do for e = 3, 51 do local t = emu.read16(BUF + e * 64 + k * 2, MD); if t < 0x6000 and t & 0xfff == c then
    local n = 0; for a = -1, 1 do for b = -1, 1 do local u = emu.read16(BUF + (e + a) * 64 + (k + b) * 2, MD); if u == t then n = n + 1 end end end
    if t < 0x2000 then n = n - 4 end; if not best or n > best[1] then best = { n, k * 8 + 4, e * 4 - 2 } end end end end
  if best then return best[2], best[3] end end
function s.hin(x, y) for _ = 1, 500 do local dx, dy = x - s.x("MX"), y - s.x("MY"); if math.abs(dx) < 2 and math.abs(dy) < 2 then s.warte(3); return true end
  if dx >= 2 then p.taste(p.bild() + 1, p.bild() + 1, "right") elseif dx <= -2 then p.taste(p.bild() + 1, p.bild() + 1, "left") end
  if dy >= 2 then p.taste(p.bild() + 1, p.bild() + 1, "down") elseif dy <= -2 then p.taste(p.bild() + 1, p.bild() + 1, "up") end; s.warte(1) end end
-- Kreuz auf die Zelle; dreht mit L, bis sie zu sehen ist. pruefe: X_ZIELT muss stimmen
function s.auf(x, y, z) for _ = 1, 5 do local a, b = s.sicht(x, y, z)
    if a then s.hin(a, b); for _ = 1, 12 do if s.x("ZIELT") == s.zelle(x, y, z) then return true end s.warte(1) end; p.sag(string.format("  Zelle %d,%d,%d beim Blick %d: Kreuz auf %d,%d trifft %x statt %x", x, y, z, s.x("BLICK"), a, b, s.x("ZIELT"), s.zelle(x, y, z))) end
    for _ = 1, 400 do if s.x("DREHBAR") == 1 then break end s.warte(1) end
    local v = s.x("BLICK"); s.druck("l", 3, 0); s.dreh = (s.dreh or 0) + 1; for _ = 1, 60 do s.warte(1); if s.x("BLICK") ~= v then break end end; s.warte(12) end
  return false end
function s.werkzeug(w) for _ = 1, 5 do if s.x("WERKZEUG") == w then return true end s.druck("y", 3, 5) end return s.x("WERKZEUG") == w end
function s.ruhe(m) local r = 0; for _ = 1, m do s.warte(1); if s.x("RUHT") == 1 then r = r + 1 else r = 0 end if r > 30 then return true end end return false end
function s.bis(f, m) for i = 1, m do if f() then return i end s.warte(1) end end
-- zweites Pad: BL_PADS=2 (pruefen.sh steckt es ein). s.pad2 = true: s.druck und s.hin druecken dort. Mesen: setInput(Tasten, Unteranschluss, Anschluss)
local zwei = {}; local taste1 = p.taste
function p.taste(a, b, k) if s.pad2 then zwei[#zwei + 1] = { a, b, k } else taste1(a, b, k) end end
if os.getenv("BL_PADS") == "2" then emu.addEventCallback(function() local t, n = {}, p.bild() + 1; for i = #zwei, 1, -1 do local e = zwei[i]; if n >= e[1] and n <= e[2] then t[e[3]] = true elseif n > e[2] then table.remove(zwei, i) end end; emu.setInput(t, 0, 1) end, emu.eventType.inputPolled) end
-- vom Einschalten bis zum Spiel: Titel, Menue (0 spielen, 1 frei, 2 zu zweit, 3 Schadensmodus, 4 Optionen), Haus nr
local EINTRAG = { [0] = 0, 3, 1, 2, 4 }
function s.start(menue, nr)
  s.bis(function() return p.u16("fertig") == 4711 end, 600); s.warte(420); s.druck("start", 4); s.warte(240)
  -- BL_OPTIONEN=1: vorher Englisch, Musik aus, Klaenge aus
  if os.getenv("BL_OPTIONEN") then for _ = 1, 4 do s.druck("down", 3, 6) end; s.druck("b", 3, 20); for i = 1, 3 do s.druck("b", 3, 10); if i < 3 then s.druck("down", 3, 10) end end
    s.foto("0_optionen"); p.gleich("Englisch, Musik aus, Klaenge aus", p.u16("sprache") .. p.u16("o_musik") .. p.u16("o_ton"), "100"); s.druck("y", 3, 20); for _ = 1, 4 do s.druck("up", 3, 6) end end
  for _ = 1, EINTRAG[menue] do s.druck("down", 3, 6) end; s.druck("b", 3, 30)
  for _ = 1, nr - 1 do s.druck("right", 3, 60) end end      -- jedes Haus laedt seine Kacheln und blendet auf
function s.los(f) local lauf = coroutine.create(f)
  emu.addEventCallback(function() if coroutine.status(lauf) == "suspended" then local ok, e = coroutine.resume(lauf); if not ok then p.gleich("Plan laeuft durch", tostring(e), ""); p.ende(p.bild() + 1) elseif coroutine.status(lauf) == "dead" then pad_schreiben(); p.ende(p.bild() + 2) end end end, emu.eventType.endFrame) end
-- Fehlersuche: was steht noch im Kern, was im Bildgitter?
function s.lage(t) local K, W, Lo, S = 0, 0, 0, 0
  for y = 0, 7 do for z = 0, 9 do for x = 0, 9 do if h.stoff(x, y, z) > 0 then K = K + 1 end end end end
  for c = 0, 2559 do local w = emu.read(0x402000 + c, MD); if w > 127 and w < 255 then Lo = Lo + 1 elseif w > 0 and w < 255 then local a = w & 31; if a >= 16 and a <= 18 then S = S + 1 elseif not (a >= 19 and a <= 24) then W = W + 1 end end end
  p.sag(string.format("%s: Kern %d Bloecke, Bild %d fest, %d lose, %d Schutt; fl_n %d, k_an %d, k_bau %d, stand %d, ruht %d, still %d, Braende %d", t, K, W, Lo, S, q.v16("fl_n"), q.v16("k_an"), q.v16("k_bau"), emu.read16(0x41ec08, MD), s.x("RUHT"), q.v16("still"), s.x("BRAND_N"))); return Lo end
return s
