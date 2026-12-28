-- Walks a hero through all the rooms of some quests, for a picture of each. HQ_ROOMS is a list of quests.
return function(h)
    local function begin(quest)
        h.till("menu", 4000)
        h.key("space") h.till("menu") h.key("space") h.till("menu") h.key("x") h.key("space") h.till("menu") h.wait(10)
        for _ = 2, quest do h.key("k", 3) end
        h.key("space") h.till("fire") h.key("space") h.till("dice") h.key("space") h.till("turn")
    end
    local quest = tonumber(os.getenv("HQ_ROOMS") or "11")
    begin(quest)
    local done = {}
    for room = 21, 42 do
        for c = 0, 493 do
            if h.mem:read_u8(0x2000 + c) & 63 == room and h.mem:read_u8(0x2400 + c) == 0 and not done[room] then
                done[room] = true
                h.put("heroes+1", c % 26) h.put("heroes+2", c // 26)
                h.icon(31, 20) h.till("map") h.wait(3) h.key("space") h.till("turn") h.wait(4)
                h.snap("q" .. quest .. "_r" .. room)
            end
        end
    end
end
