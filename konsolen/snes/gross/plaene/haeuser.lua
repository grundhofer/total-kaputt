-- Alle Haeuser aus der Levelwahl: je Haus Start, Lastansicht und vier Blicke. BL_VON=1 BL_BIS=12 BL_KURZ=1 (nur Start)
local s = dofile(os.getenv("BL_ORDNER") .. "/spieler.lua"); local p = s.p
local von, bis, kurz = tonumber(os.getenv("BL_VON") or 1), tonumber(os.getenv("BL_BIS") or 12), os.getenv("BL_KURZ")
s.los(function()
  s.start(1, von)
  for nr = von, bis do
    p.gleich("Levelwahl zeigt Haus", s.x("LEVEL"), nr); s.foto(string.format("w%02d", nr)); s.druck("b", 3, 90)
    s.foto(string.format("h%02d", nr)); s.lage("Haus " .. nr)
    if not kurz then p.taste(p.bild() + 1, p.bild() + 60, "r"); s.warte(40); s.foto(string.format("l%02d", nr)); s.warte(50)
      for i = 1, 4 do s.druck("l", 3, 40); s.foto(string.format("b%02d_%d", nr, s.x("BLICK"))) end end
    s.druck("start", 4, 20); s.druck("up", 3, 8); s.druck("b", 3, 80); if nr < bis then s.druck("right", 3, 80) end
  end
end)
