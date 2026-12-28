-- Quest 1 to its end: each hero goes to the stairs and leaves, and the menu comes back.
return function(h)
    h.till("menu", 4000)
    h.key("space") h.till("menu") h.key("space") h.till("menu") h.key("x") h.key("space") h.till("menu") h.wait(10)
    h.key("space") h.till("fire") h.key("space") h.till("dice", 900)
    -- beside the stairs, and the arrow that leads to them
    local ways = { { 12, 10, 24, 20 }, { 11, 9, 24, 21 }, { 14, 9, 22, 20 }, { 12, 7, 22, 21 }, { 13, 7, 22, 21 }, { 11, 8, 24, 21 }, { 14, 8, 22, 20 }, { 13, 10, 24, 20 } }
    for n = 0, 3 do
        h.key("space") h.till("turn")
        local a = 26 * h.get("me")
        for _, w in ipairs(ways) do
            if h.get("heroes+" .. a) == 0 then break end
            h.put("heroes+" .. a + 1, w[1]) h.put("heroes+" .. a + 2, w[2]) h.put("moves", 9)
            h.icon(w[3], w[4]) h.wait(60)
        end
        h.check("hero " .. n .. " is out", h.get("alive_before+" .. n), 255)
        if n == 0 then h.snap("a_out") h.wait(250) h.snap("b_reward") end
        if n < 3 then h.till("dice", 2500) end
    end
    h.till("menu", 3000) h.wait(5) h.snap("c_menu")
    h.check("who is gone", h.get("gone"), 15)
    h.check("gold of the first", h.get2("heroes+9"), 100)
end
