-- Plays the original from a list of steps. The file in HQ_STEPS returns a function
-- that gets the table h and runs as a coroutine:
--   h.wait(n)        n frames
--   h.key("Z", n)    holds a key for n frames, then lets it go for 4
--   h.snap(name)     saves the screen
--   h.till(f, n)     waits until f() is true, at most n frames
--   h.r(a), h.w(a, v), h.dump(name, a, n), h.log(text)
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
local OUT = os.getenv("HQ_OUT") .. "/"
local NAMES = { SPACE = "SPACE", ENTER = "ENTER" }
local fields = {}
for tag, port in pairs(m.ioport.ports) do
    for name, f in pairs(port.fields) do
        if tag:match("LINE%d") then
            local k = name:match("^(%S+)")
            fields[k] = fields[k] or f
        end
    end
end
local h = {}
function h.wait(n) for _ = 1, n or 1 do coroutine.yield() end end
function h.down(k) assert(fields[k], "no key " .. k):set_value(1) end
function h.up(k) fields[k]:clear_value() end
function h.key(k, n) h.down(k); h.wait(n or 6); h.up(k); h.wait(4) end
function h.r(a) return mem:read_u8(a) end
function h.rw(a) return mem:read_u8(a) | mem:read_u8(a + 1) << 8 end
function h.w(a, v) mem:write_u8(a, v) end
function h.log(t) print("HQ " .. t) end
function h.snap(name) m.screens[":screen"]:snapshot(name .. ".png") end
function h.dump(name, a, n)
    local f = assert(io.open(OUT .. name .. ".bin", "wb"))
    for i = a, a + n - 1 do f:write(string.char(mem:read_u8(i))) end
    f:close()
end
function h.till(f, n)
    for i = 1, n do if f() then return true end h.wait() end
    return false
end
local steps = assert(loadfile(os.getenv("HQ_STEPS")))()
local function menu() return h.r(0x5b00) == 0x21 and h.r(0x5b01) == 0x12 end
local co = coroutine.create(function()
    h.wait(5)
    if os.getenv("HQ_SAVED") == "1" then
        m:load("menu"); h.wait(3)
        assert(menu(), "the saved state is not the menu")
    else
        h.wait(145); h.key("ENTER", 8)
        assert(h.till(menu, 5000), "the original does not load")
        h.wait(50)
        m:save("menu")
        h.wait(5)
    end
    steps(h); m:exit()
end)
function h.fields() local t = {} for k in pairs(fields) do t[#t + 1] = k end return table.concat(t, " ") end
notifier = emu.add_machine_frame_notifier(function()
    if coroutine.status(co) == "dead" then return end
    local ok, e = coroutine.resume(co)
    if not ok then print("HQ ERROR " .. e); m:exit() end
end)
