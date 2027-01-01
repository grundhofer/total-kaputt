-- Eine ganze Partie nur mit dem Pad: vom Einschalten durch Titel, Menue und Levelwahl, dann die Loesung Schlag fuer Schlag. BL_LEVEL=1..12 BL_WEG=A
-- Nichts wird in den Speicher geschrieben. BL_SOLL: erwartetes Ergebnis (1 geschafft, 2 steht noch, 3 Nachbar)
local s = dofile(os.getenv("BL_ORDNER") .. "/spieler.lua"); local p, h, q = s.p, s.h, s.q
if os.getenv("BL_MESSEN") then h.messen() end
if os.getenv("BL_GRENZEN") then h.grenzen() end
if os.getenv("BL_RUCKELN") then h.ruckeln() end
local genau; if os.getenv("BL_GENAU") then genau = dofile(os.getenv("BL_GENAU"))(h, p, s) end
if os.getenv("BL_STILLE") then h.stille() end
-- BL_GEFALLEN=1: Die Anzeige "gefallen" darf dem Bild nicht vorauslaufen. Solange das grosse Stueck noch kippt (k_an 1), zaehlt es nicht mit
local gf = {}
if os.getenv("BL_GEFALLEN") then local k = 0x400000 + p.adresse("k_an"); local function g() return emu.readWord(0x3700 + 60, emu.memType.sa1Debug) end
  emu.addMemoryCallback(function(_, w) if w == 1 and not gf.auf then gf.los, gf.bl = g(), p.bild() elseif w == 2 and gf.los and not gf.auf then gf.auf, gf.ba = g(), p.bild() end end, emu.callbackType.write, k, k, emu.cpuType.sa1, emu.memType.sa1Memory) end
if os.getenv("BL_LUECKE") then h.luecke() end      -- BL_LAST=1: dazu nach der letzten Handlung die Lastansicht halten
if os.getenv("BL_NACHBAR") then local k = 0x400000 + p.adresse("k_an"); emu.addMemoryCallback(function(_, w) if w == 2 then local v = q.v16; p.sag(string.format("Aufprall Bild %d: x0 %d d0 %d h0 %d nx %d nd %d nh %d nk %d achse %d rueck %d gerade %d wi %d sinken %d", p.bild(), v("x0"), v("d0"), v("h0"), v("nx"), v("nd"), v("nh"), v("nk"), v("achse"), v("rueck"), v("gerade"), v("wi") // 256, v("sinken") // 256)) end end, emu.callbackType.write, k, k, emu.cpuType.sa1, emu.memType.sa1Memory)
  local a = 0x400000 + p.adresse("nb_weg"); emu.addMemoryCallback(function(_, w) if w > 0 then local v = q.v16; p.sag(string.format("Nachbar %d, Bild %d: k_an %d liegt %d x0 %d d0 %d h0 %d nx %d nd %d nh %d nk %d len %d achse %d rueck %d wi %d sinken %d fl_n %d", w, p.bild(), v("k_an"), v("liegt"), v("x0"), v("d0"), v("h0"), v("nx"), v("nd"), v("nh"), v("nk"), v("len"), v("achse"), v("rueck"), v("wi") // 256, v("sinken") // 256, v("fl_n"))) end end, emu.callbackType.write, a, a, emu.cpuType.sa1, emu.memType.sa1Memory) end      -- wann und wodurch verliert der Nachbar Bloecke?
local L = dofile(os.getenv("BL_LOESUNGEN")); local nr, weg = tonumber(os.getenv("BL_LEVEL") or 1), os.getenv("BL_WEG") or "A"; local f
for _, v in ipairs(L) do if v.level == nr and v.name == weg then f = v end end
s.los(function()
  s.start(0, nr); p.gleich("Levelwahl zeigt Haus", s.x("LEVEL"), nr); s.foto("1_wahl")
  s.warte(tonumber(os.getenv("BL_WARTE") or 0)); s.druck("b", 3, 60); s.druck("b", 3, 40); s.bis(function() return s.x("MODUS") == 0 and s.x("ANSICHT") == 0 and s.x("BEFEHL") == 0 end, 300); s.warte(20); s.foto("2_start"); local v0, f0 = p.u16("verpasst"), p.bild()
  -- BL_VERPASST=1: in welchen Bildern seit Spielbeginn der SA-1 nicht fertig war; D davor = gerade gedreht
  local vl = {}; if os.getenv("BL_VERPASST") then local alt, blick, zuletzt = v0, s.x("BLICK"), 0; emu.addEventCallback(function() local v, b = p.u16("verpasst"), s.x("BLICK"); if b ~= blick then blick = b; zuletzt = p.bild(); vl[#vl + 1] = "D" end; if v ~= alt then alt = v; vl[#vl + 1] = p.bild() - f0 end end, emu.eventType.endFrame) end
  if h.lu then p.zwischen("schwarze Bilder in der Levelwahl, je Haus eines zum Laden der Kacheln", h.lu.schwarz, 0, nr); h.lu.schwarz = 0 end
  local h0, k0, l0 = s.x("HAMMER"), s.x("KANONE"), s.x("LADUNG"); local ok = true; h.stuecke = {}
  for _, t in ipairs(f.schritte) do
    if s.x("ERGEBNIS") ~= 0 then break end
    if t[1] == "H" then s.werkzeug(0); for _ = 1, t[5] do if h.stoff(t[2], t[3], t[4]) == 0 or s.x("STURZ") == 1 then break end
        if not s.auf(t[2], t[3], t[4]) then p.sag(string.format("  Hammer %d,%d,%d nicht zu treffen", t[2], t[3], t[4])); ok = false; break end s.druck("b", 4, 22) end
    elseif t[1] == "K" then s.werkzeug(1); local x, y, z = t[2], t[3], t[4]; local d = ({ [0] = { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } })[t[5]]
      for _ = 1, 8 do if h.stoff(x, y, z) > 0 then break end x = x + d[1]; z = z + d[2] end
      if s.auf(x, y, z) then s.druck("b", 14, 50) else p.sag(string.format("  Kanone %d,%d,%d nicht zu treffen", x, y, z)); ok = false end
    elseif t[1] == "L" then s.werkzeug(2); local n = s.x("LAD_N"); if s.auf(t[2], t[3], t[4]) then for _ = 1, 4 do if s.x("STUFE") == t[5] - 1 then break end s.druck("x", 3, 5) end s.druck("b", 3, 10) end
      if s.x("LAD_N") ~= n + 1 then p.sag(string.format("  Ladung %d,%d,%d nicht gelegt, Kreuz auf %x, gewollt %x, Vorrat %d, vorher %d", t[2], t[3], t[4], s.x("ZIELT"), s.zelle(t[2], t[3], t[4]), s.x("LADUNG"), n)); ok = false end
    elseif t[1] == "P" then s.werkzeug(3); local v = s.x("STUETZE"); if s.auf(t[2], t[3], t[4]) then s.druck("b", 3, 30); s.foto("3_stuetze") end; if s.x("STUETZE") ~= v - 1 then p.sag("  Stuetze nicht gesetzt"); ok = false end
    elseif t[1] == "S" then s.werkzeug(4); if s.auf(t[2], t[3], t[4]) then s.druck("b", 3, 30); s.foto("3_seil") end; if s.x("SEIL") ~= 0 or s.x("SEILX") == 0 then p.sag("  Seil nicht angebunden"); ok = false end
    elseif t[1] == "ZUEND" then s.foto("3_geladen"); s.druck("a", 26, 2); s.warte(30); s.foto("4_knall")
    else s.ruhe(900) end end
local loesung, bleibt = weg:match("[ABC]"), ({ ["2P"] = 1, ["2Q"] = 1, ["5X"] = 1, ["7X"] = 1, ["8V"] = 1 })[nr .. weg]
  if h.st then h.st.an = p.bild(); local n, z = #h.stuecke; for _ = 1, 1800 do if s.x("ZEITLUPE") == 1 and not z then z = p.bild() - h.st.an end; if #h.stuecke > n or s.x("ERGEBNIS") ~= 0 then break end; s.warte(1) end; h.st.aus = p.bild(); h.stille_bericht(); p.sag(string.format("  Zeitlupe ab %s Bilder nach der letzten Handlung", z or "nie")) end
  if os.getenv("BL_LAST") then p.taste(p.bild() + 1, p.bild() + 900, "r") end
  if loesung then p.gleich("alle Schritte ausgefuehrt", ok, true) end; s.foto("5_sturz")
  if os.getenv("BL_FOTOS") then s.bis(function() return s.x("STURZ") == 1 or s.x("ERGEBNIS") ~= 0 end, 2400); for i = 1, 60 do s.warte(tonumber(os.getenv("BL_FOTOS")) - 1); s.foto(string.format("f%03d", i)) end end
  for i = 1, 5 do if s.x("ERGEBNIS") ~= 0 then break end s.warte(45); s.foto("5_sturz" .. i) end
  s.bis(function() return s.x("ERGEBNIS") ~= 0 end, 3600); local v1, f1 = p.u16("verpasst"), p.bild(); if os.getenv("BL_VERPASST") then p.sag("  verpasst in: " .. table.concat(vl, " ")) end
  local e, k, sp, g, nb = s.x("ERGEBNIS"), s.x("KOSTEN"), s.x("SPARSAM"), s.x("GEFALLEN"), s.x("NB_WEG"); s.warte(12); s.foto("6_liegt"); if os.getenv("BL_BAND") then for i = 1, 5 do s.warte(24); s.foto("6_band" .. i) end end; if e == 1 then s.bis(function() return p.u16("sterne", nr - 1) ~= 0 end, 600) end; s.warte(220); s.foto("7_ergebnis")      -- die Wertung kommt erst, wenn der Staub weg ist
  p.gleich("lose Bloecke in der Luft", s.lage("am Ende"), 0); local st = {}; for _, v in ipairs(h.stuecke) do st[#st + 1] = h.richtung(v) .. " " .. v.teile end
  p.sag(string.format("Level %d %s: Ergebnis %d, gefallen %d %% (Ziel %d), Kosten %d (sparsam bis %d), Nachbar %d von %d Bloecken zerstoert, gedreht %d-mal, Stuecke: %s; Bild %d, verpasst %d, davon im Spiel %d in %d Bildern", nr, weg, e, g, s.x("ZIEL"), k, sp, nb, s.x("NB_VOLL"), s.dreh or 0, table.concat(st, ", "), p.bild(), p.u16("verpasst"), v1 - v0, f1 - f0))
  p.sag(string.format("  Schutt %d.%d Bloecke, davon %d %% ausserhalb, Band %s", q.v16("sch_menge") // 10, q.v16("sch_menge") % 10, q.v16("sch_draussen") * 100 // math.max(1, q.v16("sch_menge")), s.x("BAND") == 1 and "gerissen" or "heil"))
  -- A und B muessen drei Sterne geben, C darf teurer sein. Fallen nach kern2/level/wertung.mjs: fuenf muessen stehen bleiben (weg ist nur, was die Ladung selbst zertruemmert), vier den Nachbarn treffen, die uebrigen werden nur berichtet
  if os.getenv("BL_SOLL") then p.gleich("Ergebnis", e, tonumber(os.getenv("BL_SOLL")))
  elseif loesung then p.gleich("Ergebnis", e, 1); local w = (g >= s.x("ZIEL") and 1 or 0) + (k <= sp and 2 or 0) + (nb == 0 and s.x("BAND") == 0 and 4 or 0)
    if weg ~= "C" then p.gleich("alle drei Sterne", w, 7) end; p.gleich("im Speicher der Haupt-CPU steht", p.u16("sterne", nr - 1), w)
  elseif bleibt then p.gleich("Falle: Haus bleibt stehen, grosse Stuecke", #h.stuecke, 0); p.zwischen("nur das Weggesprengte fehlt, gefallen", g, 0, 25); p.gleich("nicht gewonnen", e == 1, false)
  elseif ({ ["1X"] = 1, ["3X"] = 1, ["4X"] = 1, ["6X"] = 1 })[nr .. weg] then p.zwischen("Falle: Haus faellt auf den Nachbarn, zerstoerte Bloecke", nb, 1, 999); p.gleich("Band gerissen, dritter Stern weg", s.x("BAND"), 1) end
  if gf.los then p.sag(string.format("Gefallen: %d %% beim Losbrechen (Bild %d), %d %% beim Aufprall (Bild %d), %d %% am Ende", gf.los, gf.bl, gf.auf or -1, gf.ba or 0, g)) end
  if os.getenv("BL_LUECKE") then p.gleich("schwarze Bilder", h.luecke_bericht().schwarz, 0) end
  if h.ru then h.ruckeln_bericht() end; if genau then genau(h.ru.auf - 4, h.ru.auf + 50, h.ru.auf) end
  if os.getenv("BL_GRENZEN") then h.grenzen_bericht() end
  if os.getenv("BL_MESSEN") then q.bericht() end
end)
