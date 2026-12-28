-- From the start to the first turn, with a picture of each screen.
return function(h)
    -- the loading screen is there while the program reads the disk
    for _ = 1, 3000 do
        local s = h.ram(18 + 2, 0, 8192)
        local n = 0
        for i = 1, 8192, 64 do if s:byte(i) > 23 and s:byte(i) < 48 then n = n + 1 end end
        if n > 60 then break end
        h.wait(3)
    end
    h.wait(12) h.snap("title")
    h.till("menu", 4000) h.snap("menu")
    h.key("space") h.till("menu") h.snap("spells")
    h.key("space") h.till("menu") h.key("x") h.key("space") h.till("menu") h.snap("quests")
    h.key("space") h.till("fire") h.snap("briefing")
    h.key("space") h.till("dice") h.snap("dice")
    h.key("space") h.till("turn") h.wait(20) h.snap("room")
end
