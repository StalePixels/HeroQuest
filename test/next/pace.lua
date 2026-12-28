-- How many frames a walk takes, and how many pictures come late. A cell is 48 frames in the original: 12 passes of 4.
return function(h)
    h.till("menu", 4000)
    h.key("space") h.till("menu") h.key("space") h.till("menu") h.key("x") h.key("space") h.till("menu") h.wait(10)
    for _ = 1, 10 do h.key("k", 3) end
    h.key("space") h.till("fire") h.key("space") h.till("dice") h.key("space") h.till("turn")
    -- the room with the most in it: 31 of quest 11
    for c = 0, 493 do
        if h.mem:read_u8(0x2000 + c) & 63 == 31 and h.mem:read_u8(0x2400 + c) == 0 then h.put("heroes+1", c % 26) h.put("heroes+2", c // 26) break end
    end
    h.icon(31, 20) h.till("map") h.wait(3) h.key("space") h.till("turn") h.wait(10)
    h.put("moves", 50) h.put("acts", 0)
    local x, y = h.get("heroes+1"), h.get("heroes+2")
    local late = h.get2("late")
    local function walk(ix, iy, n)
        h.point(12 + 8 * ix + 4, 2 + 8 * iy + 4)
        for _ = 1, n do
            h.down("space") h.wait(3) h.up("space")
            local t = 0
            while h.get("waits") == 2 and t < 30 do h.wait() t = t + 1 end
            t = 0
            while h.get("waits") ~= 2 do h.wait() t = t + 1 end
            h.log(string.format("step to %d,%d: %d frames, late %d", h.get("heroes+1"), h.get("heroes+2"), t, h.get2("late") - late))
            late = h.get2("late") h.wait(3)
        end
    end
    walk(24, 21, 3) walk(22, 21, 3)
    late = h.get2("late") h.wait(200) h.log("200 frames at rest: late " .. h.get2("late") - late)
    local t0 = h.get("ticks") h.wait(50) h.log("50 frames of the machine are " .. ((h.get("ticks") - t0) & 255) .. " ticks")
end
