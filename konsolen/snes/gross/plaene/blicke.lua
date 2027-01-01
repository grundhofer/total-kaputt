-- Mit BL_DIREKT=1..12: ein Haus ohne Titel, vier Blicke und Lastansicht. BL_KURZ=1: nur das Startbild
local s = dofile(os.getenv("BL_ORDNER") .. "/spieler.lua"); local p = s.p; local n = tonumber(os.getenv("BL_DIREKT"))
s.los(function()
  s.bis(function() return p.u16("fertig") == 4711 end, 600); s.warte(40); s.foto(string.format("h%02d", n)); s.lage("Haus " .. n)
  if not os.getenv("BL_KURZ") then p.taste(p.bild() + 1, p.bild() + 60, "r"); s.warte(40); s.foto(string.format("l%02d", n)); s.warte(50)
    for i = 1, 3 do s.druck("l", 3, 40); s.foto(string.format("b%02d_%d", n, i)) end end
  p.sag(string.format("verpasst %d", p.u16("verpasst")))
end)
