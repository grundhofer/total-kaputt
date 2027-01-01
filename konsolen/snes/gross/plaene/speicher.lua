-- Batteriespeicher. BL_FALL: Stand aus pruefung/speicherstand.py liegt schon da. Geprueft wird, was das Spiel daraus liest, dann aendert das Pad eine Option (speichert) und der neue Platz muss stimmen.
-- BL_FALL=wieder: zweiter Start nach "zwei", die Aenderung muss noch da sein
local s = dofile(os.getenv("BL_ORDNER") .. "/spieler.lua"); local p = s.p; local fall = os.getenv("BL_FALL")
local function wort(i) return emu.read16(0xff00 + 2 * i, emu.memType.snesSaveRam) end      -- den Baustein selbst: ueber Bank $40 kaemen waehrend der Umwandlungs-DMA Kacheln
local SOLL = { zwei = { 2, 14, 0x1d, 1 }, strom = { 1, 14, 0x16, 1 }, umlauf = { 1, 14, 0x16, 1 }, alt12 = { 3, 12, 0x0b, 0 }, alt8 = { 4, 8, 0x0b, 0 }, kaputt = { 0, 0, 0x1e, 0 }, leer = { 0, 0, 0x1e, 0 }, wieder = { 2, 14, 0x1c, 1 } }
local function summe() local t, u = 0, 0; for i = 0, 13 do t = t + p.u16("sterne", i); u = u + p.u16("punkte", i) end return t, u end
local function optionen() return p.u16("sprache") | p.u16("o_musik") << 1 | p.u16("o_ton") << 2 | p.u16("o_blitze") << 3 | p.u16("o_wackeln") << 4 end
local function gut(ab) local x = 0x6b2d; for i = 1, 35 do x = ((x << 1 | x >> 15) & 0xffff) ~ wort(ab + i) end return wort(ab) == x and wort(ab + 1) == 0x4702 end
s.los(function()
  s.bis(function() return p.u16("fertig") == 4711 end, 600); s.warte(420); p.gleich("keine Sprachfrage", p.u16("gefragt"), 0)
  local k, n, o, neu = table.unpack(SOLL[fall]); local t, u = 0, 0; for i = 0, n - 1 do t = t + (i + k) % 8; u = u + 100 * (i + 1) + k end
  local a, b = summe(); p.gleich("Sterne gelesen", a, t); p.gleich("Punkte gelesen", b, u); p.gleich("Optionen gelesen", optionen(), o)
  p.gleich("Bestwerte Schadensmodus", p.u16("schaden_best", 0) .. " " .. p.u16("schaden_best", 1), neu == 1 and (500 + k) .. " " .. (700 + k) or "0 0"); p.gleich("Siege zu zweit", p.u16("siege", 0) .. ":" .. p.u16("siege", 1), neu == 1 and k .. ":" .. k + 1 or "0:0")
  s.druck("start", 4); s.warte(200); s.foto("menue"); if fall == "wieder" then return end
  local alt = wort(0); for _ = 1, 4 do s.druck("down", 3, 6) end; s.druck("b", 3, 20); s.druck("b", 3, 10); s.foto("optionen"); s.druck("y", 3, 40)
  p.gleich("Sprache gewechselt", p.u16("sprache"), 1 - (o & 1)); p.gleich("neuer Stand mit Pruefsumme", (gut(0) or gut(64)) and 1 or 0, 1)
  if fall:sub(1, 3) == "alt" then p.gleich("alter Stand liegt nach dem ersten Speichern noch da", wort(0), alt) end
  local c, d = summe(); p.gleich("Sterne unveraendert", c, t); p.gleich("Punkte unveraendert", d, u)
end)
