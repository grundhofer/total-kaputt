local p = dofile(os.getenv("BL_PRUEFSTAND"))
local namen = {"Haupt-CPU: last_c", "Haupt-CPU: last_asm2", "SA-1: last_c, Haupt-CPU wartet im ROM",
  "SA-1: last_c, Haupt-CPU wartet im WRAM", "SA-1: last_asm2, Haupt-CPU wartet im ROM", "SA-1: last_asm2, Haupt-CPU wartet im WRAM"}
local function warten()
  if p.u16("fertig") ~= 4711 then p.bei(p.bild() + 1, warten); return end
  local d = p.stoppuhr
  for i = 1, #namen do
    p.sag(string.format("%-42s %7d Takte (%5.1f %% Bild)", namen[i], d(i) - d(0), 100 * (d(i) - d(0)) / p.TAKTE_JE_BILD))
    p.gleich("  Ergebnis", p.u16("summen", i - 1), 15846)
  end
  p.ende(p.bild() + 1)
end
p.bei(10, warten)
