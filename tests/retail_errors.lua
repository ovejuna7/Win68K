return function(m,get,expect,click,typekeys,screen,wait,control)
    local mem=m.devices[":maincpu"].spaces["program"]
    local function title(name)
        local h=0
        for i=1,#name do h=(h*33+name:byte(i))&0xffffffff end
        print(name,h,get(133),get(128),get(140),get(143),get(145))
        screen:snapshot(name:gsub(" ","-")..".png");io.flush()
        expect(133,h);expect(128,1)
    end
    local function menu(x,y)
        click(x,60);emu.wait(0.4);click(55,y);emu.wait(0.65)
    end
    local function path(s)
        for i=1,16 do typekeys("\b") end
        typekeys(s.."\r");emu.wait(1)
    end
    control()
    typekeys("a:notepad.exe\r");wait(9,8);wait(93,1)
    menu(50,95);wait(128,1)
    path("a:absent.txt");title("File not found")
    path("a:long.txt");wait(128,0);wait(140,252);expect(145,0)
    menu(100,190);expect(141,0);expect(142,252)
    print("first visible",get(145));assert(get(145)>0);screen:snapshot("bottom.png")
    typekeys("z");wait(140,1);expect(145,0);expect(143,1)
    menu(50,125);wait(128,1)
    path("a:long.txt");title("Cannot write file")
    path("b:lost.txt");title("Disk full")
    click(285,183);wait(128,0);expect(143,1);expect(140,1)
    assert(mem:read_u8(get(144))==122)
    click(42,46);wait(128,1);typekeys("n");wait(9,2);expect(81,1);expect(83,0)
    -- SNAPSHOT
    control()
end
