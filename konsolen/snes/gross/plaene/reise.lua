-- Spielprobe als Reise: nur Pad, Bilder in festem Takt. T_REISE = Datei aus pruefung/reisen/, bekommt s (plaene/spieler.lua) und r (Hilfen)
local s = dofile(os.getenv("BL_ORDNER") .. "/spieler.lua"); local p = s.p; local r = { n = 0, takt = 0 }
function r.bilder(takt) r.takt = takt; r.ab = p.bild() end      -- ab jetzt alle takt Bilder ein Foto, 0 = aus
function r.sag(t) p.sag(string.format("B%d %s | Modus %d Haus %d Werkz %d H%d K%d L%d P%d S%d gelegt %d Kosten %d gef %d Nb %d Band %d ruht %d Erg %d Geld %d Last %d steuern %d halt %d", p.bild(), t, s.x("MODUS"), s.x("LEVEL"), s.x("WERKZEUG"), s.x("HAMMER"), s.x("KANONE"), s.x("LADUNG"), s.x("STUETZE"), s.x("SEIL"), s.x("LAD_N"), s.x("KOSTEN"), s.x("GEFALLEN"), s.x("NB_WEG"), s.x("BAND"), s.x("RUHT"), s.x("ERGEBNIS"), s.x("GELD"), s.x("ZITTER"), p.u16("steuern"), p.u16("halt"))) end
function r.spiel(m) s.bis(function() return p.u16("steuern") == 1 end, m or 400); s.warte(5) end
function r.ende(m) local n = s.bis(function() return s.x("ERGEBNIS") ~= 0 end, m or 2500); r.sag("Ergebnis nach " .. tostring(n)); return n end
function r.hau(n, dauer, pause) for _ = 1, n do if s.x("ERGEBNIS") ~= 0 then break end s.druck("b", dauer or 4, pause or 20) end end
function r.zuend() s.druck("a", 28, 5) end
function r.ladung(x, y, z, st) s.werkzeug(2); if not s.auf(x, y, z) then r.sag("nicht zu treffen"); return end for _ = 1, 4 do if s.x("STUFE") == (st or 1) - 1 then break end s.druck("x", 3, 5) end s.druck("b", 3, 10) end
emu.addEventCallback(function() if r.takt > 0 and (p.bild() - r.ab) % r.takt == 0 then r.n = r.n + 1; p.foto(p.bild() + 1, string.format("r%03d_%05d", r.n, p.bild() + 1)) end end, emu.eventType.endFrame)
s.los(function() assert(loadfile(os.getenv("T_REISE")))(s, r, p, s.h); r.takt = 0; r.sag("Ende der Reise") end)
