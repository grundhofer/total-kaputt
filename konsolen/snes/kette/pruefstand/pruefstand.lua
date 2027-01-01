-- Pruefstand fuer Mesen (--testRunner). Wird von einem Pruefplan mit dofile geladen:
--   local p = dofile(os.getenv("BL_PRUEFSTAND"))
-- Bilder zaehlen ab 1 = erstes fertiges Bild nach dem Einschalten.
local p = {}
local MD = emu.memType.snesDebug            -- lesen ohne Nebenwirkung
local EREIGNIS = emu.eventType

local aus = os.getenv("BL_AUSGABE")
local S = dofile(os.getenv("BL_SYMBOLE"))
local bild = 0
local tasten, fotos, fragen, strecken, fehler, zeilen = {}, {}, {}, {}, 0, {}
local fertig = false

p.TAKTE_JE_BILD = 357368                    -- NTSC: 262 Zeilen zu 1364 Takten
p.TAKTE_JE_ZEILE = 1364

local function sag(t) print("[P] " .. t); zeilen[#zeilen + 1] = t end
p.sag = sag

local function adr(name)
  if type(name) == "number" then return name end
  local s = S[name]
  if not s then error("Symbol fehlt in der Symboltabelle: " .. name, 0) end
  return s[1]
end
p.adresse = adr

-- Speicher lesen und schreiben. n = Index bei Feldern.
function p.u8(name, n)  return emu.read(adr(name) + (n or 0), MD) end
function p.u16(name, n) return emu.read16(adr(name) + 2 * (n or 0), MD) end
function p.s16(name, n) return emu.read16(adr(name) + 2 * (n or 0), MD, true) end
function p.u32(name, n) return emu.read32(adr(name) + 4 * (n or 0), MD) & 0xffffffff end
function p.schreib16(name, wert, n) emu.write16(adr(name) + 2 * (n or 0), wert, MD) end
function p.bild() return bild end

-- Tasten: up down left right a b x y l r select start
function p.taste(von, bis, ...)
  local t = {}
  for _, k in ipairs({...}) do t[k] = true end
  tasten[#tasten + 1] = {von, bis, t}
end

function p.foto(b, name) fotos[b] = name or string.format("bild_%05d", b) end

-- f() laeuft am Ende von Bild b
function p.bei(b, f) fragen[b] = fragen[b] or {}; table.insert(fragen[b], f) end

function p.gleich(was, ist, soll)
  local ok = ist == soll
  if not ok then fehler = fehler + 1 end
  sag(string.format("%s  %s: %s (soll %s)", ok and "ok    " or "FEHLER", was, tostring(ist), tostring(soll)))
end
function p.zwischen(was, ist, a, b)
  local ok = ist >= a and ist <= b
  if not ok then fehler = fehler + 1 end
  sag(string.format("%s  %s: %s (soll %s bis %s)", ok and "ok    " or "FEHLER", was, tostring(ist), a, b))
end

-- PNG selbst schreiben: emu.takeScreenshot() liest aus dem Zeichenfaden und
-- liefert im Schnelllauf manchmal das vorige Bild. getScreenBuffer() ist genau.
local crc_tab
local function crc(t)
  if not crc_tab then
    crc_tab = {}
    for i = 0, 255 do
      local c = i
      for _ = 1, 8 do c = c & 1 == 1 and 0xedb88320 ~ c >> 1 or c >> 1 end
      crc_tab[i] = c
    end
  end
  local c = 0xffffffff
  for i = 1, #t do c = crc_tab[(c ~ t:byte(i)) & 255] ~ c >> 8 end
  return c ~ 0xffffffff
end
local function png(pfad)
  local b = emu.getScreenBuffer()
  local breit = #b > 130000 and 512 or 256
  local fach = breit // 256                 -- 2 bei doppelter Aufloesung
  local hoch, rand = 224 * fach, 7 * fach   -- Mesen liefert 239 Zeilen, sichtbar sind 224
  if #b // breit < hoch + rand then hoch, rand = #b // breit, 0 end
  local teile = {}
  for i = 0, hoch - 1 do
    local y = i + rand
    local z = {"\0"}
    for x = 1, breit do z[x + 1] = string.pack(">I3", b[y * breit + x]) end
    teile[i + 1] = table.concat(z)
  end
  local roh = table.concat(teile)
  local a1, a2 = 1, 0
  for i = 1, #roh do a1 = a1 + roh:byte(i); a2 = a2 + a1; if i % 2000 == 0 then a1 = a1 % 65521; a2 = a2 % 65521 end end
  local z = {"\x78\x01"}
  for i = 1, #roh, 65535 do
    local st = roh:sub(i, i + 65534)
    z[#z + 1] = string.pack("<BI2I2", i + 65535 > #roh and 1 or 0, #st, #st ~ 0xffff) .. st
  end
  z[#z + 1] = string.pack(">I4", a2 % 65521 << 16 | a1 % 65521)
  local function stueck(typ, d) return string.pack(">I4", #d) .. typ .. d .. string.pack(">I4", crc(typ .. d)) end
  local f = assert(io.open(pfad, "wb"))
  f:write("\x89PNG\r\n\x1a\n", stueck("IHDR", string.pack(">I4I4BBBBB", breit, hoch, 8, 2, 0, 0, 0)),
    stueck("IDAT", table.concat(z)), stueck("IEND", ""))
  f:close()
end

local function messer(name) return {name = name, n = 0, summe = 0, max = 0, min = math.huge, wo = 0} end
local function buchen(m, d)
  m.n = m.n + 1; m.summe = m.summe + d; m.letzter = d
  if d > m.max then m.max = d; m.wo = bild end
  if d < m.min then m.min = d end
end

-- Zeit zwischen zwei Marken im Code (Labels)
function p.strecke(name, anfang, ende)
  local m = messer(name); strecken[#strecken + 1] = m
  local t0
  emu.addMemoryCallback(function() t0 = emu.getMasterClock() end, emu.callbackType.exec, adr(anfang))
  emu.addMemoryCallback(function()
    if t0 then buchen(m, emu.getMasterClock() - t0); t0 = nil end
  end, emu.callbackType.exec, adr(ende))
  return m
end

-- Zeit einer mit JSL gerufenen Funktion. Das Programm bleibt unveraendert: am
-- Eingang wird die Ruecksprungadresse vom Stapel gelesen und dort gestoppt.
-- Der erste Aufruf je Rufstelle zaehlt nicht mit. Unterbrechungen sind enthalten.
function p.miss(name)
  local m = messer(name); strecken[#strecken + 1] = m
  local offen, bekannt, neu = {}, {}, {}
  emu.addMemoryCallback(function()
    local sp = emu.getCpuState().sp
    local r = emu.read16(sp + 1, MD) | emu.read(sp + 3, MD) << 16
    r = r & 0xff0000 | (r + 1) & 0xffff
    if bekannt[r] then offen[#offen + 1] = {r, sp + 3, emu.getMasterClock()}
    elseif bekannt[r] == nil then bekannt[r] = false; neu[#neu + 1] = r end
  end, emu.callbackType.exec, adr(name))
  m.anmelden = function()                   -- nur am Bildende neue Haltestellen setzen
    for _, r in ipairs(neu) do
      bekannt[r] = true
      emu.addMemoryCallback(function()
        local o = offen[#offen]
        if o and o[1] == r and emu.getCpuState().sp == o[2] then
          offen[#offen] = nil
          buchen(m, emu.getMasterClock() - o[3])
        end
      end, emu.callbackType.exec, r)
    end
    neu = {}
  end
  return m
end

-- Ergebnis i der Stoppuhr im ROM (start/stoppuhr.s) in Takten. Bild beginnt bei Zeile 225 (NMI).
function p.stoppuhr(i)
  local function lage(n)
    return ((p.u16("erg_v", n) - 225) % 262) * p.TAKTE_JE_ZEILE + p.u16("erg_h", n) * 4
  end
  local bilder = (p.u16("erg_b", 2 * i + 1) - p.u16("erg_b", 2 * i)) & 255
  return bilder * p.TAKTE_JE_BILD + lage(2 * i + 1) - lage(2 * i)
end

local function zahl(x) return string.format("%d", math.floor(x + .5)) end
local function bericht()
  if #strecken > 0 then
    sag(string.format("%-20s %7s %9s %9s %9s %8s %7s %6s", "Takte (21,48 MHz)", "Aufrufe", "min", "mittel", "max", "% Bild", "Zeilen", "Bild"))
  end
  local f = assert(io.open(aus .. "/messung.csv", "w"))
  f:write("name;aufrufe;min;mittel;max;bild_des_max\n")
  for _, m in ipairs(strecken) do
    if m.n > 0 then
      sag(string.format("%-20s %7d %9s %9s %9s %7.1f%% %7.1f %6d", m.name, m.n, zahl(m.min), zahl(m.summe / m.n), zahl(m.max),
        100 * m.max / p.TAKTE_JE_BILD, m.max / p.TAKTE_JE_ZEILE, m.wo))
      f:write(string.format("%s;%d;%s;%s;%s;%d\n", m.name, m.n, zahl(m.min), zahl(m.summe / m.n), zahl(m.max), m.wo))
    else
      fehler = fehler + 1
      sag("FEHLER  " .. m.name .. ": keine Messung")
    end
  end
  f:close()
end

function p.ende(b) p.letztes = b end

local function schluss(kode)
  if fertig then return end
  fertig = true
  local ok, e = pcall(bericht)
  if not ok then fehler = fehler + 1; sag("FEHLER  im Bericht: " .. tostring(e)) end
  sag(fehler == 0 and "ERGEBNIS: bestanden" or "ERGEBNIS: " .. fehler .. " Fehler")
  local f = assert(io.open(aus .. "/bericht.txt", "w"))
  f:write(table.concat(zeilen, "\n"), "\n"); f:close()
  emu.stop(kode ~= 0 and kode or (fehler > 0 and 1 or 0))
end

local function sicher(f)                    -- Fehler im Pruefplan beenden den Lauf
  return function()
    if fertig then return end
    local ok, e = pcall(f)
    if not ok then fehler = fehler + 1; sag("FEHLER  im Pruefplan: " .. tostring(e)); schluss(2) end
  end
end

emu.addEventCallback(sicher(function()
  local t = {up=false, down=false, left=false, right=false, a=false, b=false, x=false, y=false,
             l=false, r=false, select=false, start=false}
  for _, e in ipairs(tasten) do
    if bild + 1 >= e[1] and bild + 1 <= e[2] then for k in pairs(e[3]) do t[k] = true end end
  end
  emu.setInput(t, 0)
end), EREIGNIS.inputPolled)

emu.addEventCallback(sicher(function()
  bild = bild + 1
  for _, m in ipairs(strecken) do if m.anmelden then m.anmelden() end end
  if fotos[bild] then
    png(aus .. "/" .. fotos[bild] .. ".png")
    sag("Bild " .. bild .. " -> " .. fotos[bild] .. ".png")
  end
  for _, f in ipairs(fragen[bild] or {}) do f() end
  if p.letztes and bild >= p.letztes then schluss(0) end
end), EREIGNIS.endFrame)

return p
