-- Nur Pad: scheitern, nochmal, Tipp nach zwei Fehlversuchen, Neustart mit Start halten, danach doch gewinnen. Level 6: nur eine Zuendung
local s = dofile(os.getenv("BL_ORDNER") .. "/spieler.lua"); local p, h = s.p, s.h
local function legen(x, y, z, st) s.werkzeug(2); if not s.auf(x, y, z) then p.gleich("Ladung zu setzen", false, true) end; for _ = 1, 4 do if s.x("STUFE") == st - 1 then break end s.druck("x", 3, 5) end s.druck("b", 3, 10) end
local function zuenden() s.druck("a", 26, 4) end
local function fehlversuch(n)
  legen(4, 4, 2, 1); zuenden(); s.warte(200); s.druck("a", 26, 10)
  p.gleich("Versuch " .. n .. ": zweite Zuendung abgelehnt", s.x("ZUENDUNGEN"), 1); s.foto("f" .. n .. "a")
  s.bis(function() return s.x("ERGEBNIS") ~= 0 end, 1500); p.gleich("Versuch " .. n .. ": steht noch", s.x("ERGEBNIS"), 2); s.warte(120); s.foto("f" .. n .. "b") end
-- Bilder vom Tastendruck bis das Haus wieder ganz ist und das Pad wirkt
local function neustart(k, n) p.taste(p.bild() + 1, p.bild() + n, k); local d = s.bis(function() return s.x("EINGRIFFE") == 0 and s.x("STEHT") == s.x("VOLL") and p.u16("steuern") == 1 end, 200); s.warte(40); return d end
s.los(function()
  s.start(0, 6); s.druck("b", 3, 60); s.druck("b", 3, 60)
  fehlversuch(1); local d = neustart("b", 3); p.zwischen("nochmal, Bilder bis zum Spiel", d, 1, 59); p.gleich("Haus steht wieder", s.x("STEHT"), s.x("VOLL")); p.gleich("Vorrat wieder voll", s.x("LADUNG"), 4); s.foto("f1c")
  s.druck("start", 4, 20); s.foto("p1"); p.gleich("Pause haelt an", p.u16("halt"), 1); local g = s.x("GO"); s.warte(60); p.gleich("kein Takt in der Pause", s.x("GO"), g); s.druck("b", 3, 20); p.gleich("weiter", p.u16("halt"), 0)
  fehlversuch(2); neustart("b", 3)
  s.druck("start", 4, 20); s.druck("down", 3, 6); s.druck("down", 3, 6); s.druck("b", 3, 10); s.foto("p2_tipp"); s.druck("y", 3, 20); p.gleich("Y schliesst die Pause", p.u16("halt"), 0)
  legen(4, 4, 2, 1); p.gleich("Ladung liegt", s.x("LAD_N"), 1); p.taste(p.bild() + 1, p.bild() + 31, "start"); d = s.bis(function() return s.x("LAD_N") == 0 and s.x("STEHT") == s.x("VOLL") and p.u16("steuern") == 1 end, 200); s.warte(40); p.zwischen("Start halten, Bilder bis zum Spiel (30 davon halten)", d, 31, 89); p.gleich("Ladung weg", s.x("LAD_N"), 0)
  legen(4, 4, 2, 1); legen(4, 4, 5, 1); legen(7, 1, 2, 3); legen(7, 1, 5, 3); zuenden(); s.bis(function() return s.x("ERGEBNIS") ~= 0 end, 1500); p.gleich("danach gewonnen", s.x("ERGEBNIS"), 1); s.warte(260); s.foto("g1")
  s.druck("l", 3, 30); s.foto("g2_ansehen"); local v = s.x("BLICK"); s.druck("l", 3, 40); p.gleich("ansehen: L dreht", s.x("BLICK"), v + 1 & 3); s.foto("g3"); s.druck("b", 3, 20); s.foto("g4")
  s.druck("a", 3, 60); p.gleich("A geht zum naechsten Haus", s.x("LEVEL"), 7)
end)
