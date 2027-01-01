-- Hilfen fuer Pruefplaene des Spiels. local h = dofile(os.getenv("BL_ORDNER") .. "/hilfe.lua")
local p = dofile(os.getenv("BL_PRUEFSTAND")); local q = dofile(os.getenv("BL_ORDNER") .. "/sa1.lua")(p)
local MD = emu.memType.snesDebug
local h = { p = p, q = q }
-- Kernzelle x,y,z -> Bildgitter
function h.c(x, y, z) return y << 8 | (10 - z) << 4 | (x + 1) end
-- Schlag ueber den Prueffuss, trifft auch verdeckte Zellen. art 1 Hammer 60, 2 Kanone, 3 Ladung; r wie im Kern (0 x-, 1 x+, 2 z-, 3 z+, 4 unten)
function h.schlag(b, art, x, y, z, r) p.bei(b, function() p.schreib16(0x372a, r or 3); p.schreib16(0x3728, 0x8000 | art << 12 | h.c(x, y, z)) end) end
-- Zielmarke auf die Mitte einer Zelle, dann Taste
function h.ziel(b, x, y, z) p.bei(b, function() local X, D = x + 1, 10 - z; p.schreib16(0x370a, 128 + (X - D) * 8); p.schreib16(0x370c, 72 + (X + D) * 4 - y * 8) end) end
function h.last(x, y, z) return emu.read(0x410000 + 0x2000 + 3 * 0x1400 + (y + 1) * 512 + (z + 1) * 32 + (x + 1) * 2, MD) end
function h.stoff(x, y, z) return emu.read(0x410000 + 0x2000 + (y + 1) * 512 + (z + 1) * 32 + (x + 1) * 2, MD) & 7 end
function h.steht() return p.u16(0x3718) end
function h.stand(b, was) p.bei(b, function() p.sag(string.format("Bild %4d  %-12s steht %3d von %3d, Bodenlast %5d, ruht %d, Zeitlupe %d, Stueck %d, verpasst %d", b, was or "", h.steht(), p.u16(0x371a), p.u16(0x372c), p.u16(0x372e), p.u16(0x3716), q.v16("k_an"), p.u16("verpasst"))) end) end
-- groesste Last je Lage und Zahl der Zellen je Farbe
function h.lasten() local g, ge, r, mx = 0, 0, 0, 0
  for y = 0, 7 do for z = 0, 9 do for x = 0, 9 do if h.stoff(x, y, z) > 0 then local l = h.last(x, y, z); if l > mx then mx = l end if l < 77 then g = g + 1 elseif l < 115 then ge = ge + 1 else r = r + 1 end end end end end
  return g, ge, r, mx end
-- Wohin kippte das grosse Stueck? Merkt Achse und Richtung beim Start jedes Stuecks
h.stuecke = {}
emu.addMemoryCallback(function(a, w) if w == 1 then h.stuecke[#h.stuecke + 1] = { bild = p.bild(), achse = q.v16("achse"), rueck = q.v16("rueck"), gerade = q.v16("gerade"), teile = q.v16("teile") } end end, emu.callbackType.write, 0x400000 + p.adresse("k_an"), 0x400000 + p.adresse("k_an"), emu.cpuType.sa1, emu.memType.sa1Memory)
function h.richtung(s) if s.gerade ~= 0 then return "gerade" end return ({ "rechts", "vorn", "links", "hinten" })[1 + s.achse + 2 * (s.rueck ~= 0 and 1 or 0)] end
function h.stueckliste() for i, s in ipairs(h.stuecke) do p.sag(string.format("Stueck %d ab Bild %d: kippt nach %s, %d Bloecke im Bildkasten", i, s.bild, h.richtung(s), s.teile)) end if #h.stuecke == 0 then p.sag("kein grosses Stueck") end end
function h.messen() for _, n in ipairs{ "k_takt", "b_takt", "st_tick", "kern_lesen", "bedienen", "merken", "k_sichern", "hammer", "sprengen", "feuer_takt", "blick_setzen", "drehen", "regeln_takt", "laden", "stueck_schritt", "stueck_bau", "stempeln", "loeschen", "fallen", "landungen", "stoesse_abgeben", "ereignisse", "nachschlagen", "k_lastbild" } do if pcall(p.adresse, n) then q.miss(n) end end
  for _, n in ipairs{ "ring", "druckwelle", "quellen", "werkzeuge", "anzeigen", "dauerklang", "staub", "ton_takt" } do if pcall(p.adresse, n) then p.miss(n) end end
  p.miss("splitter"); p.miss("staub_a"); p.miss("staub_b"); p.strecke("IRQ gesamt", "irq_wram", "irq_ende"); p.strecke("Bild A DMA", "uebergabe_a", "ende_warten"); p.strecke("Bild B DMA", "uebergabe_b", "ende_warten") end
-- Sprites und 8-Pixel-Streifen je Bildzeile, aus dem OAM nachgezaehlt (Grenzen der Konsole: 32 und 34)
-- Ruckeln: ausgelassene Takte und zu lange Bilder der Haupt-CPU, je Abschnitt ab dem ersten grossen Stueck. Aufprall = k_an wird 2
function h.ruckeln() local r = { v = {}, f = {} }; h.ru = r; local a, b
  emu.addMemoryCallback(function(_, w) if w == 2 and not r.auf then r.auf = p.bild() end end, emu.callbackType.write, 0x400000 + p.adresse("k_an"), 0x400000 + p.adresse("k_an"), emu.cpuType.sa1, emu.memType.sa1Memory)
  emu.addEventCallback(function() local v, w = p.u16("verpasst"), p.u16("haupt_fehlt"); if a and v ~= a then r.v[#r.v + 1] = p.bild() end; if b and w ~= b then r.f[#r.f + 1] = p.bild() end; a, b = v, w end, emu.eventType.endFrame) end
function h.ruckeln_bericht() local r = h.ru; local s = h.stuecke[1]; if not s or not r.auf then p.sag("Ruckeln: kein grosses Stueck"); return end
  local function z(l, a, e) local n, t = 0, ""; for _, b in ipairs(l) do if b >= a and b < e then n = n + 1; t = t .. " " .. b - r.auf end end return n, t end
  local a, at = z(r.v, s.bild - 10, r.auf - 6); local b, bt = z(r.v, r.auf - 6, r.auf + 90); p.sag(string.format("Ruckeln, Takte: im Fall %d von %d (%s ), Aufprall bis 1,5 s danach %d (%s )", a, (r.auf - s.bild) // 2, at, b, bt))
  local c, ct = z(r.f, s.bild - 10, r.auf + 90); p.sag(string.format("  Haupt-CPU zu spaet: %d Bilder (%s )", c, ct)) end
-- Stille: was hoert und sieht man zwischen der letzten Handlung und dem Sturz? Liest den Ereignisring mit. h.stille_an() nach der letzten Handlung, h.stille_aus() beim Sturz
function h.stille() local s = { ton = {}, bild = {} }; h.st = s; local l
  emu.addEventCallback(function() local w = p.u16(0x3714); if not l then l = w end
    while l ~= w do local a = 0x407a00 + (l & 63) * 8; local art, x = emu.read16(a, MD), emu.read16(a + 2, MD); l = (l + 1) & 0xffff
      if s.an and not s.aus then local z = art == 13 and s.ton or (art < 13 and art ~= 9) and s.bild; if z then z[#z + 1] = { p.bild(), x & 255 } end end end end, emu.eventType.endFrame) end
function h.stille_bericht() local s = h.st; if not s.an then return end; local e = s.aus or p.bild(); local function luecke(l) local g, wo, v = 0, s.an, s.an; for _, b in ipairs(l) do if b[1] - v > g then g, wo = b[1] - v, v end v = b[1] end if e - v > g then g, wo = e - v, v end return g, wo end
  local a, b = luecke(s.ton); local c, d = luecke(s.bild); p.sag(string.format("  Wartezeit %.1f s, %d Klaenge, laengste Stille %.1f s ab Bild %d, %d kleine Bewegungen, laengste Pause %.1f s ab Bild %d", (e - s.an) / 60, #s.ton, a / 60, b, #s.bild, c / 60, d)) end
-- Bildluecke: wie viele Zeilen nach dem Beginn des IRQ (Zeile 204) ist das Bild wieder frei? Hinter Zeile 261 bleibt das ganze naechste Bild schwarz: ende_warten findet die Luecke dann erst in Zeile 225 des naechsten Bilds
function h.luecke() local g = { spaet = 0, schwarz = 0, n = 0, wo = {} }; h.lu = g; local t0
  local v0; emu.addMemoryCallback(function() t0 = emu.getMasterClock(); v0 = emu.getState()["ppu.scanline"] end, emu.callbackType.exec, p.adresse("irq_wram"))
  emu.addMemoryCallback(function(_, w) if w & 0x80 ~= 0 or not t0 then return end; local z = v0 + (emu.getMasterClock() - t0) // p.TAKTE_JE_ZEILE; t0 = nil; g.n = g.n + 1
    if z > 261 then g.schwarz = g.schwarz + 1; if #g.wo < 8 then g.wo[#g.wo + 1] = p.bild() end elseif z > g.spaet then g.spaet = z; g.bild = p.bild() end; g.viel = g.viel or {}; g.viel[z] = (g.viel[z] or 0) + 1 end, emu.callbackType.write, 0x802100, 0x802100, emu.cpuType.snes, emu.memType.snesMemory) end
function h.luecke_bericht() local g = h.lu; p.sag(string.format("Bildluecke: frei spaetestens in Zeile %d von 261 (Bild %d), schwarze Bilder %d von %d %s", g.spaet, g.bild or 0, g.schwarz, g.n, table.concat(g.wo, " "))); local s = ""; for z = 248, 261 do if g.viel[z] then s = s .. string.format(" %d:%d", z, g.viel[z]) end end; p.sag("  Bilder je Zeile, ab 248:" .. s); return g end
function h.grenzen()
  local M = emu.memType.snesSpriteRam; local g = { n = 0, us = 0, ut = 0, ms = 0, mt = 0, wo = 0, wer = "" }
  emu.addEventCallback(function()
    if p.bild() < 80 then return end      -- davor ist das Bild noch schwarz und das OAM ungeordnet
    local sp, st, wer = {}, {}, {}
    for i = 0, 127 do
      local x, y, b = emu.read(i * 4, M), emu.read(i * 4 + 1, M), emu.read(512 + (i >> 2), M) >> ((i & 3) * 2) & 3
      if b & 1 == 1 then x = x - 256 end
      local s = b & 2 == 2 and 32 or 16
      if x > -s and x < 256 then local k = 0; for t = 0, s - 8, 8 do if x + t > -8 and x + t < 256 then k = k + 1 end end
        for z = y, y + s - 1 do local w = z & 255; if w < 208 then sp[w] = (sp[w] or 0) + 1; st[w] = (st[w] or 0) + k; wer[w] = (wer[w] or "") .. " " .. i end end end
    end
    g.n = g.n + 1; local a, b = false, false
    for w = 0, 207 do local s, t = sp[w] or 0, st[w] or 0; if s > g.ms then g.ms = s end if t > g.mt then g.mt, g.wo, g.wer = t, p.bild(), "Zeile " .. w .. ":" .. wer[w] end if s > 32 then a = true end if t > 34 then b = true end end
    if a then g.us = g.us + 1 end if b then g.ut = g.ut + 1 end
  end, emu.eventType.endFrame)
  h.g = g
end
function h.grenzen_bericht() local g = h.g; p.sag(string.format("Sprites je Zeile max %d (ueber 32 in %d von %d Bildern), Streifen max %d (ueber 34 in %d Bildern), Bild %d %s", g.ms, g.us, g.n, g.mt, g.ut, g.wo, g.wer)) end
return h
