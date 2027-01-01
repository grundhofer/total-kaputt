-- Schadensmodus nur mit dem Pad: Karte BL_KARTE (1, 2), Ladungen BL_LADUNGEN "x,y,z,stufe;...", BL_SOLL erwarteter Betrag in 100 Euro (aus dem Nachbau). BL_BILDER = Abstand der Bilder nach dem Zuenden
local s = dofile(os.getenv("BL_ORDNER") .. "/spieler.lua"); local p, h, q = s.p, s.h, s.q
if os.getenv("BL_LUECKE") then h.luecke() end
s.los(function()
  local karte = tonumber(os.getenv("BL_KARTE") or 1); s.start(3, karte); s.warte(40); s.foto("1_wahl"); s.warte(tonumber(os.getenv("BL_WARTE") or 0)); s.druck("b", 3, 60)
  s.bis(function() return s.x("MODUS") == 4 and s.x("BEFEHL") == 0 end, 300); s.warte(60); s.foto("2_planung"); p.gleich("Schadensmodus", s.x("MODUS"), 4)
  if h.lu then h.lu.schwarz = 0 end
  local n = 0; for x, y, z, st in (os.getenv("BL_LADUNGEN") or "2,1,4,1;0,1,3,2;1,1,3,1"):gmatch("(%d+),(%d+),(%d+),(%d+)") do x, y, z, st = tonumber(x), tonumber(y), tonumber(z), tonumber(st)
    if s.auf(x, y, z) then for _ = 1, 4 do if s.x("STUFE") == st - 1 then break end s.druck("x", 3, 5) end; s.druck("b", 3, 10); n = n + 1; p.gleich("Ladung liegt", s.x("LAD_N"), n) else p.gleich("Ladung zu setzen", 0, 1) end end
  s.foto("3_geladen"); s.druck("a", 26, 2); local los = p.bild(); s.foto("4_los")
  local ab = tonumber(os.getenv("BL_BILDER") or 60); local i = 0
  while s.x("ERGEBNIS") == 0 and p.bild() - los < 4000 do s.warte(1); if (p.bild() - los) % ab == 0 and i < 40 then i = i + 1; s.foto(string.format("5_%02d", i)) end end
  local g = s.x("GELD"); p.sag(string.format("Betrag %d00 Euro nach %d Bildern, verpasst %d", g, p.bild() - los, p.u16("verpasst")))
  for k = 0, s.x("DINGE") - 1 do local a = 0x407c80 + k * 16; p.sag(string.format("  Ding %d: %d von %d", k + 1, emu.read16(a + 4, emu.memType.snesDebug), emu.read16(a + 6, emu.memType.snesDebug))) end
  if os.getenv("BL_SOLL") then p.gleich("Betrag wie im Nachbau", g, tonumber(os.getenv("BL_SOLL"))) end
  s.warte(500); s.foto("6_rechnung"); p.gleich("Bestwert gemerkt", p.u16("schaden_best", karte - 1), g)
  if os.getenv("BL_LUECKE") then p.gleich("schwarze Bilder", h.luecke_bericht().schwarz, 0) end
end)
