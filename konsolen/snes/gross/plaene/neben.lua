-- Nur Pad, die Raender der neuen Spielarten. BL_TEIL=schaden: abnehmen, falsches Ziel, Pause vor und nach dem Zuenden, zweimal dieselben Ladungen = derselbe Betrag, Rueckweg ins Menue
-- BL_TEIL=zweit: Pause mitten in der Partie, Neustart, zurueck zur Wahl. BL_TEIL=frei: Seil im freien Spiel, zurueck, Stuetze in Level 13 samt Fehlgriff
local s = dofile(os.getenv("BL_ORDNER") .. "/spieler.lua"); local p, h = s.p, s.h; local teil = os.getenv("BL_TEIL") or "schaden"
local function spiel(m) return s.bis(function() return s.x("MODUS") == m and s.x("BEFEHL") == 0 and s.x("RUHT") == 1 and p.u16("steuern") == 1 end, 500) end
local function legen(x, y, z) if s.auf(x, y, z) then s.druck("b", 3, 10) else p.gleich("Ladung zu setzen", 0, 1) end end
local function plaetze() local t = {}; for i = 0, s.x("LAD_N") - 1 do t[#t + 1] = string.format("%03x", s.q.v16("lad_c", i)) end; table.sort(t); return table.concat(t, " ") end
local function zuenden() s.druck("a", 26, 2); s.bis(function() return s.x("ERGEBNIS") ~= 0 end, 4000); local g = s.x("GELD"); s.bis(function() return p.u16("steuern") == 0 end, 900); s.warte(500); return g end
local L = { { 0, 4, 3 }, { 2, 4, 5 }, { 1, 0, 3 } }
s.los(function()
  if teil == "schaden" then
    s.start(3, 1); s.druck("b", 3, 60); spiel(4)
    legen(table.unpack(L[1])); p.gleich("liegt", s.x("LAD_N"), 1); s.druck("b", 3, 10); p.gleich("noch einmal: wieder ab", s.x("LAD_N"), 0); p.gleich("Vorrat zurueck", s.x("LADUNG"), 3)
    if s.auf(6, 2, 6) then s.druck("b", 3, 6); s.foto("1_falsch"); p.gleich("nur am Ziel", s.x("LAD_N"), 0) else p.sag("  Ladendach nicht getroffen") end
    s.druck("start", 4, 30); s.foto("2_pause"); s.druck("b", 3, 40); p.gleich("weiter in der Planung", p.u16("steuern"), 1); s.foto("3_weiter")
    for _, c in ipairs(L) do legen(table.unpack(c)) end; local wo = plaetze(); s.druck("a", 26, 40); s.druck("start", 4, 40); s.foto("4_pause"); local g0 = s.x("GELD"); s.warte(60); p.gleich("Pause haelt das Geld an", s.x("GELD"), g0); s.druck("b", 3, 2)
    s.bis(function() return s.x("ERGEBNIS") ~= 0 end, 4000); local g1 = s.x("GELD"); s.bis(function() return p.u16("steuern") == 0 end, 900); s.warte(500); s.foto("5_rechnung"); s.druck("l", 3, 40); s.foto("6_ansehen"); s.druck("b", 3, 60); p.gleich("Ansehen zu, noch bei der Rechnung", s.x("ERGEBNIS") ~= 0, true); s.foto("6_wieder")
    s.druck("b", 3, 60); spiel(4); p.gleich("neu: kein Geld", s.x("GELD"), 0); for i = #L, 1, -1 do s.warte(37 * i); legen(table.unpack(L[i])) end; p.gleich("dieselben Plaetze", plaetze(), wo); local g2 = zuenden(); p.gleich("andere Reihenfolge, andere Wartezeit, derselbe Betrag", g2, g1); p.zwischen("Betrag", g1, 300, 3000); s.foto("7_rechnung2")
    s.druck("b", 3, 60); spiel(4); s.warte(40); s.druck("a", 26, 60); p.gleich("ohne Ladung wird nicht gezuendet", s.x("ZUENDUNGEN"), 0); s.druck("start", 4, 30); s.druck("up", 3, 6); s.druck("b", 3, 90); p.gleich("zurueck in der Wahl", s.x("MODUS"), 2); s.foto("8_wahl"); s.druck("y", 3, 40); s.foto("9_menue")
  elseif teil == "zweit" then
    s.start(2, 3); s.foto("1_wahl"); s.druck("b", 3, 90); s.druck("b", 3, 30); spiel(3); s.warte(200); s.foto("2_warten"); s.druck("start", 4, 30); s.foto("3_pause"); s.druck("b", 3, 40); p.gleich("weiter", p.u16("steuern"), 1); s.foto("4_weiter")
    s.druck("start", 4, 30); s.druck("down", 3, 6); s.druck("b", 3, 90); s.foto("5_neu"); s.druck("b", 3, 40); spiel(3); s.druck("start", 4, 30); s.druck("up", 3, 6); s.druck("b", 3, 90); p.gleich("zurueck in der Wahl", s.x("MODUS"), 2); s.foto("6_wahl")
  else
    s.start(1, 1); s.druck("b", 3, 60); spiel(1); s.werkzeug(4); s.foto("1_seil"); s.auf(3, 5, 2); s.druck("b", 3, 30); p.gleich("Seil haengt", s.x("SEILX") > 0, true); s.foto("2_haengt"); s.druck("l", 3, 40); s.foto("3_gedreht"); s.druck("select", 3, 30); p.gleich("Zug zurueck: Seil ab", s.x("SEILX"), 0); s.foto("4_ab")
    s.druck("start", 4, 30); s.druck("up", 3, 6); s.druck("b", 3, 90); for _ = 1, 2 do s.druck("left", 3, 60) end; p.sag("Haus " .. s.x("LEVEL")); s.druck("b", 3, 60); spiel(1); s.werkzeug(3); s.foto("5_stuetze"); s.druck("b", 3, 20); s.foto("6_fehlgriff")
  end
end)
