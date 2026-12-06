-- Smoke test of Sunday Sevens V in MAME (run with -rol): title, kick-off, running up the pitch, shot.
local fields = manager.machine.ioport.ports[":ctrl1:mdpad:PAD"].fields
local function hold(name, on) fields["P1 " .. name]:set_value(on and 1 or 0) end
local function snap() for _, s in pairs(manager.machine.screens) do s:snapshot() end end
local frame = 0
keep = emu.add_machine_frame_notifier(function()
    frame = frame + 1
    if frame == 100 then snap() end                        -- title
    if frame == 110 then hold("Right", true) end            -- change team 1
    if frame == 114 then hold("Right", false) end
    if frame == 130 then snap(); hold("Start", true) end
    if frame == 136 then hold("Start", false) end
    if frame == 160 then snap() end                        -- kick off banner
    if frame == 230 then snap(); hold("Up", true) end       -- running up the screen
    if frame == 330 then snap() end
    if frame == 340 then hold("Right", true) end
    if frame == 380 then hold("Right", false); hold("A", true) end
    if frame == 400 then hold("A", false); hold("Up", false) end
    if frame == 430 then snap() end
    if frame == 450 then manager.machine:exit() end
end)
