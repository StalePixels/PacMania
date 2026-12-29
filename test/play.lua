-- Watches the program play. Reads its variables by name from the link map, and
-- prints a line of them every half second, with a picture at some times.
-- PACMANIA_KEYS: "T KEY SECONDS;..." with T from the first picture of the menu.
local pinesy = ...
local sym = {}
for l in io.lines(os.getenv("PACMANIA_MAP")) do
  local n, a, s = l:match("^_(%w+)%s+= %$(%x+) ; addr, %a+, [^,]*, [^,]*, ([^,]*),")
  if n then sym[n] = { tonumber(a, 16), s } end
end
local function off(n)
  local s = sym[n]; local b = s[2]:upper():match("BANK_(%d+)")
  if b then return 0x40000 + tonumber(b) * 0x4000 + (s[1] & 0x3FFF) end
  local a = s[1]
  return 0x40000 + (a < 0x8000 and 10 or a < 0xC000 and 4 or 0) * 0x2000 + (a & 0x3FFF)
end
local function get(n, at, len) return pinesy.ram_read(off(n) + (at or 0), len or 1) end
local function word(n, at) local b = get(n, at, 2); return b:byte(1) + 256 * b:byte(2) end
local keys, first, next_line, shot = {}, nil, 0, 0
for t, k, d in (os.getenv("PACMANIA_KEYS") or ""):gmatch("([%d%.]+) (%S+) ([%d%.]+)") do keys[#keys + 1] = { tonumber(t), k, tonumber(d) } end
-- PACMANIA_POKES: "T NAME OFFSET VALUE;..." writes a byte of a variable in main memory.
local pokes = {}
for t, n, o, v in (os.getenv("PACMANIA_POKES") or ""):gmatch("([%d%.]+) (%w+) (%d+) (%d+)") do pokes[#pokes + 1] = { tonumber(t), n, tonumber(o), tonumber(v) } end
local shots = {}
for t in (os.getenv("PACMANIA_SHOTS") or ""):gmatch("[%d%.]+") do shots[#shots + 1] = tonumber(t) end
local stop = tonumber(os.getenv("PACMANIA_SECONDS") or "8")
local field = {}
for _, p in pairs(manager.machine.ioport.ports) do for n, f in pairs(p.fields) do field[n:upper():match("^%S+")] = field[n:upper():match("^%S+")] or f end end
play_sub = emu.add_machine_frame_notifier(function()
  local m = manager.machine; local t = m.time:as_double()
  if t < 8 then return end
  if not first then if get("loud"):byte() == 0x80 then first = t; print(string.format("harness: the menu starts at %.2f", t)) end
    if t > 25 then print(string.format("harness: no menu, pc %04x", m.devices[":maincpu"].state["PC"].value)); m:exit() end
    return end
  local at = t - first
  for _, k in ipairs(keys) do local f = field[k[2]]; if f then
    if at >= k[1] and at < k[1] + k[3] then f:set_value(1); k.on = true elseif k.on then f:clear_value(); k.on = false end
  elseif not k.said then k.said = true; print("harness: no key " .. k[2]) end end
  for _, k in ipairs(pokes) do if not k.done and at >= k[1] then k.done = true
    m.devices[":maincpu"].spaces["program"]:write_u8(sym[k[2]][1] + k[3], k[4]) end end
  if at >= next_line then next_line = next_line + 0.5
    print(string.format("harness: %.1f pc %04x pictures %d late %d x %d y %d dir %d pills %d round %d lives %d score %d", at, m.devices[":maincpu"].state["PC"].value, word("pictures"), word("latepics"), word("g", 0), word("g", 2), get("g", 5):byte(), word("g", 27), get("g", 21):byte(), get("g", 41):byte(), word("g", 36) + 65536 * word("g", 38))) end
  if shots[shot + 1] and at >= shots[shot + 1] then shot = shot + 1; m.video:snapshot(); end
  if at > stop then m:exit() end
end)
