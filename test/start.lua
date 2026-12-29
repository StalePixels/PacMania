-- Checks the start-up, then ends the run. The first load of the game, in
-- load_group, comes right after it: Layer 2 then still has the loading screen,
-- and is saved for test/start.py.
local pinesy = ...
local at
for l in io.lines(os.getenv("PACMANIA_MAP")) do at = at or l:match("^_load_group%s+= %$(%x+)") end
at = tonumber(at, 16)
local seen, finish
start_tap = manager.machine.devices[":maincpu"].spaces["program"]:install_read_tap(at, at, "start", function()
  if manager.machine.time:as_double() > 7.5 then seen = true end
end)
start_sub = emu.add_machine_frame_notifier(function()
  local t = manager.machine.time:as_double()
  if finish then if t > finish then manager.machine:exit() end
  elseif seen then
    print(string.format("harness: expect the start-up is over at %.2f MATCH", t))
    pinesy.layer2("start")
    finish = t + 0.2
  end
end)
