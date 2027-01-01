-- Startet den Pruefplan. Fehler darin beenden Mesen sofort statt erst nach der Frist.
local ok, e = pcall(dofile, os.getenv("BL_PLAN"))
if not ok then
  print("[P] FEHLER im Pruefplan: " .. tostring(e))
  emu.stop(2)
end
