-- A probe that sets up a scene. NINJA_STAGE has steps, with semicolons between them. T is in seconds:
--   0 level N            the game starts with level N
--   T room N             the ninja comes in to room N, as after a lost life
--   T at X Y             he stands at x, y of the ground
--   T poke NAME+OFFSET VALUE     a byte of a variable, by its name in the link map
--   T block ADDRESS VALUE        a byte of the level's block
--   T print NAME+OFFSET COUNT    some bytes of a variable, to the log
--   T down KEY    T up KEY       a key of the keyboard
--   T sixty              60 Hz from now on. The game looks once, at its start
--   T log SECONDS        a line for each picture: `pictures_made`, room, ninja
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
local at, keys, steps = {}, {}, {}
for l in io.lines(os.getenv("NINJA_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
end
for _, p in pairs(m.ioport.ports) do for n, f in pairs(p.fields) do keys[n] = f end end
local function key(k, v)
    for n, f in pairs(keys) do
        if n:lower() == k:lower() or n:lower():match("^" .. k:lower() .. "%s") then f:set_value(v) end
    end
end
for s in os.getenv("NINJA_STAGE"):gmatch("[^;]+") do
    local w = {}
    for x in s:gmatch("%S+") do w[#w + 1] = x end
    if w[1] then steps[#steps + 1] = w end
end
table.sort(steps, function(a, b) return tonumber(a[1]) < tonumber(b[1]) end)
local function where(x)
    local n, o = x:match("^([%w_]+)%+?(%d*)$")
    return at[n] + (tonumber(o) or 0)
end
-- the block of the level, whatever is mapped: physical pages 48 on
local pinesy = ...
local function block(a) return pinesy.ram_read(0x40000 + 48 * 0x2000 + a - 0x5E00, 1):byte() end
local G = { entry = 5, room = 2, room_next = 4 }        -- offsets in state_t, as rules.h has them
local STARTS = { 0x997C, 0x96E9, 0x9954, 0x993A, 0x9860, 0x9C90 }
local logging, want = 0
STAGE = emu.add_machine_frame_notifier(function()
    local t = m.time:as_double()
    -- from the moment that the program is loaded, to its start
    if want and t > 7.5 and mem:read_u8(at.first_level) == 1 and mem:read_u8(at.playing) == 0
        and mem:read_u8(at.main) == 0xF3 then
        mem:write_u8(at.first_level, want)
        mem:write_u8(at.keep, 4)                    -- what he has after the level before
        for _, i in ipairs({ 0, 6, 16 }) do mem:write_u8(at.keep + 12 + i, 0xFF) end
        want = nil
    end
    while steps[1] and t >= tonumber(steps[1][1]) do
        local w = table.remove(steps, 1)
        local v = tonumber(w[3])
        if w[2] == "level" then want = v
        elseif w[2] == "room" then
            local s = STARTS[mem:read_u8(at.g)] + 2 * v
            local e = block(s) + 256 * block(s + 1) + 2
            mem:write_u8(at.g + G.room_next, v)
            mem:write_u16(at.g + G.entry, e)
            mem:write_u8(at.who + 12, 0x80)
            mem:write_u8(at.keep, 5)
        elseif w[2] == "at" then
            local x, y = v, tonumber(w[4])
            mem:write_u8(at.who + 2, x) mem:write_u8(at.who + 3, y)
            mem:write_u8(at.who + 4, ((x + y + 32) & 255) // 2 * 4 & 255) mem:write_u8(at.who + 5, ((x - y - 36) & 255) // 2)
        elseif w[2] == "poke" then mem:write_u8(where(w[3]), tonumber(w[4]))
        elseif w[2] == "block" then mem:write_u8(tonumber(w[3]) - 0x5E00, tonumber(w[4]))
        elseif w[2] == "print" then
            local o = {}
            for i = 0, tonumber(w[4]) - 1 do o[#o + 1] = string.format("%02x", mem:read_u8(where(w[3]) + i)) end
            print("harness: stage " .. w[1] .. " " .. w[3] .. " " .. table.concat(o, " "))
        elseif w[2] == "down" then key(w[3], 1)
        elseif w[2] == "up" then key(w[3], 0)
        elseif w[2] == "log" then logging = t + v
        elseif w[2] == "sixty" then
            local io_space = m.devices[":maincpu"].spaces["io"]
            io_space:write_u8(0x243B, 5)
            io_space:write_u8(0x253B, io_space:read_u8(0x253B) | 4)
        end
    end
    if t < logging then
        local n = mem:read_u16(at.pictures_made)
        print(string.format("harness: log %.3f %d room %d ninja %02x,%02x", t, n, mem:read_u8(at.g + G.room), mem:read_u8(at.who + 4), mem:read_u8(at.who + 5)))
    end
end)
