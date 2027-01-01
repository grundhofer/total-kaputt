-- Level 1: Lastansicht heil, nach schwachem Schaden (steht) und nach drei Pfeilern (kurz vor dem Bruch). Zahlen direkt aus dem Kern
local h = dofile(os.getenv("BL_ORDNER") .. "/hilfe.lua"); local p, q = h.p, h.q
h.messen()
p.taste(60, 110, "r"); p.foto(58, "l1_heil"); p.foto(105, "l2_heil_last"); p.foto(150, "l3_heil_wieder")
local function last(b, was) p.bei(b, function() local g, ge, r, mx = h.lasten(); p.sag(string.format("Bild %4d  %-24s gruen %3d gelb %2d rot %2d, groesste Last %d %%; Pfeiler vorn links/rechts, hinten links/rechts: %d %d %d %d %%", b, was, g, ge, r, mx * 100 // 128, h.last(2,1,2)*100//128, h.last(7,1,2)*100//128, h.last(2,1,7)*100//128, h.last(7,1,7)*100//128)) end) end
last(100, "heil")
-- schwach: zwei Bloecke eines Pfeilers
h.schlag(160, 1, 2, 1, 2, 3); h.schlag(176, 1, 3, 1, 2, 3); p.taste(230, 330, "r"); last(300, "ein halber Pfeiler weg"); p.foto(300, "l4_schwach_last"); p.foto(345, "l5_schwach")
p.bei(420, function() p.gleich("schwacher Schaden, grosse Stuecke", #h.stuecke, 0); p.zwischen("schwacher Schaden, stehende Bloecke", h.steht(), 170, 180); p.gleich("Kern ruht", p.u16(0x372e), 1) end)
-- ganzer Pfeiler: Haus steht auf drei Beinen
h.schlag(430, 1, 2, 1, 3, 3); h.schlag(446, 1, 3, 1, 3, 3); p.taste(460, 700, "r")
for b = 480, 700, 20 do last(b, "ein Pfeiler weg"); p.foto(b, "m" .. b) end
p.bei(701, function() h.stueckliste(); q.bericht() end); p.ende(702)
