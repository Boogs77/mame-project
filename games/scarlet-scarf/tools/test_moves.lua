-- Scarlet Scarf movement tests with scripted pad input. Build first, then, from the MAME folder:
--   mame genesis -cart <game>/out/rom.bin -skip_gameinfo -video none -sound none -nothrottle
--        -seconds_to_run 600 -window -cfg_directory <tmp> -nvram_directory <tmp>
--        -autoboot_delay 0 -autoboot_script <game>/tools/test_moves.lua
local here = debug.getinfo(1, "S").source:match("^@(.*)[/\\]")
local sym = {}
for line in io.lines(here .. "/../out/symbol.txt") do
  local a, n = line:match("^e0(ff%x+) %a (%a+)$")
  if a then sym[n] = tonumber(a, 16) end
end
local mem = manager.machine.devices[":maincpu"].spaces["program"]
local pad = manager.machine.ioport.ports[":ctrl1:mdpad:PAD"]
local names = {up="P1 Up", down="P1 Down", left="P1 Left", right="P1 Right", a="P1 A", b="P1 B", c="P1 C", start="P1 Start"}
local function hold(...)
  local on = {}
  for _, k in ipairs({...}) do on[k] = true end
  for k, n in pairs(names) do pad.fields[n]:set_value(on[k] and 1 or 0) end
end
local S = {"TITLE","STAND","RUN","STEP","LEAP","JUMPUP","HANG","CLIMB","CLIMBDOWN","LAND","FALL","DEAD","WON","START","ONESTEP","STOP","TURN","RUNTURN","PREP","HARDLAND","CATCH","DUCK","CROUCH","CRAWL","RISE"}
local function st() return S[mem:read_u32(sym.state) + 1] end
local function x() return mem:read_i32(sym.heroX) / 256 end
local function face() return mem:read_i16(sym.facing) end
local function row() return mem:read_i16(sym.row) end
local function hp() return mem:read_u16(sym.health) end
local function wait(n) for _ = 1, n or 1 do coroutine.yield() end end
local function press(n, ...) hold(...) wait(n) end
local function idle(n) hold() wait(n) end
local function settle() hold() for _ = 1, 200 do if st() == "STAND" then break end wait() end wait(4) end
local FLOOR = {80, 144, 208}
local function put(px, r, f, state)
  hold()
  mem:write_i32(sym.heroX, math.floor(px * 256)) mem:write_i32(sym.heroY, FLOOR[r + 1] * 256)
  mem:write_i16(sym.row, r) mem:write_i16(sym.facing, f) mem:write_i32(sym.speed, 0)
  mem:write_i32(sym.heroVX, 0) mem:write_i32(sym.heroVY, 0) mem:write_u16(sym.health, 3)
  mem:write_u32(sym.state, state or 1) mem:write_u16(sym.stateTime, 0)
  wait(3)
end
local fails = 0
local function check(label, ok, detail)
  if not ok then fails = fails + 1 end
  print(string.format("%s %-34s %s", ok and "ok  " or "FAIL", label, detail or ""))
end
-- run a move while recording the states it goes through
local function trace(frames, ...)
  hold(...) local seen, last = {}, nil
  for _ = 1, frames do wait() if st() ~= last then last = st() seen[#seen + 1] = last end end
  return table.concat(seen, ">")
end

local function tests()
  wait(120) press(6, "start") idle(30)
  check("game starts standing", st() == "STAND", st() .. " x=" .. x())

  put(40, 2, 1) local x0 = x()
  local path = trace(3, "right") .. "|" .. trace(60)
  check("tap: a single step", st() == "STAND" and x() - x0 > 12 and x() - x0 < 22, string.format("%.1f px  %s", x() - x0, path))

  put(40, 2, 1) x0 = x() hold("right") local n = 0
  while st() ~= "RUN" and n < 100 do wait() n = n + 1 end
  check("hold: wind-up then run", n >= 24 and n <= 28, string.format("%d frames, %.1f px", n, x() - x0))
  wait(20) local x1 = x() local p = trace(60)
  check("release: skid", st() == "STAND" and x() - x1 > 12 and x() - x1 < 24, string.format("%.1f px  %s", x() - x1, p))

  put(120, 2, 1) x0 = x() p = trace(2, "left") .. "|" .. trace(40)
  check("tap back: turn on the spot", face() == -1 and x() == x0 and st() == "STAND", p)

  put(60, 2, 1) press(50, "right") x1 = x() p = trace(70, "left")
  check("reverse while running", face() == -1 and st() == "RUN" and p:match("RUNTURN>START>RUN") ~= nil,
        string.format("%s  overshoot then x=%.1f from %.1f", p, x(), x1))
  settle()

  put(40, 2, 1) x0 = x() p = trace(1, "a") .. "|" .. trace(80)
  local standing = x() - x0
  check("standing leap", st() == "STAND" and standing > 56 and standing < 66, string.format("%.1f px  %s", standing, p))

  put(40, 2, 1) press(40, "right") x0 = x() hold("right", "a") wait(2) hold() local n2 = 0
  while st() == "LEAP" and n2 < 90 do wait() n2 = n2 + 1 end
  local running = x() - x0
  check("running leap", running > 92 and running < 106, string.format("%.1f px, then %s", running, st()))
  settle()

  put(40, 2, 1) press(40, "right") press(2, "right", "a") p = trace(60, "right")
  check("leap and keep running", p:match("LEAP>RUN") ~= nil, p)
  settle()

  put(100, 0, 1, 10) p = trace(100)
  check("two floors: lose one health", hp() == 2 and row() == 2 and st() == "STAND", p .. " health=" .. hp())
  put(100, 1, 1, 10) p = trace(60)
  check("one floor: unhurt", hp() == 3 and row() == 2 and st() == "STAND", p)
  put(100, 0, 1, 10) mem:write_u16(sym.health, 1) p = trace(60)
  check("two floors on last point: fatal", st() == "DEAD", p)
  press(3, "a") idle(10)
  check("A restarts without leaping", st() == "STAND" and hp() == 3, st())

  put(470, 2, 1) press(200, "b", "right")
  check("careful step stops at the edge", x() > 500 and x() < 512 and st() == "STEP", string.format("x=%.1f", x()))

  put(40, 2, 1) press(2, "right") p = trace(60, "right", "up")
  check("up just after sideways still jumps", p:match("JUMPUP") ~= nil, p)
  settle()

  -- the three-column gap of screen 5: from 1376 to 1472
  put(1300, 1, 1) press(36, "right") while x() < 1358 do wait() end press(2, "right", "a")
  p = trace(80)
  check("wide gap without B: not crossed", st() == "DEAD" or row() == 2, p)
  put(1300, 1, 1) press(36, "right") while x() < 1358 do wait() end press(2, "right", "a")
  p = trace(80, "b")
  check("B in the air: catch the ledge", st() == "HANG" and math.abs(x() - 1464) < 1 and hp() == 3, p .. string.format(" x=%.1f", x()))
  p = trace(80, "up") hold() wait(4)
  check("climb up from a caught ledge", st() == "STAND" and row() == 1 and x() > 1472, p .. string.format(" x=%.1f", x()))
  put(1098, 2, 1) p = trace(1, "a", "b") .. "|" .. trace(60, "b")
  check("catch a ledge one floor up", st() == "HANG" and math.abs(x() - 1112) < 1, p .. string.format(" x=%.1f", x()))
  press(12) press(2, "down") p = trace(60)
  check("let go of it again", st() == "STAND" and row() == 2 and hp() == 3, p)

  -- crouching, and the low slab of screen 1: from 224 to 288
  put(120, 2, 1) p = trace(40, "down")
  check("down: crouch", st() == "CROUCH" and x() == 120, p)
  p = trace(30)
  check("release: stand up", st() == "STAND", p)
  put(160, 2, 1) press(120, "right")
  p = trace(60, "right")
  check("running into the slab: stopped", p == "STAND" and x() == 216 and hp() == 3, p .. string.format(" x=%.1f", x()))
  put(330, 2, -1) press(120, "left") p = trace(60, "left")
  check("and from the other side", p == "STAND" and math.floor(x()) == 295, p .. string.format(" x=%.1f", x()))
  idle(30) put(190, 2, 1) press(2, "a") idle(60)
  check("leaping into the slab: stopped", x() > 205 and x() <= 217, st() .. string.format(" x=%.1f", x()))
  settle()
  put(200, 2, 1) press(20, "down") local kk = 0 while x() < 250 and kk < 300 do press(1, "down", "right") kk = kk + 1 end
  press(30)
  check("under the slab: stays low", st() == "CROUCH", st() .. string.format(" x=%.1f", x()))
  kk = 0 while st() ~= "STAND" and kk < 300 do press(1, "right") if x() > 297 then break end kk = kk + 1 end
  press(60)
  check("crawl out and stand", st() == "STAND" and x() > 296, st() .. string.format(" x=%.1f", x()))
  put(1128, 1, 1) p = trace(2, "down")
  check("down at an edge still lowers", st() == "CLIMBDOWN", p)
  settle()

  -- the whole level with pad input only
  hold() put(48, 2, 1)
  mem:write_u32(sym.state, 0) wait(3) press(4, "start") idle(20)
  local deaths = false
  local function walkTo(target)
    local k = 0
    while x() < target and k < 2000 and st() ~= "DEAD" do hold("b", "right") wait() k = k + 1 end
    settle()
  end
  local function leapAt(edge)
    local k = 0
    while k < 1500 and st() ~= "DEAD" do
      hold("right")
      if x() >= edge - 27 and (st() == "RUN" or st() == "START") then break end
      wait() k = k + 1
    end
    local from = x() hold("right", "a") wait(2) hold("right")
    while st() == "LEAP" do wait() hold() end
    settle()
    print(string.format("     leap at %d: from %.1f to %.1f row %d %s hp %d", edge, from, x(), row(), st(), hp()))
  end
  local function climbAt(boundary)
    walkTo(boundary - 22)
    hold("up") local k = 0
    while k < 150 and not (st() == "STAND" and k > 40) do wait() k = k + 1 end
    settle()
    print(string.format("     climb at %d: x %.1f row %d %s", boundary, x(), row(), st()))
  end
  local function leapAndCatch(edge)
    local k = 0
    while k < 1500 and st() ~= "DEAD" do
      hold("right")
      if x() >= edge - 114 and (st() == "RUN" or st() == "START") then break end
      wait() k = k + 1
    end
    local from = x() hold("right", "a") wait(2)
    k = 0 while k < 90 and st() ~= "HANG" and st() ~= "DEAD" do hold("b") wait() k = k + 1 end
    k = 0 while k < 100 and not (st() == "STAND" and k > 20) do hold("up") wait() k = k + 1 end
    settle()
    print(string.format("     leap and catch at %d: from %.1f to %.1f row %d %s hp %d", edge, from, x(), row(), st(), hp()))
  end
  local function runOff(edge)
    local k = 0
    while k < 1500 and st() ~= "FALL" and st() ~= "DEAD" do hold("right") wait() k = k + 1 end
    settle()
    print(string.format("     step off at %d: x %.1f row %d %s hp %d", edge, x(), row(), st(), hp()))
  end
  walkTo(210) kk = 0 while x() < 300 and kk < 600 do press(1, "down", "right") kk = kk + 1 end settle()
  print(string.format("     crawl through: x %.1f %s", x(), st()))
  leapAt(512) leapAt(736) climbAt(1120) leapAndCatch(1472) leapAt(1696) climbAt(2080) leapAt(2400)
  runOff(2688) leapAt(3008) leapAt(3360) runOff(3648)
  local k = 0
  while k < 1500 and st() ~= "WON" and st() ~= "DEAD" do hold("right") wait() k = k + 1 end
  check("level finished with pad input", st() == "WON" and hp() == 3, st() .. string.format(" x=%.1f hp=%d", x(), hp()))
  print("failures: " .. fails)
end

local co = coroutine.create(tests)
sub = emu.add_machine_frame_notifier(function()
  if coroutine.status(co) == "dead" then return end
  local ok, err = coroutine.resume(co)
  if not ok then print("script error: " .. tostring(err)) manager.machine:exit() end
  if coroutine.status(co) == "dead" then manager.machine:exit() end
end)
