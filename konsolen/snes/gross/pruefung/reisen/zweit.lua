-- Zu zweit ohne zu lesen: nur B druecken, mal drehen. PADS=2: zweites Pad drueckt X und spielt mit
local s, r, p = ...; local pads = os.getenv("BL_PADS") == "2"; s.start(2, tonumber(os.getenv("NR"))); s.warte(40); s.foto("a_wahl"); s.druck("b", 4, 60); s.foto("a_runde"); s.warte(130); s.foto("a_runde2")
if pads then s.pad2 = true; s.druck("x", 4, 20); s.pad2 = false; s.foto("a_runde3") end
s.druck("b", 4, 30); r.spiel(); r.bilder(40)
for zug = 1, 30 do if s.x("ERGEBNIS") ~= 0 then break end local d = s.x("DRAN"); s.pad2 = pads and d == 1
  if zug % 3 == 0 then s.druck("y", 4, 15) end if zug % 4 == 0 then s.druck("l", 4, 30) end if zug % 5 == 0 then s.druck(zug % 2 == 0 and "left" or "right", 16, 5) end
  s.druck("b", 6, 10); s.pad2 = false; if zug < 4 or zug % 5 == 0 then r.sag("Zug " .. zug) end
  s.bis(function() return s.x("DRAN") ~= d or s.x("ERGEBNIS") ~= 0 end, 900); if zug == 6 then r.sag("warte auf Bedenkzeit"); s.bis(function() return s.x("DRAN") == d end, 2500); r.sag("Bedenkzeit um") end end
r.sag("Ende der Schleife"); r.ende(1500); s.warte(600)
