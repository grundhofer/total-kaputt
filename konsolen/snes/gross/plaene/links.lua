-- Level 1: beide Pfeiler links auf Hoehe 1 herausschlagen (Prueffuss, auch verdeckte Zellen). Das Haus muss nach links kippen
local h = dofile(os.getenv("BL_ORDNER") .. "/hilfe.lua"); local p, q = h.p, h.q
h.messen(); local b = 60
for _, t in ipairs{ {2,2},{3,2},{2,3},{3,3},{2,6},{3,6},{2,7},{3,7} } do h.schlag(b, 1, t[1], 1, t[2], 3); b = b + 16 end
h.stand(58, "heil"); h.stand(b, "geschlagen")
for i = b - 40, b + 400, 8 do p.foto(i, string.format("v%04d", i)) end
for _, i in ipairs{ 60, 120, 200, 300, 400 } do h.stand(b + i, "") end
p.bei(b + 401, function() p.gleich("grosse Stuecke", #h.stuecke, 1); p.gleich("kippt nach links", h.stuecke[1] and h.richtung(h.stuecke[1]) or "-", "links"); p.gleich("Kern ruht am Ende", p.u16(0x372e), 1); p.zwischen("Rest", h.steht(), 0, 54); h.stueckliste(); q.bericht() end); p.ende(b + 402)
