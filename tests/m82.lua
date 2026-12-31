return function(m,get,expect,click,typekeys,screen,check_pointer,wait,abort,travel,button)
    local mem=m.devices[":maincpu"].spaces["program"]
    local coverage=assert(io.open("gates.txt","w"))
    local function gates(name)
        local base=get(134)
        assert(base>=0x180000 and base<0x500000 and get(135)<1024)
        coverage:write(name)
        for id=0,get(135)-1 do
            if mem:read_u8(base+(id>>3))&(1<<(id&7))~=0 then coverage:write(" ",id) end
        end
        coverage:write("\n")
    end
    local function report(stage)
        print(stage,"mode",get(9),"stop",get(81),"steps",get(82),"detail",get(84),"api",get(121),"callbacks",get(122),"paints",get(123),"commands",get(124),"waiting",get(93))
        screen:snapshot(stage..".png")
    end
    local function sample()
        local t={}
        for y=72,211 do
            for b=5,24 do t[#t+1]=string.char(mem:read_u8(get(3)+y*64+b)) end
        end
        return table.concat(t)
    end
    local drive
    for _,d in pairs(m.images) do if d.exists then drive=d end end
    click(80,105);click(80,105);wait(9,1)
    click(62,27);click(89,173)
    emu.wait(0.6);assert(not drive.exists);assert(not drive:load("M7.dsk"))
    emu.wait(1);click(25,69);expect(10,0)
    typekeys("d");wait(9,2)
    typekeys("room.exe\r");wait(9,2)
    if get(112)==393216 then expect(81,8);expect(84,8) else expect(81,1);expect(83,42) end
    typekeys("miss.exe\r");wait(9,2);expect(81,8)
    typekeys("link.exe\r");wait(9,2);expect(81,1);expect(83,42)
    typekeys("ord.exe\r");wait(9,2);expect(81,1);expect(83,42)
    print("PASS capacity",get(112),"static DLL rollback and recovery")
    typekeys("more.exe\r");wait(9,2);expect(81,1);expect(83,42)
    typekeys("cut.exe\r");wait(9,2);expect(81,8)
    print("PASS six segments, >64K alias probe, truncated resource rejected")
    typekeys("trial.exe\r");wait(9,8);wait(128,1);wait(93,1);emu.wait(0.4)
    report("server");typekeys("\r");wait(9,2);expect(81,1);expect(83,0)
    gates("server")
    print("PASS server diagnostic, acknowledged via Return")
    typekeys("pipe.exe\r");wait(9,8);wait(128,1);wait(93,1);emu.wait(0.4)
    report("pipe");typekeys("\r");wait(9,2);expect(81,1);expect(83,0)
    print("PASS second server diagnostic, acknowledged via Return")
    for _,name in ipairs({"nov","par"}) do
        typekeys(name..".exe\r");wait(9,8);wait(128,1);wait(93,1);emu.wait(0.4)
        report(name);typekeys("\r");wait(9,2);expect(81,1);expect(83,0)
        print("PASS debugger startup message",name)
    end
    local function launch()
        typekeys("glass.exe")
        local t=m.time:as_double()
        typekeys("\r")
        wait(9,8);emu.wait(0.4);wait(93,1);emu.wait(0.4)
        print("zoom launch to idle incl settle",m.time:as_double()-t,"arena",get(104))
        report("launch");expect(123,1);expect(81,0)
    end
    launch()
    local title=get(133)
    click(51,62);click(70,143);wait(128,1);wait(93,1);emu.wait(0.4)
    report("about");expect(129,9);assert(get(133)~=title)
    typekeys("\r");wait(128,0);wait(93,1);expect(133,title)
    click(51,62);click(70,127);wait(128,1);wait(93,1);emu.wait(0.4)
    report("options");expect(129,8)
    typekeys("\r");wait(128,0);wait(93,1);expect(133,title)
    print("PASS resource dialogs with guest callbacks")
    local commands=get(124)
    local first=sample()
    click(51,62);emu.wait(0.3);report("menu")
    click(70,79);emu.wait(0.4);report("capture")
    travel(72,77);emu.wait(3);report("magnify")
    assert(sample()~=first,"no change to magnified area")
    expect(124,commands+1);expect(132,1)
    -- A captured click is independent of position. Avoid steering the
    -- pointer again while the last magnification is being painted.
    local seq=get(16)
    button:set_value(1);wait(16,seq+1);button:set_value(0)
    wait(132,0);wait(93,1);emu.wait(0.5);report("released")
    click(42,45);emu.wait(1);report("close")
    wait(9,2);expect(81,1)
    gates("zoom")
    print("PASS Open Watcom Zoom",get(82),"steps",get(83),"exit",get(103),"stack")
    launch();abort();wait(9,2);expect(81,7)
    typekeys("lab.exe\r");wait(9,8);wait(123,2);wait(93,1)
    report("dll")
    local value=get(125)
    click(80,105);typekeys("a");click(186,105);wait(123,3);wait(93,1)
    report("edit")
    assert(value~=get(125),"edit did not round trip")
    click(244,105);wait(9,2);expect(81,1);expect(83,0)
    gates("lab")
    typekeys("click.exe\r");wait(9,8);wait(93,1);expect(125,48)
    local steps=get(82);emu.wait(0.5);expect(82,steps)
    local t=m.time:as_double()
    click(106,110);wait(125,49);wait(93,1)
    print("Counter travel, click and paint seconds",m.time:as_double()-t,"steps",get(82)-steps,"arena",get(104))
    click(51,51);wait(9,2);expect(81,1);expect(83,0)
    gates("click");coverage:close()
    print("PASS Watcom probe, repeated DLL lookup, callback, edit, timer, OK, Cancel and exit")
end
