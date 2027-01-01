-- Stockt es im Menue? Zaehlt je Schritt die verpassten Bilder (altes Bild blieb stehen) und wie lange nichts zu steuern war
local s, r, p = ...; local v0, b0, h0 = p.u16("verpasst"), p.bild(), 0
local function schritt(was) local v, b, h = p.u16("verpasst"), p.bild(), p.u16("haupt_fehlt"); p.sag(string.format("SCHRITT %-26s %4d Bilder, Statik %3d verpasst, Haupt-CPU %3d", was, b - b0, v - v0, h - h0)); v0, b0, h0 = v, b, h end
-- WO=1: jedes verpasste Bild einzeln
if os.getenv("WO") then local a = 0; emu.addEventCallback(function() local v = p.u16("verpasst"); if v ~= a and v < 60000 then p.sag(string.format("  Bild %d: +%d, ANSICHT %d STURZ %d STEHT %d RUHT %d", p.bild(), v - a, s.x("ANSICHT"), s.x("STURZ"), s.x("STEHT"), s.x("RUHT"))) end a = v end, emu.eventType.endFrame) end
s.bis(function() return p.u16("fertig") == 4711 end, 600); schritt("Einschalten bis Titel"); s.warte(420); schritt("Titel, 7 s"); s.druck("start", 4, 240); schritt("Start, Knall, Menue auf"); s.foto("menue")
for i = 1, 5 do s.druck("down", 4, 20); schritt("Menue runter " .. i) end for i = 1, 5 do s.druck("up", 4, 20) end schritt("Menue 5 hoch")
s.druck("b", 4, 90); schritt("Auswahl auf"); s.foto("wahl"); for i = 1, 8 do s.druck("right", 4, 70); schritt("Haus blaettern " .. i) end s.foto("wahl8")
for i = 1, 8 do s.druck("left", 3, 7) end schritt("8 Haeuser schnell"); s.foto("schnell"); s.warte(70); schritt("danach laden"); s.foto("geladen")
s.druck("b", 4, 200); schritt("Haus laden"); s.foto("haus"); for i = 1, 4 do s.druck("l", 3, 40); schritt("Drehen " .. i) end
