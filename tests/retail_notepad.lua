return function(m,get,expect,click,typekeys,screen,wait,control,travel,button)
    local mem=m.devices[":maincpu"].spaces["program"]
    local function show(name)
        emu.wait(0.4)
        print(name,m.time:as_double(),get(9),get(81),get(82),get(121),get(128),get(130),get(140),get(141),get(142),get(143))
        io.flush()
        screen:snapshot(name..".png")
    end
    local function content(expected)
        wait(140,#expected)
        local base=get(144)
        assert(base>=0x180000 and base<0x500000)
        for i=1,#expected do
            local ch=mem:read_u8(base+i-1)
            assert(ch==expected:byte(i),string.format("byte %d: %d vs %d",i,ch,expected:byte(i)))
        end
        assert(mem:read_u8(base+#expected)==0)
    end
    local function menu(x,y)
        click(x,60);emu.wait(0.35);click(55,y);emu.wait(0.55)
    end
    control()
    for _,name in ipairs({"a:notepad.exe","foreign.exe"}) do
        typekeys(name.."\r");wait(9,8);wait(93,1);show(name:gsub(":","-").."-start")
        expect(129,1);content("")
        if name=="a:notepad.exe" then
            menu(50,95);wait(128,1);show("open")
            typekeys("a:known.txt\r");wait(128,0);show("opened")
            content("one\r\ntwo\r\n")
            typekeys("abc");show("typed")
            content("abcone\r\ntwo\r\n")
            menu(100,190);expect(141,0);expect(142,13);show("select")
            menu(100,125);menu(100,110);content("")
            menu(100,140);content("abcone\r\ntwo\r\n")
            menu(100,78);content("")
            menu(100,140);content("abcone\r\ntwo\r\n")
            click(46,78)
            menu(140,78);show("find")
            typekeys("two\r");show("found");expect(141,8);expect(142,11)
            click(253,228);emu.wait(0.8)
            travel(389,249);button:set_value(1);emu.wait(0.3)
            travel(433,288);button:set_value(0);show("resized")
            click(42,46);wait(128,1);show("unsaved")
            click(305,183);wait(128,0);expect(9,8);content("abcone\r\ntwo\r\n")
            menu(50,125);wait(128,1);show("save-as")
            for i=1,16 do typekeys("\b") end
            typekeys("b:edited.txt\r")
            wait(128,0);wait(143,0);show("saved")
            content("abcone\r\ntwo\r\n")
            click(42,46);wait(9,2)
            -- SNAPSHOT
        else
            click(42,46)
        end
        wait(9,2);expect(81,1);expect(83,0);show(name:gsub(":","-").."-exit")
    end
    control()
end
