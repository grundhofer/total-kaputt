-- Bildfolge eines ganzen Einsturzes, gezaehlt ab dem ersten Bild des grossen Stuecks: BL_RICHTUNG=vorn|rechts|links|hinten BL_AB BL_BIS BL_SCHRITT (Bilder)
local h = dofile(os.getenv("BL_ORDNER") .. "/hilfe.lua"); local p, q = h.p, h.q
local Z = { vorn = { {2,2},{2,3},{3,2},{3,3},{6,2},{6,3},{7,2},{7,3} }, links = { {2,2},{3,2},{2,3},{3,3},{2,6},{3,6},{2,7},{3,7} },
  rechts = { {6,2},{7,2},{6,3},{7,3},{6,6},{7,6},{6,7},{7,7} }, hinten = { {2,6},{3,6},{2,7},{3,7},{6,6},{7,6},{6,7},{7,7} } }
local b = 60; for _, t in ipairs(Z[os.getenv("BL_RICHTUNG") or "vorn"]) do h.schlag(b, 1, t[1], 1, t[2], 3); b = b + 16 end
local ab, bis, st = tonumber(os.getenv("BL_AB") or 0), tonumber(os.getenv("BL_BIS") or 300), tonumber(os.getenv("BL_SCHRITT") or 8); local t0, ende
if os.getenv("BL_MESSEN") then h.messen() end
emu.addEventCallback(function() local s = h.stuecke[1]; if s and not t0 then t0 = s.bild; for i = math.max(ab, 1), bis, st do p.foto(t0 + i, string.format("b%04d", i)) end; p.ende(t0 + bis + 2)
    p.bei(t0 + bis + 1, function() h.stueckliste(); h.stand(p.bild(), "Ende"); if os.getenv("BL_MESSEN") then q.bericht() end end) end end, emu.eventType.endFrame)
