-- Durchblick: mit gehaltener Lastansicht (R) verschwinden die Nachbarn, man sieht und zielt durch sie hindurch. NR = Haus
local s, r, p = ...; local nr = tonumber(os.getenv("NR") or "4"); local W, B, MD = 0x402000, 0x408000, emu.memType.snesDebug
local function zaehl()          -- sichtbare Bloecke von Haus und Nachbarn
  local h, n, da = 0, 0, {}; for i = 0, 1727 do local t = emu.read16(B + 2 * i, MD); if t < 0x6000 then local c = t & 0xfff; if not da[c] then da[c] = true; local z = emu.read(W + c, MD); if z ~= 0 and z ~= 255 then if (z & 31) >= 19 and (z & 31) <= 24 then n = n + 1 else h = h + 1 end end end end end return h, n end
local function welt() local q = 0; for c = 0, 2559 do q = (q * 31 + emu.read(W + c, MD)) & 0xffffffff end return q end
local function halte(n) p.taste(p.bild() + 1, p.bild() + n, "r") end
s.bis(function() return p.u16("steuern") == 1 end, 900); s.warte(60)
for b = 0, 3 do
  local h0, n0 = zaehl(); local w0 = welt(); s.foto(string.format("v%d_ohne", b)); local v = p.u16("verpasst"); halte(70); s.warte(40); local h1, n1 = zaehl(); s.foto(string.format("v%d_mit", b)); s.warte(50); local h2, n2 = zaehl()
  p.sag(string.format("BLICK %d: Haus %d -> %d, Nachbarn %d -> %d, danach %d/%d, Gitter %s, verpasst %d", b, h0, h1, n0, n1, h2, n2, (w0 == welt()) and "gleich" or "ANDERS", p.u16("verpasst") - v))
  s.druck("l", 3, 40)
end
-- mit gehaltenem R sprengen: sobald etwas faellt, muessen die Nachbarn wieder da sein, auch wenn R gehalten bleibt
if os.getenv("LADUNGEN") then
  halte(2400); s.warte(20); for x, y, z in os.getenv("LADUNGEN"):gmatch("(%d+)%.(%d+)%.(%d+)") do r.ladung(tonumber(x), tonumber(y), tonumber(z), 1) end
  local _, n = zaehl(); p.sag(string.format("gelegt %d, Nachbarn sichtbar %d", s.x("LAD_N"), n)); s.foto("gelegt"); r.zuend()
  local los, da = nil, nil; for i = 1, 900 do s.warte(1); local lose = 0; for c = 0, 2559, 1 do local z = emu.read(W + c, MD); if z > 127 and z < 255 then lose = lose + 1 end end
    if lose > 0 and not los then los = i end if los and not da then local _, m = zaehl(); if m > 0 then da = i; p.sag(string.format("faellt ab Bild %d, Nachbarn wieder da ab Bild %d (%d Bloecke)", los, da, m)); s.foto("faellt") end end if da and i > da + 60 then break end end
  if not da then p.sag("FEHLER: Nachbarn kamen nicht zurueck, gefallen ab " .. tostring(los)) end end
