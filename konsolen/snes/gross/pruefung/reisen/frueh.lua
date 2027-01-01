-- Ungeduldig: Start schon waehrend der Ton laedt, dann ein zweiter Druck mitten in der Sprengung. Misst die Zeit bis zum Menue
local s, r, p = ...; local b0; s.bis(function() return p.u16("fertig") == 4711 end, 600); b0 = p.bild(); s.warte(50); s.druck("start", 4, 0)
local los = s.bis(function() return s.x("EINGRIFFE") > 0 end, 400); p.sag("Knall " .. tostring(los) .. " Bilder nach dem fruehen Druck"); s.warte(60); s.druck("start", 4, 20); s.foto("menue"); p.sag("Menue nach " .. (p.bild() - b0) .. " Bildern")
s.druck("down", 3, 7); s.druck("down", 3, 7); s.foto("menue2"); s.warte(5)
