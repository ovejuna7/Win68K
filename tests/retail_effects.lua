return function(m,get,expect,click,typekeys,screen,wait,control)
    local function idle()
        emu.wait(0.65)
        wait(93,1);expect(9,8)
        emu.wait(0.4)
    end
    control()
    typekeys("a:soundrec.exe")
    m.natkeyboard:post("\r");wait(9,8)
    idle();expect(128,1)
    typekeys("\r");idle();expect(128,0)
    for _,fixture in ipairs({-- EFFECTS
    }) do
        local name,size=fixture[1],fixture[2]
        click(85,106);idle();click(98,138);wait(128,1);idle()
        typekeys("a:"..name);m.natkeyboard:post("\r");idle()
        expect(128,0);expect(159,0)
        screen:snapshot(name..".png")
        click(250,250);wait(154,1)
        print("effect",name,m.time:as_double(),get(155),get(158));io.flush()
        wait(154,0);idle()
        print("ended",name,m.time:as_double(),get(155),get(157));io.flush()
        expect(155,size);expect(158,size);expect(156,0);expect(159,0)
    end
    click(82,89);wait(9,2);expect(81,1);expect(83,1);expect(84,0)
    control()
end
