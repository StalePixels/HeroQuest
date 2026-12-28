-- The harness's probe. The file in HQ_STEPS returns a function that gets the table h:
--   h.wait(n)          n frames
--   h.key(k, n)        holds a key (z x o k space, or 0 to 3) for n frames
--   h.get(v), h.put(v, n)    the byte of a variable of main memory, by its name in the link map, or NAME+OFFSET
--   h.ram(page, at, n) bytes of a page
--   h.poke(page, at, v) writes one
--   h.till(what, n)    waits until the program waits for that: menu turn dice yes map things fire
--   h.point(x, y)      puts the pointer there, as the original counts
--   h.click(x, y)      the same, and fire
--   h.screen(name)     saves the pixels of Layer 2, for screens.py
--   h.snap(name), h.log(text), h.check(name, is, wanted)
local pinesy = ...
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
local at = {}
for l in io.lines(os.getenv("HQ_MAP")) do
    local n, a = l:match("^_?([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
end
local h = { at = at, m = m, mem = mem }
local function address(v)
    local n, o = v:match("^([%w_]+)%+?(%d*)$")
    return assert(at[n], v .. " is not in the map") + (tonumber(o) or 0)
end
function h.get(v) return mem:read_u8(address(v)) end
function h.get2(v) return h.get(v) | mem:read_u8(address(v) + 1) << 8 end
function h.put(v, n) mem:write_u8(address(v), n) end
function h.ram(page, a, n) return pinesy.ram_read(0x40000 + page * 0x2000 + a, n) end
function h.wait(n) for _ = 1, n or 1 do coroutine.yield() end end
local keys = { space = { 7, 1 }, z = { 0, 2 }, x = { 0, 4 }, o = { 5, 2 }, k = { 6, 4 },
    ["0"] = { 4, 1 }, ["1"] = { 3, 1 }, ["2"] = { 3, 2 }, ["3"] = { 3, 4 } }
local function field(k)
    for _, f in pairs(m.ioport.ports[":LINE" .. keys[k][1]].fields) do
        if f.mask == keys[k][2] then return f end
    end
    error("no key " .. k)
end
function h.down(k) field(k):set_value(1) end
function h.up(k) field(k):clear_value() end
function h.key(k, n) h.down(k) h.wait(n or 4) h.up(k) h.wait(12) end
local kinds = { menu = 1, turn = 2, dice = 3, yes = 4, map = 5, things = 6, fire = 7 }
function h.till(what, n)
    for _ = 1, n or 1500 do
        if h.get("waits") == kinds[what] then h.wait(2) return end
        h.wait()
    end
    error("no " .. what .. ": waits is " .. h.get("waits"))
end
function h.point(x, y) h.put("point_x", x) h.put("point_x+1", 0) h.put("point_y", y) h.put("point_y+1", 0) h.wait(2) end
function h.click(x, y) h.point(x, y) h.key("space", 4) end
-- the middle of a character, as the lists of icons count them
function h.icon(x, y) h.click(12 + 8 * x + 4, 2 + 8 * y + 4) end
function h.snap(name) print("harness: picture " .. name) m.screens:at(1):snapshot(name .. ".png") end
-- Layer 2 as it shows, for screens.py: build/screens/BUILD/name.bin
function h.screen(name)
    local dir = os.getenv("HQ_GAME") .. "/build/screens/" .. os.getenv("HQ_BUILD"):gsub("/", "_")
    os.execute("mkdir -p " .. dir)
    local page = h.get("blit_c__shown_page")
    local f = assert(io.open(dir .. "/" .. name .. ".bin", "wb"))
    for p = page, page + 5 do f:write(h.ram(p, 0, 8192)) end
    f:close()
end
function h.log(t) print("harness: " .. t) end
function h.check(name, is, wanted)
    print(string.format("harness: expect %s: %s is %s: %s", name, tostring(is), tostring(wanted), is == wanted and "MATCH" or "DIFFERENT"))
end
local steps = assert(loadfile(os.getenv("HQ_STEPS")))()
local run = coroutine.create(function()
    while m.time:as_double() < 9 do coroutine.yield() end
    steps(h)
    m:exit()
end)
hq_notifier = emu.add_machine_frame_notifier(function()
    if coroutine.status(run) == "dead" then return end
    local ok, e = coroutine.resume(run)
    if not ok then print("harness: expect steps: " .. e .. ": DIFFERENT") m:exit() end
end)
