return function(m,get,expect,click,typekeys,screen,wait,control,abort)
    control()
    for _,name in ipairs({-- NAMES
    }) do
        typekeys("a:"..name)
        local seq=get(16)
        local start=m.time:as_double()
        m.natkeyboard:post("\r")
        for i=1,4400 do
            if get(16)~=seq then break end
            emu.wait(.05)
        end
        expect(16,seq+1)
        emu.wait(.8)
        for i=1,4400 do
            if get(9)==2 then break end
            if get(93)==1 then
                local before=get(82)
                emu.wait(.25)
                if get(93)==1 and get(82)==before then break end
            end
            emu.wait(.05)
        end
        local mode=get(9)
        assert(mode==2 or mode==8)
        print("panel",name,m.time:as_double()-start,mode,get(81),get(83),get(84),
              get(82),get(85),get(121),get(123),get(130),get(131),get(93),get(112))
        io.flush()
        screen:snapshot(name..".png")
        if mode==8 then
            expect(93,1)
            abort();wait(9,2)
            expect(81,7)
        end
        emu.wait(.4)
        print("released",name,get(81),get(103),get(104))
        io.flush()
    end
    control()
end
