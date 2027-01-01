-- Bilder, die sonst kein Plan zeigt: Lastansicht heil und beschaedigt, Kanone mit Flugbahn, vier Ansichten, Ladungen mit Stufen
local s = dofile(os.getenv("BL_ORDNER") .. "/spieler.lua"); local p, h = s.p, s.h
s.los(function()
  s.start(1, 1); s.druck("b", 3, 60); local v = s.x("BLICK"); for i = 1, 4 do s.druck("l", 3, 40); p.gleich("L dreht", s.x("BLICK"), v + i & 3) end; for i = 1, 4 do p.taste(p.bild() + 1, p.bild() + 6, "left"); s.warte(1); s.druck("l", 3, 40); p.gleich("links und L dreht zurueck", s.x("BLICK"), v - i & 3) end; p.gleich("nach vier Drehungen steht alles", s.x("STEHT"), s.x("VOLL")); s.lage("nach vier Drehungen")
  p.taste(p.bild() + 1, p.bild() + 40, "r"); s.warte(30); s.foto("a1_last"); s.warte(30)
  for _, z in ipairs{ {2,1,2}, {3,1,2}, {2,1,3}, {3,1,3} } do while h.stoff(z[1], z[2], z[3]) > 0 do if not s.auf(z[1], z[2], z[3]) then break end s.druck("b", 26, 14) end end
  s.ruhe(300); p.taste(p.bild() + 1, p.bild() + 40, "r"); s.warte(30); s.foto("a2_last_drei_beine"); s.warte(30)
  s.werkzeug(1); s.auf(7, 1, 2); p.taste(p.bild() + 1, p.bild() + 40, "b"); s.warte(30); s.foto("a3_kanone"); s.warte(14); s.foto("a4_schuss"); s.warte(60)
  s.werkzeug(2); s.auf(7, 1, 7); s.druck("b", 3, 8); s.druck("x", 3, 6); s.auf(7, 3, 4); s.druck("b", 3, 8); s.foto("a5_ladungen")
  for i = 1, 4 do s.druck("l", 3, 40); s.foto("a6_blick" .. i) end
end)
