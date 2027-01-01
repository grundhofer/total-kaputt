-- Nur Pad: freies Spiel. Haus 3, Zug zurueck, dann Ladungen ohne Ende, Feuer in Haus 7, anderes Haus
local s = dofile(os.getenv("BL_ORDNER") .. "/spieler.lua"); local p, h = s.p, s.h
s.los(function()
  s.start(1, 1); s.foto("r0_wahl"); s.druck("b", 3, 60); p.gleich("freies Spiel", s.x("MODUS"), 1); s.foto("r1")
  local a = h.stoff(2, 1, 2); s.auf(2, 1, 2); s.druck("b", 18, 20); p.gleich("starker Schlag bricht den Ziegel", h.stoff(2, 1, 2), 0); p.gleich("Zug zurueck moeglich", s.x("ZURUECK"), 1); s.foto("r2")
  s.druck("select", 3, 20); p.gleich("Zug zurueck: Block steht wieder", h.stoff(2, 1, 2), a); p.gleich("Bild ebenso", emu.read(0x402000 + s.zelle(2, 1, 2), emu.memType.snesDebug) & 31 > 0, true); p.gleich("Kosten zurueck", s.x("KOSTEN"), 0); s.foto("r3")
  s.auf(2, 1, 2); s.druck("b", 4, 25); s.druck("l", 3, 30); s.druck("select", 3, 30); p.gleich("auch nach dem Drehen", h.stoff(2, 1, 2), a); p.gleich("Blick bleibt gedreht", s.x("BLICK"), 1); s.lage("nach Zug zurueck"); s.ruhe(400); p.gleich("Haus haelt danach", s.x("GEFALLEN"), 0); s.foto("r4")
  s.werkzeug(2); local n = 0
  for _, c in ipairs{ {2,1,2}, {7,1,2}, {2,1,6}, {7,1,6}, {3,4,2}, {6,4,2}, {4,4,2} } do if h.stoff(c[1], c[2], c[3]) > 0 and s.auf(c[1], c[2], c[3]) then s.druck("b", 3, 8); n = n + 1 end end
  p.gleich("Ladungen gelegt, ohne Grenze", s.x("LAD_N"), n); p.zwischen("mehr als ein Level gibt", n, 5, 8); s.druck("a", 26, 60); s.foto("r5"); s.ruhe(900); s.lage("nach der Sprengung"); p.zwischen("gefallen", s.x("GEFALLEN"), 70, 100); p.gleich("keine Wertung", s.x("ERGEBNIS"), 0); s.foto("r6")
  s.druck("start", 4, 20); s.foto("r7_pause"); s.druck("down", 3, 6); s.druck("b", 3, 60); p.gleich("neu aufgebaut", s.x("STEHT"), s.x("VOLL")); p.gleich("noch im freien Spiel", s.x("MODUS"), 1)
  s.druck("start", 4, 20); s.druck("up", 3, 6); s.druck("b", 3, 60); p.gleich("anderes Haus: wieder in der Wahl", s.x("MODUS"), 2)
  for _ = 1, 8 do s.druck("left", 3, 60) end; p.gleich("rueckwaerts geblaettert bis Haus 7", s.x("LEVEL"), 7); s.druck("b", 3, 60)
  s.werkzeug(2); s.auf(7, 1, 2); s.druck("b", 3, 8); s.druck("a", 26, 100); s.foto("r8_feuer"); p.zwischen("Holz brennt", s.x("BRAND_N"), 1, 8)
end)
