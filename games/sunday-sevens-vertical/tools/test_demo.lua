-- Lets the computer play a demonstration match and takes a screenshot every 500 frames (run with -rol).
local frame = 0
keep = emu.add_machine_frame_notifier(function()
    frame = frame + 1
    if frame > 1000 and frame % 500 == 0 then for _, s in pairs(manager.machine.screens) do s:snapshot() end end
    if frame >= 6500 then manager.machine:exit() end
end)
