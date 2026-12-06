-- Smoke test of Tin Sparrows V in MAME (run with -rol). Screenshots: title, brief, play going screen-up and right, grenade.
local fields = manager.machine.ioport.ports[":ctrl1:mdpad:PAD"].fields
local function hold(name, on) fields["P1 " .. name]:set_value(on and 1 or 0) end
local function snap() for _, s in pairs(manager.machine.screens) do s:snapshot() end end
local frame = 0
keep = emu.add_machine_frame_notifier(function()
    frame = frame + 1
    if frame == 100 then snap() end                       -- title
    if frame == 110 then hold("Start", true) end
    if frame == 116 then hold("Start", false) end
    if frame == 160 then snap() end                       -- brief
    if frame == 330 then snap(); hold("Up", true) end      -- play, then walk screen-up
    if frame == 420 then snap(); hold("Up", false); hold("Right", true); hold("A", true) end
    if frame == 480 then snap(); hold("Right", false); hold("A", false); hold("B", true) end
    if frame == 486 then hold("B", false) end
    if frame == 500 then snap() end
    if frame == 520 then manager.machine:exit() end
end)
