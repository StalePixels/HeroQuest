-- Screens that are the same in each run, for screens.py: the pixels of two builds must be equal.
return function(h)
    local function shot(n) h.wait(6) h.screen(n) h.snap(n) end
    local function down(n) for _ = 1, n do h.key("k") h.till("menu") end end
    h.till("menu", 4000) shot("01_menu")
    h.put("heroes+9", 232) h.put("heroes+10", 3)
    down(1) h.key("space") h.till("menu") shot("02_shop")
    h.key("space") h.till("menu") down(2) h.key("space") h.till("menu") shot("03_bought") down(10) h.key("space") h.till("menu") down(4) h.key("space") h.till("menu")
    down(2) h.key("space") h.till("menu") shot("04_heroes") h.key("space") h.till("menu") h.key("space") h.till("menu") shot("05_name")
    h.key("z") h.till("menu") h.key("space") h.till("menu") down(4) h.key("space") h.till("menu")
    down(3) h.key("space") h.till("menu") shot("06_controls") h.key("3") h.wait(20) shot("07_plain") h.key("3") h.wait(20) h.key("0") h.till("menu")
    h.key("space") h.till("menu") shot("08_spells") h.key("space") h.till("menu") h.key("x") h.key("space") h.till("menu") h.wait(10) shot("09_quests")
    for _ = 1, 10 do h.key("k", 3) end
    h.key("space") h.till("fire") shot("10_briefing") h.key("space") h.till("dice") h.key("space") h.till("turn")
    -- the rooms of quest 11, with the map between them
    h.put("heroes+13", 31) h.put("heroes+14", 127) h.put("heroes+15", 143) h.put("heroes+16", 127) h.put("heroes+17", 4) h.put("heroes+19", 3)
    local n = 0
    for room = 1, 42 do
        for c = 0, 493 do
            if h.mem:read_u8(0x2000 + c) & 63 == room and h.mem:read_u8(0x2400 + c) == 0 then
                h.put("heroes+1", c % 26) h.put("heroes+2", c // 26) h.put("moves", 9)
                h.icon(31, 20) h.till("map") if room % 14 == 0 then shot("20_map" .. room) end h.key("space") h.till("turn")
                h.put("point_x", 100) h.wait(4) h.screen(string.format("30_room%02d", room))
                n = n + 1
                break
            end
        end
    end
    h.snap("30_room")
    h.icon(27, 18) h.till("things") shot("40_things") h.icon(17, 18) h.till("turn")
    h.put("acts", 0) h.icon(29, 17) h.till("map") shot("41_attack") h.icon(24, 21) h.till("turn")
    h.put("acts", 0) h.icon(27, 20) h.till("yes") shot("42_search")
    h.check("screens of rooms", n > 20, true)
end
