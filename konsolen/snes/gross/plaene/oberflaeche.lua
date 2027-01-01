local s = dofile(os.getenv("BL_ORDNER") .. "/spieler.lua"); local p = s.p
s.los(function()
  s.warte(60); s.foto("u01_laden"); s.warte(400); s.foto("u02_titel"); s.warte(200); s.foto("u03_titel_last")
  s.druck("start", 4); s.warte(10); s.foto("u04_knall"); s.warte(30); s.foto("u05"); s.warte(60); s.foto("u06"); s.warte(120); s.foto("u07_menue")
  for _ = 1, 4 do s.druck("down") end; s.druck("b", 3, 20); s.foto("u08_optionen"); s.druck("b", 3, 10); s.foto("u09_english"); s.druck("b", 3, 10); s.druck("y", 3, 20)
  for _ = 1, 4 do s.druck("up") end; s.druck("b", 3, 60); s.foto("u10_wahl"); s.druck("b", 3, 40); s.foto("u11_auftakt1"); s.warte(70); s.foto("u12_auftakt2"); s.warte(90); s.foto("u13_spiel")
  p.sag(string.format("Startzelle %x, getroffen %x", s.x("STARTZ"), s.x("ZIELT")))
  s.druck("b", 4, 30); s.foto("u14_schlag"); s.druck("start", 4, 20); s.foto("u15_pause")
end)
