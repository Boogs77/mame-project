-- Scripted test of Sunday Sevens in MAME. Run with:
--   mame genesis -cart release/sundaysevens.bin -autoboot_script tools/test_match.lua
-- SS_MODE=demo lets the computer play a whole match; otherwise pad 1 plays.
-- RAM addresses come from out/symbol.txt (SS_STATE = gameState, SS_SCORE, SS_BALL, SS_CONTROLLED, SS_MEN, SS_HALF, SS_HOLDER).
local function addr(name) return tonumber(os.getenv(name), 16) % 0x1000000 end
local STATE, SCORE, BALL = addr("SS_STATE"), addr("SS_SCORE"), addr("SS_BALL")
local CONTROLLED, MEN, HALF = addr("SS_CONTROLLED"), addr("SS_MEN"), addr("SS_HALF")
local HOLDER = addr("SS_HOLDER")
local demo = os.getenv("SS_MODE") == "demo"
local mem = manager.machine.devices[":maincpu"].spaces["program"]
local fields = manager.machine.ioport.ports[":ctrl1:mdpad:PAD"].fields
local function hold(name, on) fields["P1 " .. name]:set_value(on and 1 or 0) end
local function bx() return mem:read_i32(BALL) // 256 end
local function by() return mem:read_i32(BALL + 4) // 256 end
local function man()
    local c = mem:read_i16(CONTROLLED)
    if c < 0 then return nil end
    return mem:read_i32(MEN + c * 24) // 256, mem:read_i32(MEN + c * 24 + 4) // 256, c
end

local function snap() for _, screen in pairs(manager.machine.screens) do screen:snapshot() end end
local frame, last, counts = 0, "", {}
local function report(what)
    local x, y, c = man()
    local h = mem:read_i16(HOLDER)
    print(string.format("f%d %s state=%d half=%d score=%d-%d ball=%d,%d man=%s %s,%s holder=%d", frame, what,
        mem:read_u32(STATE), mem:read_u8(HALF), mem:read_u8(SCORE), mem:read_u8(SCORE + 1),
        bx(), by(), tostring(c), tostring(x), tostring(y), h))
end

keep = emu.add_machine_frame_notifier(function()
    frame = frame + 1
    local state = mem:read_u32(STATE)
    local key = state .. ":" .. mem:read_u8(SCORE) .. mem:read_u8(SCORE + 1)
    if demo then
        if key ~= last then report("change"); print(string.format("   keepers %d,%d  %d,%d", mem:read_i32(MEN)//256, mem:read_i32(MEN+4)//256, mem:read_i32(MEN+168)//256, mem:read_i32(MEN+172)//256)); last = key; counts[state] = (counts[state] or 0) + 1 end
        if frame % 900 == 0 then snap() end
        if frame == 19000 then
            for s, n in pairs(counts) do print("state " .. s .. " entered " .. n) end
            manager.machine:exit()
        end
        return
    end
    if frame == 120 then snap() end            -- title
    if frame == 130 then hold("Start", true) end
    if frame == 136 then hold("Start", false) end
    if frame == 215 then report("kick off"); hold("Up", true) end        -- run with the ball
    if frame >= 216 and frame <= 300 and frame % 3 == 0 then snap() end
    if frame >= 216 and frame <= 300 and frame % 12 == 0 then report("dribble") end
    if frame == 301 then hold("Right", true) end
    if frame == 325 then hold("Up", false) end
    if frame == 345 then report("turned"); hold("A", true) end           -- tap: pass
    if frame == 349 then hold("A", false) end
    if frame == 365 then report("after tap"); hold("Right", false); hold("Up", true) end
    if frame == 480 then report("later"); hold("A", true) end            -- shot or slide
    if frame == 500 then hold("A", false) end
    if frame == 520 then report("after hold"); snap() end
    if frame == 560 then hold("Up", false); hold("Start", true) end
    if frame == 566 then hold("Start", false) end
    if frame == 600 then report("paused"); snap(); manager.machine:exit() end
end)
