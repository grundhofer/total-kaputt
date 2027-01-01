-- Preisschilder in allen vier Ansichten, vorwaerts und rueckwaerts: liegt jedes Schild beim Ding?
local s, r, p = ...; s.start(3, tonumber(os.getenv("NR"))); s.warte(40); s.druck("b", 4, 60); r.spiel(); s.warte(30); s.foto("v0")
for v = 1, 4 do s.druck("l", 4, 40); s.foto("v" .. v) end; s.hin(20, 190); s.druck("b", 4, 20); s.foto("v5_meldung")
