-- Nur Pad: Ladung wieder abnehmen (Level 6), Zug zurueck kommt zu spaet (freies Spiel, nachdem etwas gefallen ist)
local s = dofile(os.getenv("BL_ORDNER") .. "/spieler.lua"); local p, h = s.p, s.h
s.los(function()
  s.start(0, 6); s.druck("b", 3, 60); s.druck("b", 3, 60); s.werkzeug(2); s.auf(4, 4, 2)
  local v = s.x("LADUNG"); s.druck("b", 3, 10); p.gleich("Ladung liegt", s.x("LAD_N"), 1); p.gleich("eine weniger im Vorrat", s.x("LADUNG"), v - 1); s.foto("e1_liegt")
  s.druck("b", 3, 10); p.gleich("noch einmal B: wieder ab", s.x("LAD_N"), 0); p.gleich("Vorrat wie vorher", s.x("LADUNG"), v); p.gleich("kostet nichts", s.x("KOSTEN"), 0); s.foto("e2_ab")
  -- Pause, Hauswahl, zurueck ins Menue, freies Spiel
  s.druck("start", 4, 20); s.druck("up", 3, 6); s.druck("b", 3, 60); s.druck("y", 3, 60); for _ = 1, 3 do s.druck("down", 3, 6) end; s.druck("b", 3, 60); s.foto("e3_wahl"); s.druck("b", 3, 60); p.gleich("freies Spiel", s.x("MODUS"), 1)
  local b = s.x("LEVEL"); p.sag("Haus " .. b); s.werkzeug(2)
  for _, c in ipairs{ {4,1,2}, {4,1,5}, {7,1,2}, {7,1,5}, {4,4,2}, {4,4,5} } do if h.stoff(c[1], c[2], c[3]) > 0 and s.auf(c[1], c[2], c[3]) then s.druck("b", 3, 8) end end
  s.druck("a", 26, 60); s.ruhe(900); s.bis(function() return s.x("STURZ") ~= 1 end, 600); s.warte(20); p.zwischen("gefallen", s.x("GEFALLEN"), 20, 100); local st, g = s.x("STEHT"), s.x("KOSTEN")
  s.druck("select", 3, 12); p.gleich("Meldung: zu spaet", p.u16("a_meld"), 4); p.gleich("nichts kommt zurueck", s.x("STEHT"), st); p.gleich("Kosten bleiben", s.x("KOSTEN"), g); s.foto("e4_zu_spaet")
end)
