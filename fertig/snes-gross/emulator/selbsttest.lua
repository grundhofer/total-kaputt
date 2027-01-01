-- Selbsttest fuer spielen.sh --pruefen: erster Start ohne Stand, in der Sprachfrage Englisch waehlen, vom Titel in Level 1, ein Hammerschlag, dann ueber Pause und Menue in den Schadensmodus, eine Ladung, zuenden. Die Knoepfe kommen nur an, wenn Mesen die Einstellungen gelesen hat (Anschluss 1 = Pad).
-- Gelesen wird der gemeinsame Speicher der beiden Prozessoren ab $3700 (siehe konsolen/snes/gross/spiel/austausch.h)
local plan = { { 480, 484, "start" }, { 740, 743, "b" }, { 800, 803, "b" }, { 900, 903, "b" }, { 1100, 1104, "b" },
  { 1220, 1224, "start" }, { 1270, 1273, "up" }, { 1290, 1293, "b" }, { 1420, 1423, "y" }, { 1480, 1483, "down" }, { 1500, 1503, "down" }, { 1530, 1533, "b" }, { 1660, 1663, "b" }, { 1860, 1863, "b" }, { 1920, 1950, "a" } }
local V = 200; for _, e in ipairs(plan) do e[1], e[2] = e[1] + V, e[2] + V end; table.insert(plan, { 120, 123, "down" }); table.insert(plan, { 150, 153, "b" })      -- V: so viel laenger dauert es bis zum Titel mit der Frage davor
local bild, englisch = 0; local function u(n) return emu.read16(0x3700 + n, emu.memType.snesDebug) end; local vorher, nachher, level, ladung
emu.addEventCallback(function() local t = { a=false, b=false, x=false, y=false, l=false, r=false, up=false, down=false, left=false, right=false, start=false, select=false }
  for _, e in ipairs(plan) do if bild >= e[1] and bild <= e[2] then t[e[3]] = true end end; emu.setInput(t, 0) end, emu.eventType.inputPolled)
emu.addEventCallback(function() bild = bild + 1
  if bild == 190 then englisch = emu.read16(0xff82, emu.memType.snesSaveRam) == 0x4702 and emu.read16(0xff86, emu.memType.snesSaveRam) & 1 == 1 end      -- der Stand liegt schon im Batteriespeicher, der erste kommt auf Platz 2 (haupt/ablauf.c, sichern)
  if bild == 1090 + V then vorher = u(58) end
  if bild == 1200 + V then nachher, level = u(58), u(38) end
  if bild == 1900 + V then ladung = u(36) end
  if bild == 2700 + V then local gut = englisch and level == 1 and vorher == 0 and nachher == 1 and u(50) == 4 and ladung == 1 and u(134) > 0
    local f = io.open(os.getenv("BL_ERGEBNIS"), "w"); f:write(string.format("Selbsttest %s: Sprachfrage %s; Level %d, Kosten vor dem Schlag %d, danach %d; Schadensmodus: %d Ladung, Schaden %d00 Euro\n", gut and "bestanden" or "FEHLGESCHLAGEN", englisch and "beantwortet und gemerkt" or "FEHLT ODER NICHT GEMERKT", level, vorher, nachher, ladung, u(134))); f:close(); emu.stop(gut and 0 or 1) end
end, emu.eventType.endFrame)
