-- Level 1, Loesung A: beide vorderen Pfeiler auf Hoehe 1 herausschlagen. Das Haus muss nach vorn kippen
local h = dofile(os.getenv("BL_ORDNER") .. "/hilfe.lua"); local p, q = h.p, h.q
h.messen(); local b = 60
for _, x in ipairs{ 2, 3, 6, 7 } do for z = 2, 3 do h.schlag(b, 1, x, 1, z, 3); b = b + 16 end end
h.stand(58, "heil"); h.stand(b, "geschlagen")
for i = b - 40, b + 400, 8 do p.foto(i, string.format("v%04d", i)) end
for _, i in ipairs{ 60, 120, 200, 300, 400 } do h.stand(b + i, "") end
p.bei(b + 401, function() p.gleich("grosse Stuecke", #h.stuecke, 1); p.gleich("kippt nach vorn", h.stuecke[1] and h.richtung(h.stuecke[1]) or "-", "vorn"); p.gleich("Kern ruht am Ende", p.u16(0x372e), 1); p.zwischen("Rest", h.steht(), 0, 54); h.stueckliste(); q.bericht() end); p.ende(b + 402)
