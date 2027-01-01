-- Liest die Selbstmessung des ROMs aus und vergleicht sie mit den Sollwerten.
-- Sollwerte: 6 Takte je CPU-Zyklus aus FastROM und intern, 8 aus WRAM und
-- SlowROM; DMA 8 je Byte, 8 je Kanal, 8 je Start
-- (dazu 264 Takte fuer die Befehle, die sie einrichten); Speicherauffrischung 40 Takte je Zeile.
local p = dofile(os.getenv("BL_PRUEFSTAND"))
local namen = {"leer", "1024 NOP FastROM", "1024 NOP SlowROM", "128 LDA abs WRAM", "DMA 2048 Byte", "last_c", "last_asm", "last_asm2", "last_c2"}
local soll = {[1] = 1024 * 12, [2] = 1024 * 14, [3] = 128 * 34, [4] = 2048 * 8 + 16 + 264}

local function warten()
  if p.u16("fertig") ~= 4711 then p.bei(p.bild() + 1, warten); return end
  local dauer = p.stoppuhr
  local leer = dauer(0)
  for i = 1, #namen - 1 do
    local d = dauer(i)
    local z = math.floor(d / 1364)
    local t = string.format("%-18s %7d Takte, %5.1f Zeilen (%5.1f %% Bild)", namen[i + 1], d - leer, (d - leer) / 1364, 100 * (d - leer) / p.TAKTE_JE_BILD)
    if soll[i] then
      local rest = d - leer - soll[i]
      t = t .. string.format("   Soll %d, Rest %d = Auffrischung %d Zeilen x 40", soll[i], rest, z)
      p.sag(t)
      p.zwischen("  Rest abzueglich Auffrischung", rest - 40 * z, -48, 48)
    else p.sag(t) end
  end
  p.gleich("C und Assembler rechnen gleich", p.u16("summen", 0), p.u16("summen", 1))
  p.gleich("... auch mit Wortfeld", p.u16("summen", 0), p.u16("summen", 2))
  p.gleich("... auch C mit Wortfeld", p.u16("summen", 0), p.u16("summen", 3))
  p.foto(p.bild() + 2, "fertig")
  p.ende(p.bild() + 3)
end
p.bei(3, warten)
