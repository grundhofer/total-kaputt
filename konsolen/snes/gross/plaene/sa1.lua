-- Zusatz zum Pruefstand: Laufzeit von SA-1-Funktionen (SA-1-Takte) und Lesen im BW-RAM.
-- local q = dofile(... "/sa1.lua")(p)
return function(p)
  local q = { liste = {} }
  local SA1, MD = emu.cpuType.sa1, emu.memType.snesDebug
  function q.v16(n, i) return emu.read16(p.adresse(n) + 0x400000 + 2 * (i or 0), MD) end
  function q.bw(a, n) local t = {}; for i = 0, n - 1 do t[#t + 1] = string.char(emu.read(0x400000 + a + i, MD)) end return table.concat(t) end
  function q.miss(name)
    local m = { name = name, n = 0, summe = 0, max = 0, wo = 0, werte = {} }; q.liste[#q.liste + 1] = m
    local offen, bekannt, neu = {}, {}, {}
    emu.addMemoryCallback(function()
      local sp = emu.getCpuState(SA1)["cpu.sp"]
      local r = emu.read16(0x3000 + sp + 1, MD) | emu.read(0x3000 + sp + 3, MD) << 16
      r = r & 0xff0000 | (r + 1) & 0xffff
      if bekannt[r] then offen[#offen + 1] = { r, sp + 3, emu.getMasterClock() }
      elseif bekannt[r] == nil then bekannt[r] = false; neu[#neu + 1] = r end
    end, emu.callbackType.exec, p.adresse(name), p.adresse(name), SA1, emu.memType.sa1Memory)
    function m.anmelden()
      for _, r in ipairs(neu) do
        bekannt[r] = true
        emu.addMemoryCallback(function()
          local o = offen[#offen]
          if o and o[1] == r and emu.getCpuState(SA1)["cpu.sp"] == o[2] then
            offen[#offen] = nil
            local d = (emu.getMasterClock() - o[3]) // 2
            m.n = m.n + 1; m.summe = m.summe + d; if d > m.max then m.max = d; m.wo = p.bild() end
            m.werte[p.bild()] = (m.werte[p.bild()] or 0) + d
          end
        end, emu.callbackType.exec, r, r, SA1, emu.memType.sa1Memory)
      end
      neu = {}
    end
    return m
  end
  emu.addEventCallback(function() for _, m in ipairs(q.liste) do m.anmelden() end end, emu.eventType.endFrame)
  -- ganzer Takt: Eintritt bedienen .. Rueckkehr aus dem letzten nachschlagen, ohne Warten auf den S-CPU
  q.takte = {}
  local t0
  emu.addMemoryCallback(function() local t = emu.getMasterClock(); if t0 then q.takte[#q.takte + 1] = { p.bild(), (q.fertig - t0) // 2, (t - t0) // 2 } end t0 = t end, emu.callbackType.write, 0x400000 + p.adresse("takt"), 0x400000 + p.adresse("takt"), SA1, emu.memType.sa1Memory)
  emu.addMemoryCallback(function() q.fertig = emu.getMasterClock() end, emu.callbackType.write, 0x3702, 0x3702, SA1, emu.memType.sa1Memory)
  emu.addMemoryCallback(function() q.fertig = emu.getMasterClock() end, emu.callbackType.write, 0x0702, 0x0702, SA1, emu.memType.sa1Memory)
  -- Hauptschleife des S-CPU einschliesslich der IRQ, die in sie faellt
  q.haupt = {}
  local h0, spur = nil, p.adresse("spur") & 0x1ffff
  emu.addMemoryCallback(function(a, v) if v == 1 then h0 = emu.getMasterClock() elseif h0 then q.haupt[#q.haupt + 1] = { p.bild(), emu.getMasterClock() - h0 }; h0 = nil end end, emu.callbackType.write, spur, spur, emu.cpuType.snes, emu.memType.snesWorkRam)
  function q.bericht()
    do local n, s, mx, wo = 0, 0, 0, 0; for _, t in ipairs(q.haupt) do n = n + 1; s = s + t[2]; if t[2] > mx then mx, wo = t[2], t[1] end end
      if n > 0 then p.sag(string.format("S-CPU Hauptschleife: %d, mittel %d (%.0f%%), max %d (%.0f%% eines Bildes) Bild %d, Ueberlaeufe %d", n, s // n, s / n / 3573.68, mx, mx / 3573.68, wo, p.u16("haupt_fehlt"))) end end
    local h, n, mx, wo, s, ueber = {}, 0, 0, 0, 0, 0
    for _, t in ipairs(q.takte) do n = n + 1; s = s + t[2]; if t[2] > mx then mx, wo = t[2], t[1] end if t[2] > 357368 then ueber = ueber + 1 end end
    if n > 0 then p.sag(string.format("ganzer Takt: %d, mittel %d, max %d (%.0f%%) Bild %d, ueber 2 Bilder: %d", n, s // n, mx, mx / 3573.68, wo, ueber)) end
    local z = "Takt% je Bild:"; for i, t in ipairs(q.takte) do z = z .. string.format(" %d:%d", t[1], t[2] // 3573) end p.sag(z)
    p.sag(string.format("%-14s %7s %9s %9s %7s %6s", "SA-1-Takte", "Aufrufe", "mittel", "max", "% Takt", "Bild"))
    for _, m in ipairs(q.liste) do
      if m.n > 0 then p.sag(string.format("%-14s %7d %9d %9d %6.1f%% %6d", m.name, m.n, m.summe // m.n, m.max, 100 * m.max / 357368, m.wo))
      else p.sag(m.name .. ": keine Messung") end
    end
  end
  return q
end
