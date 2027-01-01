-- Haus 6: der Satz mit zwei Zeilen in Levelwahl, Auftakt und Pause, die Bandregel im Auftakt, die Kamerahilfe nach dem Start. BL_SPRACHE=1: englisch
local s = dofile(os.getenv("BL_ORDNER") .. "/spieler.lua"); local p = s.p
s.los(function()
  s.bis(function() return p.u16("fertig") == 4711 end, 600); s.warte(420); s.druck("start", 4); s.warte(240)
  if os.getenv("BL_SPRACHE") then for _ = 1, 2 do s.druck("down", 3, 6) end; s.druck("b", 3, 20); s.druck("b", 3, 10); s.druck("y", 3, 20); for _ = 1, 2 do s.druck("up", 3, 6) end end
  s.druck("b", 3, 30); for _ = 1, 5 do s.druck("right", 3, 40) end; s.warte(30); s.foto("1_wahl"); s.druck("b", 3, 60); s.foto("2_auftakt"); s.warte(65); s.foto("3_auftakt2"); s.warte(120)
  s.druck("b", 4, 60); s.foto("4_hilfe"); s.druck("start", 4, 30); s.foto("5_pause"); s.druck("start", 4, 60); s.druck("l", 4, 60); s.foto("6_gedreht")
end)
