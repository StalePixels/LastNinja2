-- A probe that plays level NINJA_LEVEL with keys by chance, and writes what the rules have
-- after each pass to NINJA_LOG. replay.c does the same passes again and compares.
-- Every record: 8 key rows, event, seed, then who, keep and g. First comes the block of the level.
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
local pinesy = ...
local at = {}
for l in io.lines(os.getenv("NINJA_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
end
local level = tonumber(os.getenv("NINJA_LEVEL"))
local SIZES = { who = 4 * 18, keep = 29, g = tonumber(os.getenv("NINJA_G")) }
math.randomseed(tonumber(os.getenv("NINJA_SEED") or "1"))
local lines = { [0] = ":LINE0", ":LINE1", ":LINE2", ":LINE3", ":LINE4", ":LINE5", ":LINE6", ":LINE7" }
local fields = {}
for tag, p in pairs(m.ioport.ports) do
    for n, f in pairs(p.fields) do fields[#fields + 1] = { tag, n, f } end
end
local names = { [3] = { "1", "2", "3", "4", "5" }, [4] = { "0", "9", "8", "7", "6" }, [5] = { "p" }, [7] = { "space" }, [0] = { "caps shift" }, [6] = { "enter" } }
local rows = { [0] = 0, 0, 0, 0, 0, 0, 0, 0 }
local function press(row, bit, v)
    local want = names[row][bit + 1]
    for _, f in ipairs(fields) do
        local n = f[2]:lower()
        if n == want or n:sub(1, #want + 1) == want .. " " then f[3]:set_value(v) end
    end
end
local held, hold = {}, 0
local function bytes(name)
    local o = {}
    for i = 0, SIZES[name] - 1 do o[#o + 1] = string.char(mem:read_u8(at[name] + i)) end
    return table.concat(o)
end
local log = io.open(os.getenv("NINJA_LOG"), "wb")
local started, last, down = false, nil, false
local function record()
    local o = {}
    for i = 0, 7 do o[#o + 1] = string.char(rows[i]) end
    o[#o + 1] = string.char(mem:read_u8(at.event), mem:read_u8(at.seed), mem:read_u8(at.seed + 1))
    log:write(table.concat(o), bytes("who"), bytes("keep"), bytes("g"))
end
RECORD = emu.add_machine_frame_notifier(function()
    local t = m.time:as_double()
    if t > 7.5 and mem:read_u8(at.playing) == 0 then
        if mem:read_u8(at.main) == 0xF3 and mem:read_u8(at.first_level) == 1 and level > 1 then
            mem:write_u8(at.first_level, level)
            mem:write_u8(at.keep, 4)
            for _, i in ipairs({ 0, 6, 16 }) do mem:write_u8(at.keep + 12 + i, 0xFF) end
        end
        if t > 13 then press(3, 4, (t * 5 % 2 < 1) and 1 or 0) end
        return
    end
    if t < 13 or mem:read_u8(at.main) ~= 0xF3 or mem:read_u8(at.playing) ~= level then return end
    local n = mem:read_u16(at.passes_made)
    if n == last then return end
    if not started then
        press(3, 4, 0)
        started = true
        for i = 0, 4 do log:write(pinesy.ram_read(0x40000 + (48 + i) * 0x2000, 0x2000)) end
        record()
    else
        record()
    end
    last = n
    -- the keys for the next pass
    hold = hold - 1
    if hold <= 0 then
        for _, k in ipairs(held) do press(k[1], k[2], 0) rows[k[1]] = 0 end
        held = {}
        hold = math.random(1, 14)
        local q = math.random(0, 9)
        local way = ({ { 0 }, { 1 }, { 2 }, { 3 }, { 0, 2 }, { 1, 2 }, { 0, 3 }, { 1, 3 } })[math.random(1, 8)]
        if q < 7 then
            for _, b in ipairs(way) do held[#held + 1] = { 3, b } end
            if q > 4 then held[#held + 1] = { 3, 4 } end
        elseif q == 7 then held = { { 5, 0 } }
        elseif q == 8 then held = { { math.random(0, 1) == 0 and 7 or 6, 0 } } hold = 1 end
        for _, k in ipairs(held) do press(k[1], k[2], 1) rows[k[1]] = rows[k[1]] | 1 << k[2] end
    end
end)
STOP = emu.add_machine_stop_notifier(function() log:close() end)
