-- The shop, the heroes with a save and a load, and the controls.
return function(h)
    local function down(n) for _ = 1, n do h.key("k") h.till("menu") end end
    h.till("menu", 4000)
    h.put("heroes+9", 232) h.put("heroes+10", 3)                -- 1000 gold
    down(1) h.key("space") h.till("menu") h.wait(6) h.snap("a_shop")
    h.key("space") h.till("menu") h.wait(6) down(2) h.key("space") h.till("menu") down(6) h.key("space") h.till("menu") h.wait(4) h.snap("b_bought")
    h.log("gold " .. h.get2("heroes+9") .. " weapons " .. h.get("heroes+14") .. " armour " .. h.get("heroes+15"))
    h.check("gold after a broad sword and a shield", h.get2("heroes+9"), 1000 - 250 - 120)
    down(4) h.key("space") h.till("menu") down(4) h.key("space") h.till("menu")
    down(2) h.key("space") h.till("menu") h.wait(6) h.snap("c_heroes")
    h.key("space") h.till("menu") h.key("x") h.till("menu") h.key("x") h.till("menu") h.wait(4) h.snap("d_save")
    h.key("space") h.till("fire") h.key("space") h.wait(80) h.till("menu") h.wait(6)
    h.put("heroes+9", 0) h.put("heroes+10", 0)
    h.key("space") h.till("menu") h.key("x") h.till("menu") h.key("space") h.till("fire") h.key("space") h.wait(80) h.till("menu") h.wait(6)
    h.check("gold after a save and a load", h.get2("heroes+9"), 630)
    down(1) h.key("space") h.till("menu") h.key("space") h.till("menu") h.wait(4) h.key("x") h.till("menu") h.key("space") h.till("menu") h.wait(6) h.snap("e_name")
    h.key("z") h.till("menu") h.key("z") h.till("menu") h.wait(4) h.snap("f_letter") h.key("space") h.till("menu") h.wait(8) h.snap("g_named")
    down(3) h.key("space") h.till("menu") down(3) h.key("space") h.till("menu") h.wait(6) h.snap("h_controls")
    h.key("3") h.wait(20) h.key("2") h.wait(20) h.snap("i_plain") h.key("2") h.wait(10) h.key("3") h.wait(10) h.key("0") h.till("menu") h.wait(6) h.snap("j_menu")
end
