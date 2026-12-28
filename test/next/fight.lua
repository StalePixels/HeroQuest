-- Quest 1: a fight beside a goblin, then Morcar's turn with a monster that is awake.
return function(h)
    local mon = h.at.monsters
    local function hero(i, k) return "heroes+" .. 26 * i + k end
    h.till("menu", 4000)
    h.key("space") h.till("menu") h.key("space") h.till("menu") h.key("x") h.key("space") h.till("menu") h.wait(10)
    h.key("k") h.key("space") h.till("fire") h.key("space") h.till("dice") h.key("space") h.till("turn")
    -- monster 1 comes into the room, beside the Barbarian
    local function put(n, x, y)
        local a = 10 * n
        local ox, oy = h.get("monsters+" .. a + 1), h.get("monsters+" .. a + 2)
        h.mem:write_u8(0x2400 + 26 * oy + ox, 0)
        h.put("monsters+" .. a, 1) h.put("monsters+" .. a + 1, x) h.put("monsters+" .. a + 2, y) h.put("monsters+" .. a + 3, h.get(hero(0, 3)))
        h.mem:write_u8(0x2400 + 26 * y + x, n + 1)
    end
    put(1, 3, 12) put(2, 1, 13) put(3, 3, 13)
    h.icon(31, 20) h.till("map") h.wait(8) h.key("space") h.till("turn") h.wait(6) h.snap("a_room")
    h.icon(29, 17) h.till("map") h.wait(8)
    h.point(36 + 8 * 3 + 4, 12 + 8 * 12 + 4) h.wait(8) h.snap("b_target")

    h.key("space") h.wait(20) h.snap("c_line") h.wait(100) h.snap("d_fight") h.till("turn", 1200) h.snap("e_after")
    h.log("monster 1 is " .. h.get("monsters+10") .. ", acts " .. h.get("acts"))
    for i = 1, 4 do
        h.icon(10, 20)
        if i < 4 then h.till("dice", 900) h.key("space") h.till("turn", 900) end
    end
    h.wait(40) h.snap("f_morcar")
    for i = 1, 5 do h.wait(150) h.snap("g_morcar" .. i) end
    h.till("dice", 3000)
    for i = 0, 3 do h.log("hero " .. i .. " alive " .. h.get(hero(i, 0)) .. " body " .. h.get(hero(i, 6))) end
end
