return function(m,get,expect,click,typekeys,screen,check_pointer,wait,abort,travel,button)
    local mem=m.devices[":maincpu"].spaces["program"]
    local function snap(name)
        emu.wait(0.4)
        print(name,get(9),get(70),get(71),get(72),get(73),get(81),get(82),get(123),get(130),get(136),get(138))
        io.flush()
        screen:snapshot(name..".png")
    end
    -- A background repaint can span an entire natural keyboard pulse.
    -- Retry only after the input counter proves the edge was missed.
    local function keys(text)
        for ch in text:gmatch(".") do
            local n=get(16)
            for attempt=1,12 do
                m.natkeyboard:post(ch)
                for i=1,80 do
                    emu.wait(0.05)
                    if get(16)~=n then break end
                end
                if get(16)~=n then break end
            end
            if get(16)~=n+1 then snap("failed-key-"..ch:byte()) end
            expect(16,n+1)
            emu.wait(0.55)
        end
    end
    local function run(name,mode)
        if get(9)~=4 then
            travel(300,10);button:set_value(1);wait(9,4)
            button:set_value(0);emu.wait(0.45)
        end
        keys("fr"..name.."\r")
        wait(9,mode)
    end
    local drive
    for _,d in pairs(m.images) do if d.exists then drive=d end end
    click(80,105);click(80,105);wait(9,1)
    click(62,27);click(89,173)
    emu.wait(0.6);assert(not drive.exists);assert(not drive:load("M7.dsk"))
    emu.wait(1);click(25,69);expect(10,0)
    click(10,10)
    snap("manager")
    wait(9,4)
    -- TWO RETAIL
    run("a:clock.exe",9)
    wait(93,1)
    snap("started")
    local arena=get(130)
    assert(get(123)>0 and get(138)>0)
    travel(172,164)
    button:set_value(1);emu.wait(0.4);travel(214,190);button:set_value(0)
    emu.wait(1.8)
    snap("resized")
    assert(get(123)>1)
    snap("pre-minimize")
    click(208,46)
    snap("minimized")
    wait(71,512)
    run("calc",6)
    keys("12");click(239,289);keys("30\r")
    for i=1,3 do assert(mem:read_u8(get(62)+i-1)==("42."):byte(i)) end
    snap("native")
    click(470,300);wait(9,9);wait(71,0)
    snap("restored")
    run("a:winver.exe",10)
    wait(70,3)
    emu.wait(1)
    snap("two-retail")
    keys("\r")
    wait(70,2)
    snap("survivor")
    click(42,46);wait(70,1)
    for i=1,10 do
        run("a:clock.exe",9)
        wait(93,1)
        expect(130,arena)
        local reads=get(136)
        emu.wait(1.6)
        assert(get(136)>reads)
        snap("cycle"..i)
        click(42,46)
        wait(70,1);expect(81,1)
        print("cycle",i,get(103),get(104),get(130))
    end
end
