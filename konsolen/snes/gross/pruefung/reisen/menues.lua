-- Alle Tafeln auf Englisch und Deutsch: Optionen, Pause in jeder Spielart, Tipp nach zwei Fehlversuchen, Misserfolg
local s, r, p = ...; s.start(0, tonumber(os.getenv("NR") or 1)); s.warte(20); s.foto("1_wahl"); s.druck("b", 4, 30); s.foto("2_auftakt"); s.warte(70); s.foto("3_auftakt"); r.spiel()
if s.x("LADUNG") > 0 then s.werkzeug(2); s.druck("b", 3, 20) end; s.hin(20, 200); s.warte(10); s.druck("b", 4, 10); s.foto("4_leer")
s.druck("start", 5, 20); s.foto("5_pause"); s.druck("b", 3, 30); for v = 1, 3 do s.druck("b", 5, 20); s.taste = nil; p.taste(p.bild() + 1, p.bild() + 40, "start"); s.warte(120); r.spiel() end
s.druck("start", 5, 20); s.foto("6_pause2"); s.druck("down", 3, 8); s.druck("down", 3, 8); s.druck("b", 3, 20); s.foto("7_tipp")
