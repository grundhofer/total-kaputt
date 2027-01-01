-- Sprachfrage, nur Pad. BL_TEIL=frage: ohne gueltigen Stand, alle vier Richtungen, BL_WAHL (0 Deutsch, 1 Englisch) bestaetigen, Titel in dieser Sprache, Stand sofort geschrieben
-- BL_TEIL=wieder: zweiter Start mit diesem Stand: keine Frage, dieselbe Sprache
local s = dofile(os.getenv("BL_ORDNER") .. "/spieler.lua"); local p = s.p; local teil, wahl = os.getenv("BL_TEIL"), tonumber(os.getenv("BL_WAHL"))
local function wort(i) return emu.read16(0xff00 + 2 * i, emu.memType.snesSaveRam) end
local function gut(ab) local x = 0x6b2d; for i = 1, 35 do x = ((x << 1 | x >> 15) & 0xffff) ~ wort(ab + i) end return wort(ab) == x and wort(ab + 1) == 0x4702 end
local function stand() local ab = gut(0) and 0 or gut(64) and 64; return ab and wort(ab + 3) & 1 or "keiner" end
local function zeichen(z) local n = 0; for i = 0, 31 do if p.u16("text_karte", z * 32 + i) ~= 0 then n = n + 1 end end return n end
local function titel(n) p.gleich("Sprache", p.u16("sprache"), wahl); p.gleich("Titelzeile, Zeichen (ALLE HÄUSER SIND LEER / ALL BUILDINGS ARE EMPTY)", zeichen(24), wahl == 0 and 18 or 20); p.gleich("Startzeile blinkt", s.bis(function() return zeichen(21) > 0 end, 70) ~= nil, true); s.warte(3); s.foto(n) end
s.los(function()
  s.bis(function() return p.u16("fertig") == 4711 end, 600); s.warte(90); p.gleich("gefragt", p.u16("gefragt"), teil == "frage" and 1 or 0)
  if teil == "frage" then
    p.gleich("vorher kein Stand", stand(), "keiner"); p.gleich("DEUTSCH steht da", zeichen(11) >= 7, true); p.gleich("ENGLISH steht da", zeichen(14) >= 7, true); p.gleich("steht auf Deutsch", p.u16("sprache"), 0); s.foto("1_frage_de")
    for i, k in ipairs({ "down", "up", "right", "left" }) do s.druck(k, 3, 8); p.gleich("Taste " .. k, p.u16("sprache"), i & 1); if i == 1 then s.foto("2_frage_en") end end
    s.druck("y", 3, 8); s.druck("select", 3, 8); p.gleich("andere Tasten tun nichts", stand(), "keiner")
    if wahl == 1 then s.druck("down", 3, 8) end; s.druck(wahl == 1 and "b" or "start", 3, 8); p.gleich("sofort gemerkt", stand(), wahl)
  end
  s.warte(360); titel("3_titel_" .. teil); s.druck("start", 4, 240); s.foto("4_menue_" .. teil); p.gleich("Stand unveraendert", stand(), wahl)
end)
