-- Umschalten: R kurz getippt laesst Lastansicht und Durchblick an, der naechste Druck schaltet beides aus, lange gehalten gilt es nur so lange.
-- NR = Haus. ZWEIT=1: zu zweit, NR = Stelle in der Hauswahl; die Ansicht muss den Spielerwechsel ueberstehen
local s, r, p = ...; local W, B, MD = 0x402000, 0x408000, emu.memType.snesDebug
local function nachbarn() local n, da = 0, {}; for i = 0, 1727 do local t = emu.read16(B + 2 * i, MD); if t < 0x6000 then local c = t & 0xfff; if not da[c] then da[c] = true; local z = emu.read(W + c, MD) & 31; if z >= 19 and z <= 24 then n = n + 1 end end end end return n end
local function soll(was, an) local a, n = s.x("ANSICHT"), nachbarn(); p.gleich(was .. ": Lastansicht", a, an and 1 or 0); p.gleich(was .. ": Nachbarn " .. (an and "weg" or "da"), n == 0, an); end
if os.getenv("ZWEIT") then s.start(2, tonumber(os.getenv("NR"))); s.warte(40); s.druck("b", 4, 60); s.warte(130); s.druck("b", 4, 30) end
r.spiel(900); s.warte(60); soll("Anfang", false)
s.druck("r", 4, 60); soll("getippt", true); s.foto("an"); s.warte(300); soll("fuenf Sekunden spaeter", true)
s.druck("l", 3, 90); soll("nach dem Drehen", true); s.foto("gedreht")
s.druck("start", 4, 60); p.gleich("Pause", p.u16("steuern"), 0); s.druck("b", 4, 60); p.gleich("weiter", p.u16("steuern"), 1); soll("nach der Pause", true)
s.druck("r", 4, 60); soll("nochmal getippt", false); s.foto("aus")
s.druck("r", 4, 4); s.druck("r", 4, 60); soll("schnell zweimal getippt", false)
p.taste(p.bild() + 1, p.bild() + 70, "r"); s.warte(60); soll("gehalten", true); s.warte(70); soll("losgelassen", false)
s.druck("r", 4, 60); soll("wieder getippt", true); p.taste(p.bild() + 1, p.bild() + 40, "r"); s.warte(100); soll("an, dann lange gehalten", false)
s.druck("r", 4, 60); soll("vor dem Schlag", true)
if os.getenv("ZWEIT") then
  local d = s.x("DRAN"); s.druck("b", 6, 10); s.bis(function() return s.x("DRAN") ~= d or s.x("ERGEBNIS") ~= 0 end, 1500); p.gleich("der andere ist dran", s.x("DRAN") ~= d, true)
  s.bis(function() return s.x("RUHT") == 1 end, 900); s.warte(60); soll("nach dem Spielerwechsel", true); s.foto("wechsel"); s.druck("r", 4, 60); soll("der andere schaltet aus", false)
else      -- neu anfangen (Start lange halten): die Ansicht muss wieder normal sein
  s.druck("b", 4, 120); p.taste(p.bild() + 1, p.bild() + 40, "start"); s.warte(50); r.spiel(900); s.warte(60); p.gleich("neu angefangen", s.x("KOSTEN"), 0); soll("nach dem Neustart", false); s.foto("neustart")
end
