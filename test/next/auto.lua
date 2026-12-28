-- Plays quests by itself: random clicks by a hero's turn, for HQ_TURNS turns of the quest HQ_QUEST. It looks for a
-- program that stops. Each hero starts most turns in another room, and gets body points before they run out.
return function(h)
    local quest, turns = tonumber(os.getenv("HQ_QUEST") or "1"), tonumber(os.getenv("HQ_TURNS") or "12")
    math.randomseed(quest * 7 + turns)
    local r = math.random
    h.till("menu", 4000)
    for i = 0, 3 do
        h.put("heroes+" .. 26 * i + 14, i == 3 and 1 or 127) h.put("heroes+" .. 26 * i + 15, i == 3 and 128 or 143)
    end
    h.key("space") h.till("menu") h.key("space") h.till("menu") h.key("x") h.key("space") h.till("menu") h.wait(10)
    for _ = 2, quest do h.key("k", 3) end
    h.key("space") h.till("fire") h.key("space")
    local done, last, steps, seen = 0, -1, 0, {}
    local names = { "menu", "turn", "dice", "yes", "map", "things", "fire" }
    local idle = 0
    while done < turns do
        local w = h.get("waits")
        if w == 0 then
            idle = idle + 1
            if idle > 2500 then h.check("the program goes on", "it stands still", "it goes on") return end
            h.wait()
        else
            idle = 0
            seen[names[w]] = (seen[names[w]] or 0) + 1
            for i = 0, 3 do
                if h.get("heroes+" .. 26 * i) ~= 0 and h.get("heroes+" .. 26 * i + 6) < 3 then h.put("heroes+" .. 26 * i + 6, 6) end
            end
            if w == 1 then break                    -- the quest is over
            elseif w == 3 then
                done = done + 1 steps = 0
                -- to a free cell of any room, so that all of the quest is seen
                local a, c = "heroes+" .. 26 * h.get("me")
                repeat c = r(0, 493) until h.mem:read_u8(0x2000 + c) & 63 ~= 0 and h.mem:read_u8(0x2400 + c) == 0
                if done % 5 ~= 0 then h.put((a:gsub("%d+$", function(d) return tostring(d + 1) end)), c % 26) h.put((a:gsub("%d+$", function(d) return tostring(d + 2) end)), c // 26) end
                h.key("space")
                h.put("moves", 14)
            elseif w == 2 then
                steps = steps + 1
                local p = r(100)
                if steps > 14 then h.icon(10, 20)
                elseif p < 50 then h.point(r(20, 250), r(40, 130)) h.key("space")
                elseif p < 70 then h.icon(({ 22, 24, 22, 24 })[r(4)], r(20, 21))
                elseif p < 78 then h.icon(21, 21)
                elseif p < 84 then h.icon(27, 20)
                elseif p < 90 then h.icon(26, 18)
                elseif p < 97 then h.icon(29, 17)
                else h.icon(31, 20) end
            elseif w == 4 then h.icon(r(10, 22), r(13, 15))
            elseif w == 5 then
                -- a monster that is seen, a hero, or the way out
                local n = r(0, 24)
                if r(3) == 1 then h.icon(25, 21) end
                if h.get("waits") == 5 then
                    local a = r(4) == 1 and "heroes+" .. 26 * r(0, 3) or "monsters+" .. 10 * n
                    h.point(36 + 8 * h.get((a:gsub("%d+$", function(d) return tostring(tonumber(d) + 1) end))) + 4,
                        12 + 8 * h.get((a:gsub("%d+$", function(d) return tostring(tonumber(d) + 2) end))) + 4)
                    h.key("space")
                end
            elseif w == 6 then
                if r(3) == 1 then h.icon(17, 18) else h.icon(r(1, 30), r(1, 17)) end
            else h.key("space") end
            h.wait(2)
        end
        if done ~= last and done % 6 == 0 then last = done h.snap("t" .. done) end
    end
    -- the original's tables in RAM must still be those of the disk: a wild write shows here
    local f = assert(io.open(os.getenv("HQ_DISK"), "rb"))
    local disk = f:read("a")
    f:close()
    local bad = 0
    for _, r in ipairs { { 0xB24B, 0xB34B }, { 0xB573, 0xB5B8 }, { 0xB713, 0xB816 }, { 0xC1AE, 0xC474 } } do
        local is = h.ram(30, r[1] - 0xA800, r[2] - r[1])
        for a = r[1], r[2] - 1 do
            local l = 4608 + 9 * 1024 + 128 + a - 0x6400        -- docs/map.md, "The disk"
            if is:byte(a - r[1] + 1) ~= disk:byte(512 + l // 4608 * 4864 + l % 4608 + 1) then bad = bad + 1 end
        end
    end
    h.check("changed bytes in the tables", bad, 0)
    local t = {}
    for k, v in pairs(seen) do t[#t + 1] = k .. " " .. v end
    h.check("quest " .. quest .. " after " .. done .. " turns", "it goes on", "it goes on")
    h.log("gone " .. h.get("gone") .. " late " .. h.get2("late") .. " waits: " .. table.concat(t, ", "))
end
