-- Anfaenger, liest nichts: drueckt B, wo das Kreuz liegt; dann anderes Werkzeug, B, A halten, einmal drehen
local s, r, p = ...; local nr = tonumber(os.getenv("NR")); s.start(0, nr); s.warte(30); s.foto("a_wahl"); s.druck("b", 4, 40); s.foto("a_auftakt1"); s.warte(70); s.foto("a_auftakt2"); r.spiel(); r.bilder(45)
r.hau(6, 5, 18); r.sag("sechs Schlaege"); s.warte(200)
r.hau(4, 30, 18); r.sag("vier starke"); s.warte(150)
for i = 1, 4 do if s.x("ERGEBNIS") ~= 0 then break end s.druck("y", 4, 25); s.druck("b", 5, 40); s.druck("b", 5, 40); s.druck("a", 30, 60); r.sag("Werkzeug " .. i); end
s.warte(300); s.druck("l", 4, 40); r.hau(6, 5, 18); s.druck("right", 20, 10); r.hau(8, 5, 18); r.sag("gedreht und gehauen"); r.takt = 90; r.ende(1500); s.warte(500); r.sag("vor der Wertung")
