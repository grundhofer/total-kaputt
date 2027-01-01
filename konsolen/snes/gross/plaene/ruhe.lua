local p = dofile(os.getenv("BL_PRUEFSTAND"))
p.foto(120, "ruhe"); local v0 = 0; p.bei(80, function() v0 = p.u16("verpasst") end)      -- davor wird geladen
p.bei(120, function() p.sag(string.format("fertig %d bild %d verpasst %d steht %d von %d Bodenlast %d ruht %d", p.u16("fertig"), p.u16("bild_zaehler"), p.u16("verpasst"), p.u16(0x3718), p.u16(0x371a), p.u16(0x372c), p.u16(0x372e))) end)
p.bei(121, function() p.gleich("steht", p.u16(0x3718), p.u16(0x371a)); p.gleich("Kern ruht", p.u16(0x372e), 1); p.gleich("verpasst nach dem Laden", p.u16("verpasst") - v0, 0) end)
p.ende(122)
