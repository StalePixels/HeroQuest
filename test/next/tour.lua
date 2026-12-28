-- Quest 2, with a picture of each kind of screen in play.
return function(h)
    local function begin(quest)
        h.till("menu", 4000)
        h.key("space") h.till("menu") h.key("space") h.till("menu") h.key("x") h.key("space") h.till("menu") h.wait(10)
        for _ = 2, quest do h.key("k") end
        h.key("space") h.till("fire") h.key("space") h.till("dice") h.key("space") h.till("turn")
    end
    begin(2) h.wait(10) h.snap("a_room")
    for i = 0, 4 do h.log(string.format("one %d alive %02x at %d,%d room %d figure %02x", i, h.get("heroes+" .. 26 * i), h.get("heroes+" .. 26 * i + 1), h.get("heroes+" .. 26 * i + 2), h.get("heroes+" .. 26 * i + 3), h.get("heroes+" .. 26 * i + 8))) end
    for i = 0, 5 do local t = {} for k = 0, 7 do t[#t + 1] = string.format("%02x", h.get("sprites+" .. 8 * i + k)) end h.log("own sprite " .. table.concat(t, " ")) end
    h.put("moves", 30)
    h.icon(24, 21) h.wait(8) h.snap("b_walking") h.till("turn") h.wait(4) h.snap("c_walked")
    h.log("hero at " .. h.get("heroes+1") .. "," .. h.get("heroes+2") .. " moves " .. h.get("moves"))
    h.icon(30, 20) h.till("map") h.wait(8) h.point(12 * 3 + 8 * 2 + 4, 12 + 8 * 12 + 4) h.wait(8) h.snap("d_map") h.key("space") h.till("turn")
    h.icon(27, 18) h.till("things") h.wait(8) h.snap("e_things") h.icon(17, 18) h.till("turn") h.wait(10)
    h.put("acts", 0) h.icon(27, 20) h.till("yes") h.wait(4) h.snap("f_search")
    h.icon(12, 14) h.wait(60) h.snap("g_found") h.till("turn", 900)
    h.put("acts", 0) h.put("moves", 8) h.icon(29, 17) h.till("map") h.wait(10) h.snap("h_attack") h.icon(24, 21) h.till("turn")
    h.icon(10, 20) h.till("dice", 400) h.snap("i_next")
end
