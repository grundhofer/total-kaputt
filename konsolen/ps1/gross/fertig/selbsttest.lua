-- Selbsttest fuer spielen.sh --pruefen: ohne Spielstand von der Sprachfrage (Zustand 18, Deutsch bestaetigen) mit Tasten in Level 1, ein starker Hammerschlag, kein verpasstes Bild. ADR und EINTRITT stehen in adressen.lua, AUS setzt spielen.sh
local ffi = require 'ffi'; local ram = PCSX.getMemPtr(); local pad = PCSX.SIO0.slots[1].pads[1]
local function v(n) return ffi.cast('uint32_t*', ram + bit.band(ADR[n], 0x1fffff))[0] end
local vb, an, fertig = 0, false, false; HOERER = {}
local function ende(gut, text) if fertig then return end; fertig = true; local f = Support.File.open(AUS, 'TRUNCATE'); f:write((gut and 'gut: ' or 'FEHLER: ') .. text .. '\n'); f:close(); PCSX.quit(gut and 0 or 1) end
START_BP = PCSX.addBreakpoint(EINTRITT, 'Exec', 4, 'start', function() if not an then an = true; vb = 0 end; return true end)
-- VBlank, Taste (3 Start, 14 Kreuz, 13 Kreis), Dauer
local T = {{200, 14, 6}, {400, 3, 6}, {700, 14, 6}, {780, 14, 6}, {910, 13, 4}, {950, 14, 28}}; local gefragt
local function schritt()
    vb = vb + 1; if not an then if vb > 3600 then ende(false, 'das Programm startet nicht') end; return end
    for _, e in ipairs(T) do if vb == e[1] then pad.setOverride(e[2]) elseif vb == e[1] + e[3] then pad.clearOverride(e[2]) end end
    if vb == 190 then gefragt = v'zustand' == 18 end
    if vb == 1100 then
        local gut = gefragt and v'zustand' == 6 and v'sprache' == 0 and v'level_wahl' == 1 and v'kosten' == 2 and v'n_eingriffe' == 1 and v'verpasst' == 0 and v'haengt' == 0
        ende(gut, string.format('Sprachfrage %s, Zustand %d (Spiel = 6), Level %d, Kosten %d (Hammer stark = 2), %d Bilder, verpasst %d, haengt %d', gefragt and 'gestellt' or 'FEHLT', v'zustand', v'level_wahl', v'kosten', v'bild_nr', v'verpasst', v'haengt'))
    end
end
HOERER[1] = PCSX.Events.createEventListener('GPU::Vsync', function() local ok, f = pcall(schritt); if not ok then ende(false, tostring(f)) end end)
if PCSX.settings and PCSX.settings.spu then PCSX.settings.spu.Speed = 0 end
