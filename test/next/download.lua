-- For download.scn: pictures of the download, and the menu after it.
return function(h)
    h.wait(300) h.snap("a_connect") h.wait(900) h.snap("b_download")
    h.till("menu", 6000) h.snap("c_menu")
    h.check("the menu after a download", h.get("waits"), 1)
end
