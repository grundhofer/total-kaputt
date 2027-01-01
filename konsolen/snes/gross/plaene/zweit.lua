-- Zu zweit nur mit den Pads: Haus BL_HAUS (1 bis 5 der Liste). BL_PADS=2: jeder hat seins. Beide hauen der Reihe nach auf die Bloecke aus BL_ZIELE "x,y,z;..."
local s = dofile(os.getenv("BL_ORDNER") .. "/spieler.lua"); local p, h, q = s.p, s.h, s.q; local pads = os.getenv("BL_PADS") == "2"
if os.getenv("BL_LUECKE") then h.luecke() end
s.los(function()
  local haus = tonumber(os.getenv("BL_HAUS") or 1); s.start(2, haus); s.warte(40); s.foto("1_wahl"); s.druck("b", 3, 90); s.foto("2_runde")
  if pads then s.pad2 = true; s.druck("x", 3, 10); s.pad2 = false end; p.gleich("zweites Pad zaehlt", p.u16("pad2_hat"), pads and 1 or 0)
  local ziele = {}; for x, y, z in os.getenv("BL_ZIELE"):gmatch("(%d+),(%d+),(%d+)") do ziele[#ziele + 1] = { tonumber(x), tonumber(y), tonumber(z) } end
  local gewonnen, beginnt = { 0, 0 }, 0
  for runde = 1, 3 do
    s.druck("b", 3, 20); s.bis(function() return s.x("MODUS") == 3 and s.x("RUHT") == 1 and s.x("PHASE") == 0 end, 400); s.warte(20); p.gleich("Runde " .. runde .. ": es beginnt", s.x("DRAN"), beginnt)
    if h.lu and runde == 1 then h.lu.schwarz = 0 end
    local n, letzter, falsch = 0, 9, 0
    while s.x("ERGEBNIS") == 0 and n < 60 do
      local dran = s.x("DRAN"); local gut
      if dran == letzter then falsch = falsch + 1 end
      if pads and n == 1 and runde == 1 then s.pad2 = dran == 0; s.druck("b", 14, 10); s.pad2 = false; p.gleich("das falsche Pad tut nichts", s.x("PHASE"), 0) end
      s.pad2 = pads and dran == 1
      for _, t in ipairs(ziele) do if h.stoff(t[1], t[2], t[3]) > 0 and s.auf(t[1], t[2], t[3]) then gut = true; break end end
      if n == 1 and runde == 1 then s.foto("3_zug2") end
      if not gut then p.gleich("noch ein Ziel da", 0, 1); break end
      s.druck("b", 4, 4); s.pad2 = false; n = n + 1; letzter = dran; if runde == 1 and n < 4 then s.warte(30); s.foto("4_wirkt" .. n) end
      s.bis(function() return s.x("PHASE") ~= 0 or s.x("ERGEBNIS") ~= 0 or s.x("DRAN") ~= dran end, 60); s.bis(function() return s.x("PHASE") ~= 1 or s.x("ERGEBNIS") ~= 0 end, 1500); if s.x("PHASE") == 2 then break end s.warte(4)
    end
    s.warte(50); s.foto("5_sturz" .. runde); s.bis(function() return s.x("ERGEBNIS") ~= 0 end, 2000)
    p.gleich("jeder Zug wechselt", falsch, 0); p.gleich("wer es umwirft, gewinnt", s.x("SIEGER"), letzter); p.sag(string.format("Runde %d: %d Zuege, Sieger %d, gefallen %d %%", runde, n, s.x("SIEGER") + 1, s.x("GEFALLEN")))
    gewonnen[s.x("SIEGER") + 1] = gewonnen[s.x("SIEGER") + 1] + 1; beginnt = 1 - beginnt; s.warte(500); s.foto("6_stand" .. runde)
    p.gleich("Stand", p.u16("runden", 0) .. ":" .. p.u16("runden", 1), gewonnen[1] .. ":" .. gewonnen[2]); if gewonnen[1] == 2 or gewonnen[2] == 2 then break end
    s.druck("b", 3, 90)
  end
  p.gleich("Partie zaehlt", p.u16("siege", 0) + p.u16("siege", 1), 1); if os.getenv("BL_LUECKE") then p.gleich("schwarze Bilder", h.luecke_bericht().schwarz, 0) end
end)
