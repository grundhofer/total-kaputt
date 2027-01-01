-- Laeuft im Emulator (PCSX-Redux). Erwartet die globale Tabelle KONFIG, die lauf.py erzeugt.
-- Gezaehlt werden VBlanks ab dem ersten Befehl des Programms.
local ffi = require 'ffi'
local K = KONFIG
local aus = Support.File.open(K.ordner .. '/roh.txt', 'TRUNCATE')
local function schreibe(...) aus:write(string.format(...) .. '\n') end

local ram = PCSX.getMemPtr()
local function adr(a) return bit.band(a, 0x1fffff) end
local lesen = {
    u8 = function(a) return ram[adr(a)] end,
    s8 = function(a) return ffi.cast('int8_t*', ram + adr(a))[0] end,
    u16 = function(a) return ffi.cast('uint16_t*', ram + adr(a))[0] end,
    s16 = function(a) return ffi.cast('int16_t*', ram + adr(a))[0] end,
    u32 = function(a) return ffi.cast('uint32_t*', ram + adr(a))[0] end,
    s32 = function(a) return ffi.cast('int32_t*', ram + adr(a))[0] end,
}

local vb, gestartet, fertig = 0, false, false
BP, HOERER = {}, {}  -- global, sonst raeumt die Speicherbereinigung sie weg

local function ende(code)
    if fertig then return end
    fertig = true
    schreibe('ende %d', code)
    aus:close()
    PCSX.quit(code)
end

-- Funktionen messen: Takte vom Einsprung bis zum Ruecksprung (Unterbrechungen eingeschlossen).
local stat = {}
for _, f in ipairs(K.funktionen) do
    local s = { name = f.name, n = 0, summe = 0, kurz = math.huge, lang = 0, offen = false, zurueck = {} }
    stat[#stat + 1] = s
    BP[#BP + 1] = PCSX.addBreakpoint(f.adresse, 'Exec', 4, f.name, function()
        if s.offen then return true end
        s.offen, s.start = true, PCSX.getCPUCycles()
        local ra = PCSX.getRegisters().GPR.n.ra
        if not s.zurueck[ra] then
            s.zurueck[ra] = true
            BP[#BP + 1] = PCSX.addBreakpoint(ra, 'Exec', 4, f.name .. '_ende', function()
                if not s.offen then return true end
                s.offen = false
                local t = tonumber(PCSX.getCPUCycles() - s.start)
                s.n, s.summe = s.n + 1, s.summe + t
                if t < s.kurz then s.kurz = t end
                if t > s.lang then s.lang = t end
                return true
            end)
        end
        return true
    end)
end

local start_bp
start_bp = PCSX.addBreakpoint(K.eintritt, 'Exec', 4, 'start', function()
    if not gestartet then
        gestartet = true
        schreibe('start %s', tostring(PCSX.getCPUCycles()):gsub('ULL', ''))
    end
    return true
end)
BP[#BP + 1] = start_bp

local pad = PCSX.SIO0.slots[1].pads[1]
local function speichere(slice, name)
    local f = Support.File.open(K.ordner .. '/' .. name, 'TRUNCATE')
    f:writeMoveSlice(slice)
    f:close()
end

local letzter_takt
local function vblank()
    if fertig then return end
    if not gestartet then
        vb = vb + 1
        if vb > 1500 then schreibe('fehler Programm nie gestartet'); ende(3) end
        return
    end
    if not letzter_takt then vb = -1 end
    letzter_takt = PCSX.getCPUCycles()
    vb = vb + 1
    if K.absturz then
        local u = lesen.u32(K.absturz)
        if u ~= 0 then
            schreibe('absturz %d %08x %08x %08x', vb, u, lesen.u32(K.absturz + 4), lesen.u32(K.absturz + 8))
            return ende(4)
        end
    end
    for _, e in ipairs(K.eingaben) do
        if vb == e[1] then pad.setOverride(e[2]) end
        if vb == e[1] + e[3] then pad.clearOverride(e[2]) end
    end
    if K.lesen_jedes or K.lesen[vb] then
        local t = {}
        for _, v in ipairs(K.variablen) do
            for i = 0, v.anzahl - 1 do t[#t + 1] = tostring(lesen[v.typ](v.adresse + i * v.breite)) end
        end
        schreibe('werte %d %s %s', vb, tostring(letzter_takt):gsub('ULL', ''), table.concat(t, ' '))
    end
    if K.bilder[vb] then
        local s = PCSX.GPU.takeScreenShot()
        schreibe('bild %d %d %d %d', vb, tonumber(s.width), tonumber(s.height), tonumber(s.bpp))
        speichere(s.data, string.format('bild_%05d.roh', vb))
    end
    if K.vram[vb] then speichere(PCSX.GPU.getVRAM(), string.format('vram_%05d.roh', vb)) end
    if vb >= K.dauer then
        for _, s in ipairs(stat) do
            if s.n > 0 then schreibe('funktion %s %d %d %d %d', s.name, s.n, s.kurz, s.summe / s.n, s.lang)
            else schreibe('funktion %s 0 0 0 0', s.name) end
        end
        ende(0)
    end
end
HOERER[1] = PCSX.Events.createEventListener('GPU::Vsync', function()
    local ok, f = pcall(vblank)
    if not ok then print('LUA-FEHLER ' .. tostring(f)); pcall(schreibe, 'fehler %s', tostring(f)); ende(5) end
end)
if PCSX.settings and PCSX.settings.spu then PCSX.settings.spu.Speed = 0 end  -- nicht auf Echtzeit bremsen
