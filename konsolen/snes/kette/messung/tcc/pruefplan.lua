local p = dofile(os.getenv("BL_PRUEFSTAND"))
p.miss("last_c"); p.miss("last_c2")
local function warten()
  if p.u16("fertig") ~= 4711 then p.bei(p.bild() + 1, warten); return end
  p.gleich("Ergebnis wie Calypsi", p.u16("summe1"), 15846)
  p.gleich("Ergebnis wie Calypsi (last_c2)", p.u16("summe2"), 15846)
  p.ende(p.bild() + 1)
end
p.bei(3, warten)
