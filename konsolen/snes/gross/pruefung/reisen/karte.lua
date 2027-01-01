-- Schadenskarte: lesen, Ladungen LAD "x,y,z,st;..." setzen, zuenden, alles ansehen
local s, r, p = ...; s.start(3, tonumber(os.getenv("NR"))); s.warte(40); s.foto("a_wahl"); s.druck("b", 4, 60); r.spiel(); r.bilder(30)
for v = 1, 4 do s.warte(60); s.druck("l", 4, 40) end
for _, o in ipairs{{40,60},{60,150},{128,150},{200,120},{200,60},{128,60}} do s.hin(o[1], o[2]); s.warte(25) end
s.druck("b", 4, 30)
for x, y, z, st in os.getenv("LAD"):gmatch("(%d+),(%d+),(%d+),(%d+)") do r.ladung(tonumber(x), tonumber(y), tonumber(z), tonumber(st)) end
s.warte(40); r.takt = tonumber(os.getenv("TAKT") or 12); r.sag("geladen"); r.zuend(); r.ende(4000); r.takt = 30; s.warte(700); r.sag("Rechnung")
